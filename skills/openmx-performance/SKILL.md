---
name: openmx-performance
description: Profile an OpenMX CPU calculation, run paired benchmarks, diagnose MPI or OpenMP scaling and memory bottlenecks, and investigate numerical or performance regressions.
---

# Measure OpenMX CPU performance

Start with the [validation guide](../openmx-validation/SKILL.md).
Identify the target observable, scientific tolerances and the baseline
revision. Keep the physical state, data, libraries and placement fixed.
Choose the workflow that matches the question.

## Establish a comparable series

For development in this fork, start with the [fixed suites](../../docs/benchmarks.md).
Run `python3 tools/openmx_suite.py plan standard` and use the recorded
catalog version for the entire comparison. Select the fixed upstream,
stable or pre-change commit before building. Record both executables
with their compiler settings. Use the [results index](../../BENCHMARKS.md)
to locate previous measurements on the same platform.

Run the ordinary suite first. Repeat with counters only when both builds
support them. Check environment differences, warm-ups, sample counts,
rank placement and median absolute deviations before attributing a gain
to code. Report slow cases and changes in peak RSS. For scaling, keep the
binary and physical workload fixed and vary the layout only. A missing
or failed comparison has no speedup.

## Compare two builds

Use the [paired benchmark](../../docs/profiling.md#compare-two-executables)
for fixed-geometry, single-rank runs. It records the execution order,
checks every pair and replays the evidence without rerunning the solver.
Choose cost limits from measured variability. Keep warm-up costs separate.

For existing run directories use
`python3 tools/openmx_performance.py compare --pair base1 new1 --top 5`.
Repeat `--pair` for independent measurements. Check `layouts`, SCF counts
and `max_abs_delta`. Manual comparisons report observed differences.
Use explicit [tolerance checks](../openmx-validation/SKILL.md#check-fixed-structure-runs)
before accepting results.

## Diagnose a slow run

Use [detailed profiling](../../docs/profiling.md#capture-a-detailed-profile)
in this fork. For official archives use the available time table and
external wall clock and peak RSS measurements. Read the
[stage definitions](../../docs/profiling.md#attribute-a-change) before
adding or subtracting timings.

1. If SCF counts differ, locate the first divergent iteration using
   [the SCF guide](../openmx-scf/SKILL.md). Separate additional work
   from a change in cost per iteration.
2. If diagonalization dominates, compare overlap and Hamiltonian solve
   counts, matrix assembly, basis transforms and eigenvector exchange.
   Check the cache budget against the actual k-point distribution.
3. If forces dominate, inspect [force terms](../../docs/profiling.md#diagnose-force-calculations)
   on individual ranks. Separate endpoint work from projector-center
   work. Count nested timers once and check for waiting on idle ranks.
4. If elapsed time varies with unchanged solver work, compare grid
   output, startup, placement and storage behavior. A reversal of the
   faster build between pairs warrants further measurements. See
   [a worked example](../../docs/workflow-checks.md#timing-pairs-with-conflicting-results).
5. For memory pressure, identify the earliest rise in the rank high-water
   marks. Distinguish retained buffers from resident pages. Obtain node
   peaks from a measurement with an explicit node scope.
6. For scaling use `compare --scaling` with the same executable and
   more candidate workers. Inspect rank counts, mean and maximum time,
   idle ranks and the decomposition before changing work ownership.

See the [eight-rank diagnosis](../../docs/profile-results.md#eight-rank-diagnosis)
for examples of repeated runs and process-lifetime memory peaks.
Report both faster and slower cases. Preserve the unprofiled baseline
and repeat the final comparison with instrumentation disabled.
