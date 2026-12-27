"""Summarize a single OpenMX CPU calculation from its standard output."""

import argparse
import json
import math
import re
import sys
from pathlib import Path

RESIDUAL = re.compile(r"^\s*<DFT>.*?\bNormRD\s*=\s*(\S+)\s+Criterion\s*=\s*(\S+)")
MD = re.compile(r"\bMD=\s*(\d+)")
ENERGY = re.compile(r"^\s*Utot\s*=\s*(\S+)")
OUTCOME = re.compile(r"^\s*The SCF was (not fully )?achieved at MD=\s*(\d+)")
SOLVES = re.compile(r"^\s*<Band_DFT> rank=(\d+) solves=(\d+) solver_seconds=(\S+)")
STORAGE = re.compile(r"^\s*<Band_DFT> rank=(\d+) points=\d+ vectors=[01] overlap=[01] cache_bytes=(\d+)")
FINISH = "The calculation was normally finished."


def number(token):
    return finite(float(token.replace("D", "E").replace("d", "e")))


def finite(value):
    if not math.isfinite(value):
        raise ValueError("nonfinite number")
    return value


def summarize(lines):
    """Preserve failed MD steps even when subsequent steps converge."""
    steps = []
    band = {}
    samples = 0
    finished = False
    pending_md = None
    last = best = criterion = energy = None
    for index, line in enumerate(lines, 1):
        match = RESIDUAL.match(line)
        outcome = OUTCOME.match(line)
        total = ENERGY.match(line)
        done = line.strip() == FINISH
        timing = SOLVES.match(line)
        storage = STORAGE.match(line)
        if finished and (match or outcome or total or done or timing or storage):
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
            if match or outcome:
                md = MD.search(line)
                if md:
                    current = int(md.group(1))
                    if pending_md is not None and pending_md != current:
                        raise ValueError("missing MD outcome")
                    pending_md = current
            if match:
                last, criterion = map(number, match.groups())
                if last < 0 or criterion < 0:
                    raise ValueError("negative residual or criterion")
                best = last if best is None else min(best, last)
                samples += 1
            elif "NormRD" in line and line.lstrip().startswith("<DFT>"):
                raise ValueError("malformed residual")
            elif total:
                energy = number(total.group(1))
            elif outcome:
                steps.append(dict(md=int(outcome.group(2)), converged=not outcome.group(1),
                                  samples=samples, best=best, last=last, criterion=criterion))
                samples = 0
                pending_md = None
                last = best = criterion = None
            elif done:
                finished = True
        except ValueError as exc:
            raise ValueError("line {} has invalid SCF data".format(index)) from exc

    if finished and not steps:
        status = "unknown"
    elif not finished or samples:
        status = "incomplete"
    elif not all(s["converged"] for s in steps):
        status = "unconverged"
    else:
        status = "converged"
    result = dict(status=status, finished=finished, last_energy_hartree=energy,
                  steps=steps, pending_samples=samples, pending_last=last)
    if band:
        result["band_by_rank"] = band
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("stdout", type=Path, help="one OpenMX standard output file")
    args = parser.parse_args()
    try:
        with args.stdout.open(encoding="utf-8", errors="replace") as stream:
            result = summarize(stream)
    except (ValueError, OSError) as exc:
        parser.error(str(exc))
    print(json.dumps(result, allow_nan=False, separators=(",", ":")))
    return 0 if result["status"] == "converged" else 1


if __name__ == "__main__":
    sys.exit(main())
