"""Summarize a single OpenMX CPU calculation from its standard output."""

import argparse
import json
import math
import re
import sys
from collections import deque
from itertools import islice
from pathlib import Path

RESIDUAL = re.compile(r"^\s*<DFT>.*?\bNormRD\s*=\s*(\S+)\s+Criterion\s*=\s*(\S+)")
MD = re.compile(r"\bMD=\s*(\d+)")
STEP_HEADER = re.compile(r"^\s*(?:\*+\s*)?MD=\s*(\d+)\s+(?:SCF|orbitalOpt_iter)\s*=")
ENERGY = re.compile(r"^\s*Utot\s*=\s*(\S+)")
OUTCOME = re.compile(r"^\s*The SCF was (not fully )?achieved at MD=\s*(\d+)")
SOLVES = re.compile(r"^\s*<Band_DFT> rank=(\d+) solves=(\d+) solver_seconds=(\S+)")
STORAGE = re.compile(r"^\s*<Band_DFT> rank=(\d+) points=\d+ vectors=[01] overlap=[01] cache_bytes=(\d+)")
FINISH = "The calculation was normally finished."

# Descriptive thresholds for the printed residuals, independent of the solver.
RULES = dict(window_samples=6, stagnation_max_relative_range=0.05,
             divergence_min_rises=4, divergence_min_growth=2,
             oscillation_min_reversals=3, oscillation_min_peak_retention=0.8)
ADVICE = {
    "insufficient": "Obtain more samples from this MD step before interpreting a trend.",
    "resolution_limited": "Check energy changes and the outcome when a residual prints as zero.",
    "stagnation": "Check numerical noise and repeat with one integration setting changed.",
    "divergence": "Check the starting state and test a smaller initial mixing weight.",
    "oscillation": "Inspect alternating band energies and test a later Pulay start if applicable.",
    "inconclusive": "Inspect the full history and check for changes in SCF parameters.",
}


def number(token):
    return finite(float(token.replace("D", "E").replace("d", "e")))


def finite(value):
    if not math.isfinite(value):
        raise ValueError("nonfinite number")
    return value


def diagnose_tail(values):
    """Describe the last few samples without inferring an SCF outcome."""
    window = list(islice(reversed(values), RULES["window_samples"]))[::-1]
    signs = [(b > a) - (b < a) for a, b in zip(window, window[1:])]
    rises = signs.count(1)
    reversals = sum(a*b < 0 for a, b in zip(signs, signs[1:]))
    if len(window) < RULES["window_samples"]:
        pattern = "insufficient"
    elif min(window) == 0:
        pattern = "resolution_limited"
    elif (max(window)-min(window))/max(window) <= RULES["stagnation_max_relative_range"]:
        pattern = "stagnation"
    elif (rises >= RULES["divergence_min_rises"]
          and window[-1]/RULES["divergence_min_growth"] >= window[0]):
        pattern = "divergence"
    elif (reversals >= RULES["oscillation_min_reversals"]
          and max(window[-2:]) >= RULES["oscillation_min_peak_retention"]*max(window[:2])):
        pattern = "oscillation"
    else:
        pattern = "inconclusive"
    return dict(pattern=pattern, window=window, rises=rises, reversals=reversals,
                advice=ADVICE[pattern])


def summarize(lines, *, history=False, diagnose=False):
    """Preserve failed MD steps even when subsequent steps converge."""
    steps = []
    unreported = []
    values = deque(maxlen=None if history else RULES["window_samples"])
    band = {}
    samples = 0
    finished = False
    pending_md = None
    last = best = criterion = energy = None

    def step_record(converged):
        nonlocal samples, last, best, criterion, pending_md
        row = dict(md=pending_md, converged=converged, samples=samples,
                   best=best, last=last, criterion=criterion)
        if history:
            row["history"] = list(values)
        if diagnose:
            row["diagnosis"] = diagnose_tail(values)
        values.clear()
        samples = 0
        pending_md = last = best = criterion = None
        return row

    for index, line in enumerate(lines, 1):
        match = RESIDUAL.match(line)
        header = STEP_HEADER.match(line)
        outcome = OUTCOME.match(line)
        total = ENERGY.match(line)
        done = line.strip() == FINISH
        timing = SOLVES.match(line)
        storage = STORAGE.match(line)
        if finished and (match or header or outcome or total or done or timing or storage):
            raise ValueError("multiple calculations in one stream")
        try:
            if timing or storage:
                rank = (timing or storage).group(1)
                counts = band.setdefault(rank, {})
                if timing:
                    seconds = number(timing.group(3))
                    if seconds < 0:
                        raise ValueError("negative solver time")
                    counts["solves"] = counts.get("solves", 0) + int(timing.group(2))
                    counts["solver_seconds"] = finite(counts.get("solver_seconds", 0.0) + seconds)
                else:
                    counts["peak_cache_bytes"] = max(counts.get("peak_cache_bytes", 0),
                                                     int(storage.group(2)))
                continue
            if match or outcome or header:
                md = header or MD.search(line)
                if md:
                    current = int(md.group(1))
                    if pending_md is not None and pending_md != current:
                        # At level.of.stdout 0 the step number is printed on
                        # each residual line and no outcome is emitted.
                        if not match or steps:
                            raise ValueError("missing MD outcome")
                        unreported.append(step_record(None))
                    pending_md = current
            if match:
                last, criterion = map(number, match.groups())
                if last < 0 or criterion < 0:
                    raise ValueError("negative residual or criterion")
                best = last if best is None else min(best, last)
                samples += 1
                if history or diagnose:
                    values.append(last)
            elif "NormRD" in line and line.lstrip().startswith("<DFT>"):
                raise ValueError("malformed residual")
            elif total:
                energy = number(total.group(1))
            elif outcome:
                if unreported:
                    raise ValueError("missing MD outcome before a reported step")
                steps.append(step_record(not outcome.group(1)))
            elif done:
                finished = True
        except ValueError as exc:
            raise ValueError("line {} has invalid SCF data".format(index)) from exc

    if finished and not steps:
        status = "unknown"
    elif not finished or samples or pending_md is not None:
        status = "incomplete"
    elif not all(s["converged"] for s in steps):
        status = "unconverged"
    else:
        status = "converged"
    result = dict(status=status, finished=finished, last_energy_hartree=energy,
                  steps=steps, pending_samples=samples, pending_last=last)
    if band:
        result["band_by_rank"] = band
    if diagnose:
        result["diagnostic_rules"] = RULES.copy()
    if history or diagnose:
        if unreported:
            result["unreported_steps"] = unreported
        if samples or pending_md is not None:
            result["pending"] = step_record(None)
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("stdout", type=Path, help="one OpenMX standard output file")
    parser.add_argument("--history", action="store_true", help="include each printed residual")
    parser.add_argument("--diagnose", action="store_true", help="describe recent residual trends")
    args = parser.parse_args()
    try:
        with args.stdout.open(encoding="utf-8", errors="replace") as stream:
            result = summarize(stream, history=args.history, diagnose=args.diagnose)
    except (ValueError, OSError) as exc:
        parser.error(str(exc))
    print(json.dumps(result, allow_nan=False, separators=(",", ":")))
    return 0 if result["status"] == "converged" else 1


if __name__ == "__main__":
    sys.exit(main())
