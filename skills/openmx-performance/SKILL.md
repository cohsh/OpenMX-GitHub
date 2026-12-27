---
name: openmx-performance
description: Measure elapsed time and peak memory for a direct OpenMX CPU process, summarize paired runs and locate expensive stages across MPI and OpenMP layouts.
---

# Measure OpenMX CPU performance

Use the [validation guide](../openmx-validation/SKILL.md) to choose
equivalent inputs and a repeatable comparison. This unofficial fork
provides a [measurement tool](../../tools/openmx_performance.py).
It runs directly in an existing environment and does not submit jobs.

## Collect a pair

In an allocation supporting direct single-rank execution on Linux or
macOS, supply the OpenMX executable itself. From the repository root,
replace the executable names below with the two builds under study.

```sh
python3 tools/openmx_performance.py measure base1 --exe ./openmx-base --input openmx4.0/work/Methane.dat
python3 tools/openmx_performance.py measure new1 --exe ./openmx-new --input openmx4.0/work/Methane.dat
python3 tools/openmx_performance.py compare --pair base1 new1
```

Each fresh directory receives a relocated `input.dat`, a combined
`run.std` log and `metrics.json`. Relative database paths are resolved
from the input directory. Use `--data` for another location and
`--threads` for the OpenMP count, which defaults to one. Keep the
numerical library threading policy fixed. The measurement command
checks the SCF history and final energy even after a successful process
exit. The original process exit code is retained in `metrics.json`.

The wall clock includes startup and I/O. Peak RSS is the direct child's
high-water mark in KiB. Do not pass an MPI launcher or shell wrapper.
For distributed runs, use the system launcher separately and collect
one standard output file ending in `.std` and the matching `.out` per run
directory. Obtain node memory from the scheduler with its stated scope.

## Read the comparison

Repeat `--pair` for new independent pairs in baseline and candidate
order, even if the execution order alternates. Check `layouts` before
interpreting scaling. Keep each side's layout consistent. The reader
checks convergence, final structures and FFT grids. Verify the basis,
k-point sampling and physical state separately.

The JSON gives ranges and medians for each clock and memory series.
`baseline_over_candidate` divides the medians. `paired_ratios` summarizes
the individual ratios. Missing observations suppress affected statistics.
`max_rank_stage_seconds` uses the largest reported time for each stage.
Stage maxima can come from different ranks and need not add up to wall
time. Inspect `max_abs_delta` and the reported SCF samples alongside
timings. Apply tolerances appropriate to the observable.

Add `--top 5` to keep the largest candidate stage medians with complete
timing data, excluding the total and the DFT subtotal. A large rank
range (maximum minus minimum) can indicate uneven work or waiting.
Check ownership, placement and synchronization before redistributing work.
If a clock appears in `timing_order_reversals`, the faster build changed
between pairs. Inspect I/O and startup separately and collect more pairs
before claiming a speedup.

See [a timing reversal between two pairs](../../docs/workflow-checks.md#timing-pairs-with-conflicting-results)
for a worked example.
