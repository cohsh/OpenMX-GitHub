---
name: openmx-performance
description: Run or replay fixed OpenMX CPU benchmarks, compare timings and peak memory, and diagnose solver or MPI and OpenMP scaling bottlenecks.
---

# Measure OpenMX CPU performance

## Choose the comparison

- **Code change.** Start with `python3 tools/openmx_suite.py plan standard`.
  For cumulative speedup, [record both builds](../../docs/benchmarks.md#record-the-builds)
  and [measure directly against upstream](../../docs/benchmarks.md#measure-and-replay).
  [Retain the upstream build and study](../../docs/benchmarks.md#reuse-an-upstream-measurement).
  Use `--reuse-upstream` for routine checks under identical conditions.
  Repeat the direct measurement after environment changes and before
  publishing gains. Run the [publication check](../../docs/benchmarks.md#update-the-public-table).
  Check the reference and candidate IDs before quoting a ratio. Use a
  separate pre-change study to attribute an improvement to one edit.
  Compare profiles separately when both builds support counters.
  Use `report` for one study. The suite's `compare`
  pairs the candidates of two studies, so check for drift between them.
- **Workload dependence.** Start with v1 large and scaling. Use the
  [v2 series](../../docs/benchmarks.md#separate-size-sampling-and-parallelism)
  to vary one factor at a time. Report wall time, peak process RSS, SCF
  counts and dominant stage times. Compare the same layout across builds
  and compute strong scaling within one build.
- **One fixed structure on a single rank.** Use the
  [paired benchmark](../../docs/profiling.md#compare-two-executables)
  for a custom case or a repeatability check. Set cost limits from
  measured variability before testing a change.
- **Existing runs.** Use
  `python3 tools/openmx_performance.py compare --pair base1 new1 --top 5`.
  Repeat `--pair` for independent measurements. Inspect `layouts`, SCF
  counts and `max_abs_delta`. Apply [explicit tolerances](../openmx-validation/SKILL.md#check-fixed-structure-runs)
  separately. The performance reader only reports observed differences.
- **Strong scaling.** Use the fixed `scaling` suite or
  [compare existing layouts](../../docs/profiling.md#measure-scaling).
  Keep the binary and physical workload fixed. Verify worker placement
  and distinguish idle ranks from increased work per rank.

Review the [scientific checks](../openmx-validation/SKILL.md#review-a-fixed-benchmark)
before quoting a gain. Compare the median and spread of complete launches,
including startup and I/O. Check individual ratios for reversals and
report slowdowns alongside improvements. Use the [results index](../../BENCHMARKS.md)
to find previous studies with the same conditions.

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

See the [eight-rank diagnosis](../../docs/profile-results.md#eight-rank-diagnosis)
for examples of repeated runs and process-lifetime memory peaks.
Repeat the final comparison with instrumentation disabled.
