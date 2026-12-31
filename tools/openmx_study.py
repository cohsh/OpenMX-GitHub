"""Select focused OpenMX workloads and analyze verified measurements."""

from pathlib import Path
import subprocess

import openmx_archive as archive
import openmx_catalog as catalog
from openmx_cli import require
from openmx_profile import TOTALS, compact_profile, ranked
from openmx_report import comparison, model, observations, table_groups
from openmx_schema import UNKNOWN


# The fixed standard suite remains the control. Add only affected pathways.
TWO_CENTER = ("set_nonlocal", "set_olp_kin", "set_proexpn_vna", "neighbor_pairs", "rf_besself")
RADIAL = ("bessel", "radial_transform", "setpara_dft", *TWO_CENTER,
          "ft_nlp", "ft_pao", "ft_productpao",
          "ft_proexpn_vna", "ft_vna", "radial_interpolation", "kumof", "vh_atomf",
          "vnaf", "phif")
HARTREE = ("eh0", "total_energy")
LOCAL_MATRICES = ("truncation.", "free_arrays.")
ORDER_N = ("order_n_cluster", "force_density.", "eigen_lapack", *LOCAL_MATRICES)
FOCUS = (
    (("divide_conquer_lno", "lno_solver", "lno_cuda", "lno.c", "grid_cuda", "grid_device", "cuda_device"), "v1", "large", "silicon-lno"),
    (("divide_conquer.", "divide_conquer_dosout.", "dc_solver.", *ORDER_N), "v1", "large", "diamond-dc"),
    (("krylov", *ORDER_N), "v1", "large", "diamond-krylov"),
    (("mixing", "pulay", "spin", "hubbard"), "v1", "large", "fe-bcc-16"),
    (("force", "stress", "projector", "md_", "geoopt", *TWO_CENTER, *HARTREE, *LOCAL_MATRICES),
     "v1", "large", "methane-ef"),
    (("noncol", "spin", "force", "projector", *RADIAL), "v1", "scaling", "gaas-soc"),
    (("band_", "mpi", "openmp", "fft"), "v1", "scaling", "diamond-64"),
    (("band_", "eigen", "elpa", "kpoint"), "v2", "kmesh", "d8-k8"),
    (("alloc", "memory", "grid", "fft", "band_solver", "hamiltonian", "force", *RADIAL, *HARTREE),
     "v2", "size", "d64-k2"),
    (("mpi", "openmp", "redist"), "v2", "scaling", "d64-k2"),
)


def changed_sources(revision):
    """Read only names under the CPU source tree, including staged changes."""
    run = subprocess.run(["git", "diff", "--no-ext-diff", "--no-textconv", "--name-only",
                          "-z", catalog.revision(revision), "--", "openmx4.0/source"],
                         cwd=catalog.ROOT, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL)
    require(run.returncode == 0, "cannot compare the specified CPU revision")
    return [name.decode("utf-8", "replace") for name in run.stdout.split(b"\0") if name]


def focus(paths):
    """Map changed filenames to fixed cases without emitting local paths."""
    files = {Path(path).name.lower() for path in paths}
    choices = [dict(version="v1", set="standard", case=None)]
    for terms, version, suite, name in FOCUS:
        if any(term in filename for term in terms for filename in files):
            choices.append(dict(version=version, set=suite, case=name))
    return choices


def _costs(case, side, time, rss):
    """Rank overlapping maximum-rank timers without adding them together."""
    data = case[side]
    timers = data["stages"]
    measured = {key: dict(max_seconds=value) for key, value in timers.items()
                if key not in TOTALS and value != UNKNOWN and value > 0}
    return dict(wall_seconds=time, peak_rss_kib=rss,
                scf_samples=[sum(steps) for steps in data["scf_samples"]],
                dft_seconds_per_scf_sample=data["dft_seconds_per_scf_sample"],
                band_exchange_seconds=timers.get("Band_Exchange", UNKNOWN),
                bottlenecks_seconds={key: timers[key] for key in ranked(measured, None)})


def _points(record, contexts):
    parallel = {(row["name"], row["layout"]["ranks"], row["layout"]["threads"]): cost
                for _, row, cost in archive.scaling_series(record)}
    for result in observations(record):
        case = result["case"]
        key = case["environment_id"]
        nx, ny, nz = case["kgrid"]
        layout = case["layout"]
        point = dict(name=case["name"], atoms=case["atoms"], orbitals=case["orbitals"],
                     kgrid=case["kgrid"], full_mesh_points=nx*ny*nz,
                     environment_id=key, processor=model(contexts[key]), **layout,
                     status=case["status"], reason=case["reason"], regressions=case["regressions"],
                     maximum_difference=case["maximum_difference"], timing=result["status"],
                     reference_over_candidate=result["ratio"])
        if result["ratio"] is not None:
            point["baseline"] = _costs(case, "baseline", result["baseline"], result["rss_base"])
            point["candidate"] = _costs(case, "candidate", result["candidate"], result["rss_new"])
            point["rss_percent_change"] = result["rss_percent"]
        index = case["name"], layout["ranks"], layout["threads"]
        if index in parallel:
            cost = parallel[index]
            point["scaling"] = (dict(valid=True, speedup=cost["wall_seconds"]["baseline_over_candidate"],
                                     efficiency=cost["parallel_efficiency"]["wall_seconds"])
                                if cost else dict(valid=False))
        yield point


def _analysis(records, contexts):
    studies = []
    status = "passed"
    for record, _ in table_groups(records, contexts):
        study = {key: record[key] for key in ("date", "version", "set", "reference", "profile",
                                             "baseline", "baseline_sha256", "candidate", "candidate_sha256",
                                             "method", "warmup_pairs", "pairs")}
        for key in ("reuse", "gpu"):
            if key in record:
                study[key] = record[key]
        points = list(_points(record, contexts))
        for point in points:
            if point["status"] == "invalid" or not point.get("scaling", {}).get("valid", True):
                status = "incomplete"
            elif point["status"] == "regression" and status == "passed":
                status = "regression"
        studies.append(dict(study, points=points))
    require(studies, "no fixed suite measurements")
    return dict(status=status, studies=studies)


def _project(output, plan, contexts):
    """Include the exchange timer when available in a local profile."""
    from openmx_suite import layout_id
    record = archive.record_from_report(output, plan)
    lock = output["conditions"]
    if "reuse" in lock:
        record["reuse"] = lock["reuse"]
    archive.check_environments(record, contexts)
    if record["profile"]:
        for row in record["cases"]:
            result = output["cases"][row["name"]+"-"+layout_id(row["layout"])]
            perf = result.get("performance") or {}
            exchange = perf.get("max_rank_kernel_seconds", {}).get("Band_Exchange")
            for side in archive.SIDES:
                row[side]["stages"]["Band_Exchange"] = archive.median_value(exchange, side)
    return record


def summarize(output, plan, directory):
    """Render the same paired results as Markdown and structured local analysis."""
    contexts = archive.report_contexts(directory/"environments", output["conditions"])
    record = _project(output, plan, contexts)
    summary = _analysis([record], contexts)
    title = "# Local benchmark · "+summary["status"]
    text = title+"\n\n"+comparison(record, contexts, local=True)+"\n"
    path = directory/"summary.md"
    if not path.is_file() or path.is_symlink() or path.read_text(encoding="utf-8") != text:
        from tempfile import NamedTemporaryFile
        with NamedTemporaryFile(dir=directory, mode="w", encoding="utf-8", delete=False) as fh:
            fh.write(text)
        Path(fh.name).replace(path)
    return summary


def stage_profile(runs, *, kernels=False, proposals=(), attempted=()):
    """Pair each maximum-rank interval with the wall time of that same run."""
    require(runs and runs[0].get("scf_samples") and
            all(row["scf_samples"] == runs[0]["scf_samples"] for row in runs),
            "missing or different SCF work across repetitions")
    if kernels:
        require(all("profile" in row for row in runs), "kernel counters unavailable")
        tables = [compact_profile(row["profile"])["kernels"] for row in runs]
    else:
        tables = [row["stages"] for row in runs]
    names = sorted(set().union(*tables).difference(TOTALS))
    stages, omitted = {}, []
    for name in names:
        samples = [table.get(name, {}).get("max_seconds") for table in tables]
        if any(value is None or value == 0 for value in samples):
            omitted.append(name)
        else:
            stages[name] = samples
    timed = [row for row in proposals if row["stage"] in stages]
    result = catalog.benchmark_toolkit().api.profile(
        wall_seconds=[row["wall_seconds"] for row in runs], stages=stages,
        proposals=timed, attempted=attempted)
    return dict(result, omitted=omitted, scf_samples=runs[0]["scf_samples"],
                unmeasured=[row["id"] for row in proposals if row not in timed])


def hypotheses(path):
    """Read planned one-stage changes. The toolkit checks each one it ranks."""
    if path is None:
        return [], []
    plan = catalog.read_json(path)
    proposals, attempted = plan.get("proposals"), plan.get("attempted", [])
    require(isinstance(proposals, list) and isinstance(attempted, list) and all(
        isinstance(row, dict) and all(isinstance(row.get(key), str) for key in ("id", "stage"))
        for row in proposals), "expected proposals with an ID and a stage, and attempted IDs")
    return proposals, attempted


def rank_proposals(cases):
    """Order each change by its estimated effect on the summed median wall time."""
    total = sum(case["wall_seconds"]["median"] for case in cases.values() if "ranked" in case)
    rows, saved = {}, {}
    for key, case in cases.items():
        for row in case.get("ranked", ()):
            rows.setdefault(row["id"], dict(row, cases={}))["cases"][key] = row["estimated_speedup"]
            saved[row["id"]] = (saved.get(row["id"], 0) +
                                case["wall_seconds"]["median"]*(1-1/row["estimated_speedup"]))
    for name, row in rows.items():
        row["estimated_speedup"] = total/(total-saved[name])
    return sorted(rows.values(), key=lambda row: (-row["estimated_speedup"], row["id"]))


def profile_study(directory, side, kernels=False, reuse_upstream=None, proposals=None):
    """Replay complete numerical evidence before attributing time to a stage."""
    from openmx_suite import load, measured_folders

    require(side in archive.SIDES, "unknown measurement side")
    proposals, attempted = hypotheses(proposals)
    output, records, plan = load(directory, reuse_upstream)
    cases = {}
    status = output["status"]
    for key, result in output["cases"].items():
        if not result.get("performance"):
            cases[key] = dict(reason=result.get("reason", result["status"]))
            continue
        paths = measured_folders(directory/key, plan["protocol"], side)
        try:
            cases[key] = stage_profile([records[path] for path in paths], kernels=kernels,
                                       proposals=proposals, attempted=attempted)
        except ValueError as exc:
            status = "incomplete"
            cases[key] = dict(reason=str(exc))
    ranked = rank_proposals(cases)
    return dict(status=status, side=side, kernels=kernels, diagnostic_only=True, cases=cases,
                ranked=ranked, next_candidate=ranked[0]["id"] if ranked else None)


def analyze(directories, reuse_upstream=None):
    """Replay local studies or read verified non-pilot measurements from history."""
    from openmx_suite import load
    if not directories:
        require(reuse_upstream is None, "saved comparisons require a study directory")
        history, contexts = archive.history()
        return _analysis((item for item in history if item["version"] != "pilot"), contexts)
    records, contexts = [], {}
    for directory in directories:
        output, _, plan = load(directory, reuse_upstream)
        contexts.update(archive.report_contexts(directory/"environments", output["conditions"]))
        records.append(_project(output, plan, contexts))
    return _analysis(records, contexts)
