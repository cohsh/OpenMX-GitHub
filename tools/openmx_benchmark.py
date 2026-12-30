"""Alternate two OpenMX builds and verify each pair before timing analysis."""

import argparse
import json
from pathlib import Path
import sys
import tempfile

import openmx_performance as performance
import openmx_results as results
from openmx_catalog import benchmark_toolkit, checksum, load_environment, normalized_input, read_json
from openmx_cli import actions, file_digest, finite, json_main, require
from openmx_input import OpenMXInput, database_names, database_root


SIDES = ("baseline", "candidate")
MISSING_MEASUREMENT = "missing measurement"


def check_toolkit(manifest):
    """Allow older records without a declaration, but never substitute a different pin."""
    if "toolkit" in manifest:
        require(checksum(manifest["toolkit"]) == checksum(benchmark_toolkit().pin),
                "different benchmark toolkit, replay with the original release")


def schedule(plan):
    """Derive directories from the pair index, never from paths in the manifest."""
    warmups = plan["warmup_pairs"]
    # The first launch is always the baseline, including when warming up.
    first_measured = SIDES[warmups % 2]
    for index, order in benchmark_toolkit().api.schedule(plan["pairs"], warmups, first_measured):
        yield "warmup" if index < 0 else "measured", index + warmups + 1, order


def save(directory, plan):
    temporary = directory / ".manifest.tmp"
    temporary.write_text(json.dumps(plan, allow_nan=False, indent=2) + "\n", encoding="utf-8")
    temporary.replace(directory / "manifest.json")


def evidence_files(folder, ranks):
    paths = dict(input=folder / "input.dat", metrics=folder / "metrics.json",
                 stdout=folder / "run.std", output=results.unique(folder, "*.out"))
    trace = folder / performance.NVBLAS_TRACE
    if trace.is_file():
        paths["nvblas"] = trace
    if ranks > 1:
        for rank in range(ranks):
            path = performance.rank_file(folder, rank)
            paths[path.name] = path
    return paths


def evidence(folder, ranks):
    return {key: file_digest(path) for key, path in evidence_files(folder, ranks).items()}


RETRYABLE = {"process_failed", "measurement_failed"}


def resume_runs(directory, plan, saved):
    """Accept a prefix of this exact schedule and keep interrupted attempts."""
    old = read_json(directory / "manifest.json")
    runs = old.pop("runs")
    require(dict(old, runs={}) == plan, "different measurement settings")
    names = [f"{index:03d}-{side}" for _, index, order in schedule(plan)
             for side in order if not saved or side != "baseline"]
    prefix = names[:len(runs)]
    require(set(runs) == set(prefix), "out-of-order measurement records")
    for index, name in enumerate(prefix):
        entry = runs[name]
        if entry["status"] in RETRYABLE:
            require(index == len(runs)-1, "unexpected records after a failed attempt")
            break
        require(entry["status"] == "recorded" and entry["returncode"] == 0, "invalid saved attempt")
        plan["runs"][name] = entry


def evaluate(directory, plan, launch=None, *, records=None, environment_dir=None, saved=None, resume=False):
    """Run and replay use the same order, acceptance checks and summary."""
    check_toolkit(plan)
    require(plan["version"] == 1 and type(plan["profile"]) is bool, "invalid benchmark manifest")
    require(plan.get("upstream_manifest_sha256") == (saved.origin["manifest_sha256"] if saved else None),
            "wrong or missing upstream study")
    for field in ("pairs", "warmup_pairs", "threads", "top"):
        value = plan[field]
        if field == "top" and value is None:
            continue
        require(type(value) is int and value >= (0 if field == "warmup_pairs" else 1),
                f"invalid {field}")
    limits = results.validate_tolerances(plan["tolerances"])
    require(limits.get("energy_hartree") is not None, "missing energy tolerance")
    ceilings = plan.get("max_ratios", {})
    for metric, ceiling in ceilings.items():
        require(metric in ("wall_seconds", "peak_rss_kib") and type(ceiling) in (float, int)
                and finite(ceiling) > 0, "expected a positive maximum time or memory ratio")
    ranks = plan.get("ranks", 1)
    require(type(ranks) is int and ranks > 0, "invalid benchmark layout")
    state = plan.get("state")
    runs = plan["runs"]
    if launch:
        if resume and (directory / "manifest.json").is_file():
            resume_runs(directory, plan, saved)
        else:
            directory.mkdir(mode=0o700, exist_ok=resume)
            require(not any(directory.iterdir()), "unrecognized case directory")
            save(directory, plan)
    output = dict(status="incomplete", warmup=[], measured=[], tolerances=limits,
                  sha256=plan["sha256"], performance=None)
    records = {} if records is None else records
    local = set()
    pairs = []
    input_hash = reference = placement = None
    environment_id = plan.get("environment_id")
    for phase, index, order in schedule(plan):
        folders = {side: directory / f"{index:03d}-{side}" for side in SIDES}
        for side in SIDES if saved else order:
            folder = folders[side]
            name = folder.name
            cached = saved and side == "baseline"
            recorded = name in runs
            if launch and not cached and not recorded:
                if resume and folder.exists():
                    require(folder.is_dir() and not folder.is_symlink(), "unexpected attempt path")
                    folder.rename(Path(tempfile.mkdtemp(dir=directory, prefix=".interrupted-")) / name)
                try:
                    runs[name] = launch(folder, side)
                except (OSError, ValueError, OverflowError):
                    runs[name] = dict(status="measurement_failed")
                save(directory, plan)
            entry = runs.get(name, {})
            if not cached and (entry.get("status") != "recorded" or entry.get("returncode") != 0):
                return dict(output, run=name, reason=entry.get("status", "missing"),
                            returncode=entry.get("returncode"))
            try:
                if cached:
                    record = dict(saved.baseline(folder))
                else:
                    local.add(name)
                    hashes = entry["sha256"]
                    # Older direct studies hashed only the aggregate MPI metrics.
                    if recorded:
                        signed = ranks if plan.get("rank_evidence") else 1
                        require(hashes == evidence(folder, signed), "changed measurement")
                    input_hash = input_hash or hashes["input"]
                    require(input_hash == hashes["input"], "different inputs")
                    record = results.read_run(folder)
                    if state and "normalized" in state:
                        actual = OpenMXInput.read(folder/"input.dat")
                        require(normalized_input(actual) == state["normalized"], "different numerical input")
                        record["input_sha256"] = state["normalized"]
                records[folder] = record
                require(record.get("executable_sha256") == plan["sha256"][side],
                        "executable checksum mismatch")
                require(results.has_energy(record), "missing converged energy")
                require(record["mpi_ranks"] == ranks and record["omp_threads"] == plan["threads"],
                        "unexpected layout")
                require(record["cell_bohr"] and record["wall_seconds"] and record["peak_rss_kib"],
                        MISSING_MEASUREMENT)
                require(not plan["profile"] or record.get("profile"), "missing profile")
                if "environment_id" in record or environment_id:
                    environment_id = environment_id or record["environment_id"]
                    require(record.get("environment_id"), "missing environment record")
                    record["context"] = load_environment(environment_dir or directory/"environments",
                                                         record["environment_id"])
                    placement = placement or record
                    performance.check_conditions(placement, record)
                    require(record["environment_id"] == environment_id, "measurement environment differs")
                    output["environment_id"] = environment_id
                if state is not None:
                    results.check_state(record, state)
                    if reference is None:
                        reference = record
                    else:
                        agreement = results.compare(reference, record, limits)
                        if agreement["status"] != "passed":
                            return dict(output, run=name, reason="inconsistent repeated physical state",
                                        failed_checks=agreement)
                    require(bool(record.get("profile")) == plan["profile"], "profile mode changed")
                    require(record["rss_scope"] == ("max_rank_process" if ranks > 1 else "direct_process"),
                            "unexpected memory scope")
            except (OSError, ValueError, OverflowError) as exc:
                if resume and recorded:
                    raise ValueError("saved measurement failed verification: "+name) from exc
                return dict(output, run=name, reason=str(exc) if isinstance(exc, ValueError)
                            else "unreadable measurement")
        pair = tuple(folders[side] for side in SIDES)
        try:
            check = results.compare(*(records[path] for path in pair), limits)
        except ValueError as exc:
            return dict(output, index=index, reason=str(exc))
        output[phase].append(dict(check, index=index, order=["candidate"] if saved else list(order)))
        if phase == "measured":
            pairs.append(pair)
    require(set(runs) == local, "unexpected benchmark records")
    passed = all(check["status"] == "passed" for check in output["warmup"] + output["measured"])
    if passed:
        output["performance"] = performance.compare(
            pairs, plan["top"], reader=records.__getitem__, position_tol=limits.get("position_angstrom", 0))
        if state is not None:
            output["observables"] = {
                side: [dict(energy_hartree=row["energy_hartree"], spin_moment_muB=row["spin_moment_muB"],
                            max_force_ha_bohr=max(abs(v) for force in row["forces_ha_bohr"] for v in force),
                            stress_ha_bohr3=row["stress_ha_bohr3"])
                       for row in (records[pair[i]] for pair in pairs)]
                for i, side in enumerate(SIDES)}
        output["cost_checks"] = cost_checks(output["performance"], ceilings)
        passed = all(row["passed"] for row in output["cost_checks"].values())
    output["status"] = "passed" if passed else "failed"
    return output


def cost_checks(measurements, ceilings):
    checks = {}
    for key, ceiling in ceilings.items():
        cost = benchmark_toolkit().api.compare_metric(
            **measurements[key]["samples"], policy="median", limit=ceiling)
        checks[key] = dict(candidate_over_baseline=cost["candidate_over_baseline"],
                           maximum=cost["limit"], passed=cost["status"] == "within_budget")
    return checks


def database_files(doc, data):
    return [data / name for name in database_names(doc.check(data)["species"])]


def run(args):
    ceilings = {key: value for key, value in
                (("wall_seconds", args.max_wall_ratio), ("peak_rss_kib", args.max_rss_ratio))
                if value is not None}
    return run_pair(args.directory, args.input, {side: getattr(args, side) for side in SIDES},
                    args.data, args.threads, args.pairs, args.warmup_pairs, args.profile,
                    results.tolerances(args), ceilings, top=args.top)


def run_pair(directory, source, binaries, data, threads, pairs, warmup_pairs, profile,
             tolerances, ceilings, *, top=None, state=None, environment=None, ranks=1, launcher=None,
             environment_id=None, environment_dir=None, saved=None, resume=False, gpu_paths=None):
    doc = OpenMXInput.read(source)
    mode = doc.value("MD.Type", "nomd").lower()
    require(mode == "nomd" or (state and state.get("geometry") and mode == "ef"),
            "paired final-state checks require a fixed structure with MD.Type Nomd or an EF suite case")
    data = database_root(doc, source, data)
    files = database_files(doc, data)
    performance.launcher_args(launcher, ranks)

    def fingerprints():
        hashes = {side: file_digest(path) for side, path in binaries.items()}
        if saved:
            hashes["baseline"] = saved.build["sha256"]
        return dict(template=file_digest(source), database=[file_digest(p) for p in files], **hashes)

    plan = dict(version=1, toolkit=benchmark_toolkit().pin, pairs=pairs, warmup_pairs=warmup_pairs, threads=threads, ranks=ranks,
                top=top, profile=profile, tolerances=tolerances, state=state,
                sha256=fingerprints(), runs={}, max_ratios=ceilings, environment_id=environment_id)
    if ranks > 1:
        plan["rank_evidence"] = True
    if saved:
        plan["upstream_manifest_sha256"] = saved.origin["manifest_sha256"]
    environment_dir = environment_dir or directory/"environments"

    def launch(folder, side):
        backends = gpu_paths[side].split("+") if gpu_paths else ()
        metrics = performance.measure(folder, binaries[side], source, threads, data, profile=profile,
                                      nvblas=gpu_paths is not None, lno_cuda="lno" in backends,
                                      grid_cuda="grid" in backends,
                                      ranks=ranks, launcher=launcher, environment=environment,
                                      environment_dir=environment_dir)
        if metrics["returncode"]:
            return dict(status="process_failed", returncode=metrics["returncode"])
        if fingerprints() != plan["sha256"]:
            return dict(status="inputs_changed", returncode=0)
        return dict(status="recorded", returncode=0, sha256=evidence(folder, ranks))

    return evaluate(directory, plan, launch, environment_dir=environment_dir, saved=saved, resume=resume)


def report(directory, *, expected=None, records=None, environment_dir=None, saved=None):
    plan = read_json(directory / "manifest.json")
    try:
        if expected:
            require(("toolkit" in plan) == ("toolkit" in expected), "inconsistent toolkit records")
            require(all(plan[k] == value for k, value in expected.items()), "case manifest mismatch")
        return evaluate(directory, plan, records=records, environment_dir=environment_dir, saved=saved)
    except (KeyError, TypeError, AttributeError) as exc:
        raise ValueError("invalid benchmark manifest") from exc


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    commands = actions(parser)
    start = commands.add_parser("run", help="create a new benchmark directory")
    start.add_argument("directory", type=Path)
    for name in (*SIDES, "input"):
        start.add_argument("--" + name, type=Path, required=True)
    start.add_argument("--data", type=Path)
    start.add_argument("--pairs", type=int, required=True)
    start.add_argument("--warmup-pairs", type=int, default=0)
    start.add_argument("--threads", type=int, default=1)
    start.add_argument("--top", type=int)
    start.add_argument("--profile", action="store_true")
    start.add_argument("--max-wall-ratio", type=float, help="upper bound on candidate/baseline median wall time")
    start.add_argument("--max-rss-ratio", type=float, help="upper bound on candidate/baseline median peak RSS")
    results.add_tolerances(start)
    commands.add_parser("report", help="recheck recorded pairs").add_argument("directory", type=Path)
    args = parser.parse_args()
    summary = run(args) if args.action == "run" else report(args.directory)
    return summary, int(summary["status"] != "passed")


if __name__ == "__main__":
    sys.exit(json_main(main, error_exit=2))
