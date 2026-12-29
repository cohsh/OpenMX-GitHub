"""Measure a direct OpenMX run or compare paired run directories."""

import argparse
import json
import os
import re
import shlex
from pathlib import Path
from statistics import median
import subprocess
import sys
import time

from openmx_catalog import build, build_path, load_environment, save_environment, save_json
from openmx_cli import actions, file_digest, finite, json_main, require
from openmx_environment import (Observation, linkage, linked_paths, local_layout, metadata,
                                observed, toolchain)
from openmx_input import OpenMXInput, prepare_case
from openmx_profile import TOTALS, compact_profile
from openmx_schema import TIMING, UNKNOWN


def peak_kib(rss, platform):
    if platform == "darwin":
        return (rss + 1023) // 1024
    if platform == "linux":
        return rss
    raise ValueError("peak RSS units are supported on Linux and macOS")


def timed_process(argv, directory, environment, log, inherit=False):
    """Measure one child, excluding resource peaks of earlier children."""
    start = time.monotonic()
    with subprocess.Popen(argv, cwd=str(directory), env=environment, close_fds=not inherit,
                          stdin=subprocess.DEVNULL, stdout=log, stderr=subprocess.STDOUT) as child:
        observation = Observation(child.pid)
        try:
            _, status, usage = os.wait4(child.pid, 0)
            wall = time.monotonic() - start
        finally:
            sample = observation.finish()
        child.returncode = (-os.WTERMSIG(status) if os.WIFSIGNALED(status)
                            else os.WEXITSTATUS(status))
    return child.returncode, wall, peak_kib(usage.ru_maxrss, sys.platform), sample


def rank_file(directory, rank):
    return directory / f"worker-{rank}.json"


CUDA_BACKENDS = {
    "lno": ("OPENMX_LNO_BACKEND", "<DC-LNO> rank=",
            r"<DC-LNO> rank=0 cuda=[1-9][0-9]* lapack=0 spectral=0"),
    "grid": ("OPENMX_GRID_BACKEND", "<Grid> ",
             r"<Grid> cuda_h=[1-9][0-9]* cuda_d=[1-9][0-9]* fallback=0"),
}


NVBLAS_TRACE = "nvblas.trace"


def nvblas_config(directory, exe):
    """Trace the BLAS dispatch decision in the private run directory."""
    cpu = {Path(path).resolve() for key, vendor, path in linked_paths(linkage(exe))
           if key == "blas" and vendor == "OpenBLAS"}
    require(len(cpu) == 1, "NVBLAS requires one linked OpenBLAS fallback")
    library = cpu.pop()
    require(library.is_file() and not re.search(r"\s", str(library)), "invalid CPU BLAS library")
    config = directory / "nvblas.conf"
    with config.open("x", encoding="utf-8") as stream:
        stream.write(f"NVBLAS_CPU_BLAS_LIB {library}\nNVBLAS_GPU_LIST 0\n"
                     f"NVBLAS_TRACE_LOG_ENABLED\nNVBLAS_LOGFILE {NVBLAS_TRACE}\n")
    return str(config.resolve())


def gpu_dgemm(directory):
    """Count only calls that NVBLAS dispatched to the GPU."""
    with (directory / NVBLAS_TRACE).open(encoding="utf-8", errors="replace") as stream:
        return sum(line.startswith("[NVBLAS] dgemm[gpu]:") for line in stream)


def cpu_environment(environment, enabled=()):
    """Exclude unrequested device paths, including inherited settings."""
    require(not environment.get("NVBLAS_CONFIG_FILE"), "unset inherited NVBLAS_CONFIG_FILE")
    for key, (variable, _, _) in CUDA_BACKENDS.items():
        if key not in enabled:
            require(environment.get(variable, "cpu") in ("", "cpu"),
                    f"measurement requires {variable}=cpu")
    return environment


def confirmed_cuda(path, enabled):
    """Require positive counters and no fallback in every reported geometry."""
    seen = set()
    with path.open(encoding="utf-8", errors="replace") as stream:
        for line in stream:
            for key in enabled:
                _, prefix, pattern = CUDA_BACKENDS[key]
                if line.startswith(prefix):
                    if not re.fullmatch(pattern, line.strip()):
                        return False
                    seen.add(key)
    return seen == set(enabled)


def rank_worker(ranks, executable, threads):
    """Keep launcher descriptors open for MPI and record only the solver's RSS."""
    rank = next((int(os.environ[key]) for key in
                 ("OMPI_COMM_WORLD_RANK", "PMI_RANK", "PMIX_RANK", "SLURM_PROCID")
                 if key in os.environ), None)
    require(rank is not None and 0 <= rank < ranks, "missing or invalid MPI rank")
    log = Path("run.std" if not rank else f"worker-{rank}.log")
    with log.open("xb") as stream:
        code, _, rss, observation = timed_process([executable, "input.dat", "-nt", threads],
                                     Path("."), cpu_environment(os.environ), stream, inherit=True)
    with rank_file(Path("."), rank).open("x") as stream:
        local, size = local_layout()
        json.dump(dict(rank=rank, returncode=code, peak_rss_kib=rss, local_rank=local,
                       size=size, **observation), stream)
    return int(code != 0)


def rank_peaks(directory, ranks, observed_rows=None):
    peaks = []
    for index in range(ranks):
        row = json.loads(rank_file(directory, index).read_text())
        require(isinstance(row, dict) and row.get("rank") == index and row.get("returncode") == 0,
                "missing or unsuccessful MPI process")
        rss = row.get("peak_rss_kib")
        require(type(rss) is int and rss > 0, "invalid rank peak RSS")
        if observed_rows is not None:
            observed_rows.append(row)
        peaks.append(rss)
    return peaks


def launcher_args(launcher, ranks):
    require(type(ranks) is int and ranks > 0, "expected a positive MPI process count")
    if ranks == 1:
        return []
    require(launcher, "provide a launcher containing {ranks}")
    argv = shlex.split(launcher)
    require(sum(arg.count("{ranks}") for arg in argv) == 1, "expected one {ranks} placeholder")
    return [arg.replace("{ranks}", str(ranks)) for arg in argv]


def measure(directory, exe, source, threads=1, data=None, profile=False, *,
            ranks=1, launcher=None, environment=None, environment_dir=None, lno_cuda=False,
            grid_cuda=False, nvblas=False):
    """Launch the solver once, directly or through a specified MPI launcher."""
    environment = os.environ if environment is None else environment
    prefix = launcher_args(launcher, ranks)
    enabled = [key for key, active in (("lno", lno_cuda), ("grid", grid_cuda)) if active]
    cpu_environment(environment, enabled)
    device = bool(enabled or nvblas)
    if device:
        require(not prefix and ranks == 1, "CUDA measurements require a single direct rank")
        environment = dict(environment, **{CUDA_BACKENDS[key][0]: "cuda" for key in enabled})
    require(hasattr(os, "wait4") and sys.platform in ("linux", "darwin"),
            "direct measurement requires Linux or macOS")
    require(threads > 0, "threads must be positive")
    executable = exe.resolve(strict=True)
    require(executable.is_file() and os.access(executable, os.X_OK), "expected an executable")
    for name in (exe.name, executable.name):
        require(not name.startswith(("mpiexec", "mpirun", "srun", "orterun")),
                "use the OpenMX binary directly, without a launcher")
    for key in ("OMPI_COMM_WORLD_SIZE", "PMI_SIZE", "MV2_COMM_WORLD_SIZE"):
        require(int(os.environ.get(key, "1")) == 1, "start measurement outside an MPI rank")
    doc = OpenMXInput(source.read_text(encoding="utf-8"))
    case = prepare_case(doc, source, directory, data)
    directory.mkdir(mode=0o700)
    with (directory / "input.dat").open("x", encoding="utf-8") as stream:
        stream.write(case.text)

    identity = file_digest(executable)
    argv = [str(executable), "input.dat", "-nt", str(threads)]
    environment = dict(environment, OMP_NUM_THREADS=str(threads),
                       OPENMX_PROFILE="1" if profile else "0")
    environment.setdefault("MKL_NUM_THREADS", "1")
    environment.setdefault("OMP_DYNAMIC", "FALSE")
    config = build(exe)["toolchain"] if build_path(exe).is_file() else toolchain(executable)
    require(("nvblas" in config["libraries"]) == nvblas, "unexpected NVBLAS linkage")
    if nvblas:
        environment["NVBLAS_CONFIG_FILE"] = nvblas_config(directory, executable)
    meta = metadata(config, environment, Path(prefix[0]).name if prefix else "direct",
                    single_cuda=device)
    if prefix:
        argv = prefix + [sys.executable, str(Path(__file__).resolve()), "_rank",
                         str(ranks), str(executable), str(threads)]
    with (directory / ("launcher.log" if prefix else "run.std")).open("xb") as log:
        code, wall, rss, sample = timed_process(argv, directory, environment, log)
    count = gpu_dgemm(directory) if nvblas and not code else 0
    if device and (code or not confirmed_cuda(directory/"run.std", enabled) or
                   (not enabled and not count)):
        # Keep failed runs out of the reader for historical measurements.
        save_json(directory/"metrics.json", dict(status="unconfirmed_cuda", process_returncode=code))
        raise ValueError("expected successful CUDA execution without fallback")
    environment_id = save_environment(environment_dir or directory/"environments", meta)
    metrics = dict(environment_id=environment_id, timing=TIMING.copy(), wall_seconds=wall, peak_rss_kib=rss,
                   rss_scope="direct_process", returncode=code,
                   mpi_ranks=ranks, omp_threads=threads, profile=profile, executable_sha256=identity)
    if device:
        metrics["cuda_backends"] = enabled or ["nvblas"]
    if nvblas:
        metrics["nvblas_gpu_dgemm"] = count
    if prefix:
        samples = []
        peaks = rank_peaks(directory, ranks, samples) if code == 0 else []
        metrics.update(peak_rss_kib=max(peaks) if peaks else None,
                       rank_peak_rss_kib=peaks, rss_scope="max_rank_process")
    else:
        samples = [sample]
    if samples:
        metrics["observed"] = observed(samples, threads, single_cuda=device)
    with (directory / "metrics.json").open("x", encoding="utf-8") as stream:
        json.dump(metrics, stream, allow_nan=False)
        stream.write("\n")
    return metrics


def distribution(values):
    """Keep missing observations visible instead of dropping pairs."""
    if any(v is None for v in values):
        return None
    return dict(min=min(values), median=median(values), max=max(values))


def metric(pairs, extract):
    a, b = zip(*[(extract(left), extract(right)) for left, right in pairs])
    result = dict(baseline=distribution(a), candidate=distribution(b),
                  baseline_over_candidate=None, paired_ratios=None)
    if all(v is not None and finite(v) > 0 for v in a+b):
        result["baseline_over_candidate"] = finite(median(a)/median(b))
        result["paired_ratios"] = distribution([finite(x/y) for x, y in zip(a, b)])
    return result


def stage_summary(pairs, top):
    names = {name for pair in pairs for run in pair for name in run["stages"]}
    if top is not None:
        require(top > 0, "the number of stages must be positive")
        names.difference_update(TOTALS)
    stages = {}
    for name in sorted(names):
        def timing(row):
            return row["stages"].get(name, {})

        result = metric(pairs, lambda row: timing(row).get("max_seconds"))
        spreads = []
        for _, run in pairs:
            stage = timing(run)
            low, high = stage.get("min_seconds"), stage.get("max_seconds")
            spreads.append(None if low is None or high is None else finite(high-low))
        result["candidate_rank_range_seconds"] = distribution(spreads)
        stages[name] = result
    if top is None:
        return stages
    available = [name for name, row in stages.items() if row["candidate"]]
    available.sort(key=lambda name: (-stages[name]["candidate"]["median"], name))
    return {name: stages[name] for name in available[:top]}


def profile_summary(pairs, top):
    """Keep process high-water marks separate from external launch metrics."""
    summaries = [[compact_profile(run["profile"]) if "profile" in run else None
                  for run in pair] for pair in pairs]
    available = [item for pair in summaries for item in pair if item]
    if not available:
        return {}

    def values(category, name, field):
        return metric(summaries, lambda row: row[category].get(name, {}).get(field) if row else None)

    names = sorted({name for row in available for name in row["kernels"]
                    if row["kernels"][name]["active_ranks"]})
    kernels = {name: values("kernels", name, "max_seconds") for name in names}
    if top is not None:
        order = sorted(names, key=lambda name: -max(
            (kernels[name][side] or {}).get("median", 0.0) for side in ("baseline", "candidate")))
        kernels = {name: kernels[name] for name in order[:top]}
    rss = {name: values("rss_kib", name, "max_kib")
           for name in sorted({k for row in available for k in row["rss_kib"]})}
    cache = metric(summaries, lambda row: row["cache_bytes"]["max_bytes"] if row else None)
    return dict(max_rank_kernel_seconds=kernels, max_rank_peak_rss_kib=rss,
                max_rank_band_cache_bytes=cache)


def differences(left, right, prefix=""):
    """Return changed field names without disclosing arbitrary values."""
    if isinstance(left, dict) and isinstance(right, dict):
        changes = []
        for name in sorted(left.keys() | right.keys()):
            path = prefix+"."+name if prefix else name
            if name not in left or name not in right:
                changes.append(path)
            else:
                changes.extend(differences(left[name], right[name], path))
        return changes
    return [] if type(left) is type(right) and left == right else [prefix]


def check_conditions(first, other, *, scaling=False):
    """Compare controlled fields before evaluating costs, even for warm-ups."""
    old, new = (row.get("environment_id") for row in (first, other))
    if not old and not new:
        return  # Historical runs have no machine record.
    require(old and new, "missing environment on one side")
    for row in (first, other):
        if row["observed"]["gpu_count"]:
            context = row.get("context", {})
            devices = context.get("hardware", {}).get("gpus", [])
            require(len(devices) == row["observed"]["gpu_count"] and
                    all(UNKNOWN not in device.values() for device in devices),
                    "incomplete GPU inventory")
    changed = []
    if old != new:
        if first.get("context") and other.get("context"):
            changed = differences(first["context"], other["context"])
        else:
            changed = ["environment_id"]
        if scaling:
            changed = [key for key in changed if key != "binding.launcher"]
    # A varying active-core sample or helper-task count need not imply
    # different affinity. Compare actual placement separately.
    fields = ["nodes", "gpu_count", "libraries"]
    if not scaling:
        fields += ["transport", "ranks", "threads", "ranks_per_node", "cpu_masks", "affinity_width",
                   "gpus_per_rank", "thread_runtime"]
    for key in fields:
        if first["observed"][key] != other["observed"][key]:
            changed.append("observed."+key)
    require(not changed, "incompatible conditions in "+", ".join(changed))


def measured_run(path):
    """Find the content-addressed context of a direct, paired or suite run."""
    from openmx_results import read_run
    record = read_run(path)
    if "environment_id" in record:
        folder = path.parent if path.is_file() else path
        for ancestor in (folder, folder.parent, folder.parent.parent):
            store = ancestor/"environments"
            if (store/(record["environment_id"]+".json")).is_file():
                record["context"] = load_environment(store, record["environment_id"])
                break
        require("context" in record, "missing environment record")
    return record


def scaling_costs(costs, initial, final):
    """Normalize elapsed speedups by the change in processing elements."""
    ratio = final/initial
    require(ratio > 1, "scaling requires more candidate workers")
    efficiency = {key: costs[key]["baseline_over_candidate"]/ratio
                  for key in ("elapsed_seconds", "wall_seconds") if costs[key]["baseline_over_candidate"]}
    return dict(worker_ratio=ratio, parallel_efficiency=efficiency)


def compare(paths, top=None, *, reader=None, scaling=False, position_tol=0.0):
    """Require fixed sampling and a stable rank/thread layout on each side."""
    from openmx_results import differences as physical_differences, has_energy, same_structure

    require(paths, "supply at least one pair")
    reader = reader or measured_run
    pairs = []
    layouts = {}
    builds = {}
    backends = {}
    errors = []
    seen = set()
    for left, right in paths:
        for path in (left, right):
            folder = path.resolve()
            if folder.is_file():
                folder = folder.parent
            require(folder not in seen, "each measurement needs a distinct directory")
            seen.add(folder)
        pair = (reader(left), reader(right))
        pairs.append(pair)
        reference = pairs[0][0]
        for side, run in zip(("baseline", "candidate"), pair):
            require(has_energy(run), "a calculation lacks confirmed convergence or a final energy")
            require(run["grid"] and run["grid"] == reference["grid"], "missing or different FFT grid")
            require(same_structure(reference, run, position_tol), "different or missing structures")
            require(reference.get("input_sha256") == run.get("input_sha256"),
                    "input.dat files differ or are missing on one side")
            if scaling and side == "candidate":
                check_conditions(pairs[0][1], run)
                check_conditions(reference, run, scaling=True)
            else:
                check_conditions(reference, run)
            binary = run.get("executable_sha256")
            require(builds.setdefault(side, binary) == binary, f"mixed {side} executables")
            active = run.get("cuda_backends", [])
            require(active != UNKNOWN, "missing CUDA backend record")
            require(backends.setdefault(side, active) == active, f"mixed {side} CUDA backends")
            layout = {k: run[k] for k in ("mpi_ranks", "omp_threads")}
            require(all(type(v) is int and v > 0 for v in layout.values()), "unknown parallel layout")
            require(layouts.setdefault(side, layout) == layout, f"mixed {side} layouts")
        errors.append(physical_differences(*pair))

    maxima = {}
    for field in errors[0]:
        values = [row[field] for row in errors]
        maxima[field] = None if None in values else finite(max(values))
    require(maxima["energy_hartree"] is not None, "missing energy comparison")
    costs = {key: metric(pairs, lambda row: row[key])
             for key in ("wall_seconds", "elapsed_seconds", "peak_rss_kib")}
    require(any(costs[key]["baseline_over_candidate"] is not None
                for key in ("wall_seconds", "elapsed_seconds")), "no common positive timing series")
    stages = stage_summary(pairs, top)
    reversals = [key for key in ("wall_seconds", "elapsed_seconds")
                 if costs[key]["paired_ratios"] and
                 costs[key]["paired_ratios"]["min"] < 1 < costs[key]["paired_ratios"]["max"]]
    samples = [[row.get("scf_samples") for row in pair] for pair in pairs]
    def per_sample(row):
        time = row["stages"].get("DFT", {}).get("max_seconds")
        count = sum(row.get("scf_samples") or [])
        return finite(time/count) if count and time is not None else None

    costs["dft_seconds_per_scf_sample"] = metric(pairs, per_sample)
    for name in ("wall_seconds", "peak_rss_kib", "elapsed_seconds"):
        series = list(zip(*[[run[name] for run in pair] for pair in pairs]))
        costs[name]["samples"] = {side: list(values) for side, values in zip(("baseline", "candidate"), series)}
        costs[name]["mad"] = {
            side: (median(abs(x-costs[name][side]["median"]) for x in values) if costs[name][side] else None)
            for side, values in costs[name]["samples"].items()}
    if scaling:
        require(reference.get("input_sha256"), "scaling requires input.dat in every run")
        require(builds["baseline"] == builds["candidate"], "different builds in scaling comparison")
        require(backends["baseline"] == backends["candidate"], "different CUDA backends in scaling comparison")
        sizes = [layouts[k]["mpi_ranks"]*layouts[k]["omp_threads"] for k in ("baseline", "candidate")]
        costs.update(scaling_costs(costs, *sizes))
    return dict(pairs=len(pairs), grid=reference["grid"], layouts=layouts, max_abs_delta=maxima,
                **({"cuda_backends": backends} if any(backends.values()) else {}),
                executable_sha256=builds, input_sha256=reference.get("input_sha256"),
                **profile_summary(pairs, top),
                scf_samples_by_pair=samples, max_rank_stage_seconds=stages,
                timing_order_reversals=reversals, **costs)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    commands = actions(parser)
    single = commands.add_parser("measure", help="run one OpenMX process in a new directory")
    single.add_argument("directory", type=Path)
    single.add_argument("--exe", type=Path, required=True)
    single.add_argument("--input", type=Path, required=True)
    single.add_argument("--threads", type=int, default=1)
    single.add_argument("--data", type=Path)
    single.add_argument("--profile", action="store_true", help="request and verify detailed rank data")
    single.add_argument("--grid-cuda", action="store_true", help="require CUDA for both orbital grid operations")
    single.add_argument("--lno-cuda", action="store_true", help="require CUDA for local DC-LNO solves")
    inspect = commands.add_parser("profile", help="summarize one detailed OpenMX profile")
    inspect.add_argument("run", type=Path)
    inspect.add_argument("--top", type=int, metavar="N")
    paired = commands.add_parser("compare", help="compare completed baseline and candidate runs")
    paired.add_argument("--scaling", action="store_true",
                        help="estimate strong scaling for fixed input and the same build")
    paired.add_argument("--pair", type=Path, nargs=2, action="append", required=True,
                        metavar=("BASELINE", "CANDIDATE"))
    paired.add_argument("--top", type=int, metavar="N",
                        help="limit stages to the largest candidate medians, excluding totals")
    args = parser.parse_args()
    from openmx_results import has_energy, read_run
    if args.action == "profile":
        record = read_run(args.run)
        require(record.get("profile"), "missing detailed profile")
        summary = compact_profile(record["profile"], args.top)
        summary.update(status=record["status"], omp_threads=record["omp_threads"],
                       elapsed_seconds=record["elapsed_seconds"], scf_samples=record["scf_samples"])
        return summary, int(not has_energy(record))
    if args.action == "measure":
        report = measure(args.directory, args.exe, args.input, args.threads, args.data, args.profile,
                         lno_cuda=args.lno_cuda, grid_cuda=args.grid_cuda)
        if report["returncode"]:
            return dict(report, status="process_failed"), 1
        record = read_run(args.directory)
        require(not args.profile or record.get("profile"), "missing detailed profile")
        report.update(status=record["status"], energy_hartree=record["energy_hartree"],
                      scf_samples=record["scf_samples"])
        return report, int(not has_energy(record))
    return compare(args.pair, args.top, scaling=args.scaling), 0


if __name__ == "__main__":
    if len(sys.argv) == 5 and sys.argv[1] == "_rank":
        sys.exit(rank_worker(int(sys.argv[2]), sys.argv[3], sys.argv[4]))
    sys.exit(json_main(main, error_exit=2))
