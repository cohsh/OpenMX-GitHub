"""Measure a direct OpenMX CPU run or compare paired run directories."""

import argparse
import json
import os
from pathlib import Path
from statistics import median
import subprocess
import sys
import time

from openmx_cli import actions, finite, json_main, require
from openmx_input import OpenMXInput, prepare_case


def peak_kib(rss, platform):
    if platform == "darwin":
        return (rss + 1023) // 1024
    if platform == "linux":
        return rss
    raise ValueError("peak RSS units are supported on Linux and macOS")


def measure(directory, exe, source, threads=1, data=None):
    """Measure one process. The executable must support a direct single-rank launch."""
    require(hasattr(os, "wait4") and sys.platform in ("linux", "darwin"),
            "direct measurement requires Linux or macOS")
    require(threads > 0, "threads must be positive")
    executable = exe.resolve(strict=True)
    require(executable.is_file() and os.access(executable, os.X_OK), "expected an executable")
    for name in (exe.name, executable.name):
        require(not name.startswith(("mpiexec", "mpirun", "srun", "orterun")),
                "use the OpenMX binary directly, without a launcher")
    for key in ("OMPI_COMM_WORLD_SIZE", "PMI_SIZE", "MV2_COMM_WORLD_SIZE"):
        require(int(os.environ.get(key, "1")) == 1, "measure supports a single MPI rank")
    doc = OpenMXInput(source.read_text(encoding="utf-8"))
    case = prepare_case(doc, source, directory, data)
    directory.mkdir(mode=0o700)
    with (directory / "input.dat").open("x", encoding="utf-8") as stream:
        stream.write(case.text)

    argv = [str(executable), "input.dat", "-nt", str(threads)]
    environment = dict(os.environ, OMP_NUM_THREADS=str(threads))
    with (directory / "run.std").open("xb") as log:
        start = time.monotonic()
        with subprocess.Popen(argv, cwd=str(directory), env=environment,
                              stdin=subprocess.DEVNULL, stdout=log, stderr=subprocess.STDOUT) as child:
            # Wait for this PID so that earlier child processes cannot bias peak RSS.
            _, status, usage = os.wait4(child.pid, 0)
            wall = time.monotonic() - start
            child.returncode = (-os.WTERMSIG(status) if os.WIFSIGNALED(status)
                                else os.WEXITSTATUS(status))

    metrics = dict(wall_seconds=wall, peak_rss_kib=peak_kib(usage.ru_maxrss, sys.platform),
                   rss_scope="direct_process", returncode=child.returncode,
                   mpi_ranks=1, omp_threads=threads)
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
        names.difference_update(("Total Computational Time", "DFT"))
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


def compare(paths, top=None):
    """Require fixed sampling and a stable rank/thread layout on each side."""
    from openmx_results import differences, has_energy, read_run, same_structure

    require(paths, "supply at least one pair")
    pairs = []
    layouts = {}
    errors = []
    seen = set()
    for left, right in paths:
        for path in (left, right):
            folder = path.resolve()
            require(folder not in seen, "each measurement needs a distinct directory")
            seen.add(folder)
        pair = (read_run(left), read_run(right))
        pairs.append(pair)
        reference = pairs[0][0]
        for side, run in zip(("baseline", "candidate"), pair):
            require(has_energy(run), "a calculation lacks confirmed convergence or a final energy")
            require(run["grid"] and run["grid"] == reference["grid"], "missing or different FFT grid")
            require(same_structure(reference, run), "different or missing structures")
            layout = {k: run[k] for k in ("mpi_ranks", "omp_threads")}
            require(layouts.setdefault(side, layout) == layout, f"mixed {side} layouts")
        errors.append(differences(*pair))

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
    return dict(pairs=len(pairs), grid=reference["grid"], layouts=layouts, max_abs_delta=maxima,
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
    paired = commands.add_parser("compare", help="compare completed baseline and candidate runs")
    paired.add_argument("--pair", type=Path, nargs=2, action="append", required=True,
                        metavar=("BASELINE", "CANDIDATE"))
    paired.add_argument("--top", type=int, metavar="N",
                        help="limit stages to the largest candidate medians, excluding totals")
    args = parser.parse_args()
    if args.action == "measure":
        from openmx_results import has_energy, read_run
        report = measure(args.directory, args.exe, args.input, args.threads, args.data)
        if report["returncode"]:
            return dict(report, status="process_failed"), 1
        record = read_run(args.directory)
        report.update(status=record["status"], energy_hartree=record["energy_hartree"],
                      scf_samples=record["scf_samples"])
        return report, int(not has_energy(record))
    return compare(args.pair, args.top), 0


if __name__ == "__main__":
    sys.exit(json_main(main, error_exit=2))
