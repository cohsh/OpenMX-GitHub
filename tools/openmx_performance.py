"""Measure a direct OpenMX CPU run or compare paired run directories."""

import argparse
import json
import os
from pathlib import Path
from statistics import median
import subprocess
import sys
import time

from openmx_input import OpenMXInput, prepare_case, require
from openmx_scf import finite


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


def compare(paths):
    """Require fixed sampling and a stable rank/thread layout on each side."""
    from openmx_results import differences, read_run, same_structure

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
            require(run["status"] == "converged" and run.get("finished", True),
                    "a calculation did not finish with confirmed convergence")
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
    sections = sorted({name for pair in pairs for run in pair for name in run["stages"]})
    stages = {name: metric(pairs, lambda row: row["stages"].get(name, {}).get("max_seconds"))
              for name in sections}
    samples = [[row.get("scf_samples") for row in pair] for pair in pairs]
    return dict(pairs=len(pairs), grid=reference["grid"], layouts=layouts, max_abs_delta=maxima,
                scf_samples_by_pair=samples, max_rank_stage_seconds=stages, **costs)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest="action")
    commands.required = True
    single = commands.add_parser("measure", help="run one OpenMX process in a new directory")
    single.add_argument("directory", type=Path)
    single.add_argument("--exe", type=Path, required=True)
    single.add_argument("--input", type=Path, required=True)
    single.add_argument("--threads", type=int, default=1)
    single.add_argument("--data", type=Path)
    paired = commands.add_parser("compare", help="compare completed baseline and candidate runs")
    paired.add_argument("--pair", type=Path, nargs=2, action="append", required=True,
                        metavar=("BASELINE", "CANDIDATE"))
    args = parser.parse_args()
    try:
        if args.action == "measure":
            report = measure(args.directory, args.exe, args.input, args.threads, args.data)
        else:
            report = compare(args.pair)
        print(json.dumps(report, allow_nan=False, separators=(",", ":")))
        return int(report.get("returncode", 0) != 0)
    except (ValueError, OSError, OverflowError) as exc:
        parser.error(str(exc))


if __name__ == "__main__":
    sys.exit(main())
