"""Alternate two single-rank OpenMX builds and verify each pair before timing analysis."""

import argparse
import json
from pathlib import Path
import sys

import openmx_performance as performance
import openmx_results as results
from openmx_cli import actions, file_digest, finite, json_main, require
from openmx_input import OpenMXInput, database_file, database_root


SIDES = ("baseline", "candidate")


def schedule(plan):
    """Derive directories from the pair index, never from paths in the manifest."""
    warmups = plan["warmup_pairs"]
    for index in range(warmups + plan["pairs"]):
        phase = "warmup" if index < warmups else "measured"
        yield phase, index + 1, SIDES[::-1] if index % 2 else SIDES


def save(directory, plan):
    temporary = directory / ".manifest.tmp"
    temporary.write_text(json.dumps(plan, allow_nan=False, indent=2) + "\n", encoding="utf-8")
    temporary.replace(directory / "manifest.json")


def evidence(folder):
    return dict(input=file_digest(folder / "input.dat"), metrics=file_digest(folder / "metrics.json"),
                stdout=file_digest(folder / "run.std"), output=file_digest(results.unique(folder, "*.out")))


def evaluate(directory, plan, launch=None):
    """Run and replay use the same order, acceptance checks and summary."""
    require(plan["version"] == 1 and type(plan["profile"]) is bool, "invalid benchmark manifest")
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
    runs = plan["runs"]
    if launch:
        directory.mkdir(mode=0o700)
        save(directory, plan)
    output = dict(status="incomplete", warmup=[], measured=[], tolerances=limits,
                  sha256=plan["sha256"], performance=None)
    records, pairs = {}, []
    input_hash = None
    for phase, index, order in schedule(plan):
        folders = {side: directory / f"{index:03d}-{side}" for side in SIDES}
        for side in order:
            folder = folders[side]
            name = folder.name
            if launch:
                try:
                    runs[name] = launch(folder, side)
                except (OSError, ValueError, OverflowError):
                    runs[name] = dict(status="measurement_failed")
                save(directory, plan)
            entry = runs.get(name, {})
            if entry.get("status") != "recorded" or entry.get("returncode") != 0:
                return dict(output, run=name, reason=entry.get("status", "missing"),
                            returncode=entry.get("returncode"))
            try:
                hashes = entry["sha256"]
                require(launch or hashes == evidence(folder), "changed measurement")
                input_hash = input_hash or hashes["input"]
                require(input_hash == hashes["input"], "different inputs")
                record = records[folder] = results.read_run(folder)
                require(record.get("executable_sha256") == plan["sha256"][side],
                        "executable checksum mismatch")
                require(results.has_energy(record), "missing converged energy")
                require(record["mpi_ranks"] == 1 and record["omp_threads"] == plan["threads"],
                        "unexpected layout")
                require(record["cell_bohr"] and record["wall_seconds"] and record["peak_rss_kib"],
                        "missing measurement")
                require(not plan["profile"] or record.get("profile"), "missing profile")
            except (OSError, ValueError, OverflowError) as exc:
                return dict(output, run=name, reason=str(exc) if isinstance(exc, ValueError)
                            else "unreadable measurement")
        pair = tuple(folders[side] for side in SIDES)
        try:
            check = results.compare(*(records[path] for path in pair), limits)
        except ValueError as exc:
            return dict(output, index=index, reason=str(exc))
        output[phase].append(dict(check, index=index, order=list(order)))
        if phase == "measured":
            pairs.append(pair)
    require(len(runs) == len(records), "unexpected benchmark records")
    passed = all(check["status"] == "passed" for check in output["warmup"] + output["measured"])
    if passed:
        output["performance"] = performance.compare(pairs, plan["top"], reader=records.__getitem__)
        output["cost_checks"] = {}
        for key, ceiling in ceilings.items():
            measured = output["performance"][key]
            ratio = finite(measured["candidate"]["median"]/measured["baseline"]["median"])
            output["cost_checks"][key] = dict(candidate_over_baseline=ratio, maximum=ceiling,
                                               passed=ratio <= ceiling)
            passed = passed and ratio <= ceiling
    output["status"] = "passed" if passed else "failed"
    return output


def run(args):
    source = args.input
    binaries = {side: getattr(args, side) for side in SIDES}
    doc = OpenMXInput(source.read_text(encoding="utf-8"))
    require(doc.value("MD.Type", "nomd").lower() == "nomd",
            "paired final-state checks require a fixed structure with MD.Type Nomd")
    data = database_root(doc, source, args.data)
    files = {database_file(data, key.upper(), info[key])
             for info in doc.check(data)["species"].values() for key in ("pao", "vps")}

    def fingerprints():
        return dict(template=file_digest(source), database=[file_digest(p) for p in sorted(files)],
                    **{side: file_digest(path) for side, path in binaries.items()})

    plan = dict(version=1, pairs=args.pairs, warmup_pairs=args.warmup_pairs, threads=args.threads,
                top=args.top, profile=args.profile, tolerances=results.tolerances(args),
                sha256=fingerprints(), runs={})

    plan["max_ratios"] = {key: value for key, value in
                          (("wall_seconds", args.max_wall_ratio), ("peak_rss_kib", args.max_rss_ratio))
                          if value is not None}

    def launch(folder, side):
        metrics = performance.measure(folder, binaries[side], source, args.threads, data,
                                      profile=args.profile)
        if metrics["returncode"]:
            return dict(status="process_failed", returncode=metrics["returncode"])
        if fingerprints() != plan["sha256"]:
            return dict(status="inputs_changed", returncode=0)
        return dict(status="recorded", returncode=0, sha256=evidence(folder))

    return evaluate(args.directory, plan, launch)


def report(directory):
    plan = json.loads((directory / "manifest.json").read_text(encoding="utf-8"))
    try:
        return evaluate(directory, plan)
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
