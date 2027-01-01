---
name: openmx-performance
description: Run and resume OpenMX CPU or GPU benchmarks, compare time and memory, diagnose SCF and parallel bottlenecks, or verify NVBLAS and CUDA execution.
---

# Measure OpenMX performance

[Prepare the pinned toolkit](../../docs/benchmarks.md#prepare-the-python-tools)
before running or replaying a benchmark. Keep active studies on their
original version.

Use the [shared feedback and update procedure](https://github.com/cohsh/speedup-toolkit/blob/main/docs/dependency.md#return-a-shared-improvement)
at startup and between studies. Report reusable fixes with a public synthetic
test. Verify the latest stable release before starting new work. Keep ongoing
measurements on the exact version recorded when they started.

## Choose the comparison

- **Code change.** Use the [CPU workflow](../../docs/benchmarks.md#run-the-cpu-workflow).
  Start with `python3 tools/openmx_suite.py focus --since "$PREVIOUS"` or
  `focus --changed FILE...`. Review indirect effects before selecting
  cases. Run `workflow standard` with verified sources and a private store.
  For routine work, inspect `build_reuse` and `conditions.reuse`.
  Resume the original study with `--resume` only under matching conditions.
  Remeasure both binaries with `--direct` after environment changes and before
  publishing gains. Apply the [publication checks](../../docs/benchmarks.md#update-the-public-table).
- **GPU comparison.** Follow the [GPU protocol](../../docs/benchmarks.md#gpu-comparison)
  with `--gpu` and one case per study. Use `large` for `silicon-lno` or
  `standard` for `bcc-fe` and `gaas-soc`. Require GPU DGEMM via NVBLAS
  in every upstream run, including warm-up. Check grid counters in all
  fork runs and solver counters for silicon. The ratio
  compares complete runs with different GPU work. Keep it separate
  from CPU timings and single-backend experiments.
- **CUDA diagnostics.** Follow the [device checks](../../docs/benchmarks.md#optional-cuda-check).
  Vary one backend at a time. Check collinear BCC Fe and GaAs with
  spin–orbit coupling against their respective CPU grid runs. Include grid
  setup, transfers and the final density in wall time. Report host RSS
  separately from device memory.
- **Interpretation.** Inspect the local `summary.md` and JSON analysis.
  Use `python3 tools/openmx_suite.py analyze` for verified history or
  supply study directories. Inspect invalid cases and cost alerts first.
  Use `report` for one study and `compare` for changes between candidates.
  The primary ratio always compares directly to unmodified 4.0.1.
- **Workload dependence.** Start with v1 large and scaling. Use the
  [v2 series](../../docs/benchmarks.md#separate-size-sampling-and-parallelism)
  to vary one factor at a time. Report wall time, peak process RSS, SCF
  counts and dominant stage times. Compare the same layout across builds
  and compute strong scaling within one build.
- **Materials coverage.** Select [periodic Band cases](../../docs/benchmarks.md#compare-periodic-materials)
  with `plan materials --version v3`. Compare each system to its own
  upstream run. Keep partial results separate from full-set results.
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
report slowdowns alongside improvements. The [latest results](../../BENCHMARKS.md)
retain earlier direct comparisons for workloads awaiting a new run.
Use the measured revision and date in each caption. Only matching solver
sources support a performance claim for the current build.
Use the [measurement history](../../benchmarks/history/README.md)
to find previous studies with the same conditions.

## Diagnose a slow run

Start with [the saved study](../../docs/benchmarks.md#profile-a-saved-study)
and `python3 tools/openmx_suite.py profile STUDY`. Inspect the dominant
timer, the spread in its wall fraction and the omitted timers before
choosing a kernel. Reuse the same command with `--kernels` for detailed
counters. Avoid adding overlapping fractions. Pass the planned changes
with `--proposals` to order them by their estimated effect on the set.

Use [detailed profiling](../../docs/profiling.md#capture-a-detailed-profile)
in this fork. For official archives use the available time table and
external wall clock and peak RSS measurements. Read the
[stage definitions](../../docs/profiling.md#attribute-a-change) before
adding or subtracting timings. For changes to radial integrals, separate
`readfile` from two-center work. Use the GaAs spin-orbit layouts to check
distribution across ranks and the diamond size series to distinguish
species-dependent setup from work that grows with the neighbor list.
For a memory regression during geometry updates, follow the same guide
with `methane-ef` and isolate the dependence on thread count.

For repeated planning, [save the four views](../../docs/benchmarks.md#replan-without-replaying-a-study)
with `profile STUDY --all` once. Use `rank profiles.json --kernels --proposals plan.json`
after each completed attempt. Keep exclusions and inspect case coverage before
selecting the next experiment. Revalidate the study for publication.

1. If SCF counts differ, locate the first divergent iteration using
   [the SCF guide](../openmx-scf/SKILL.md). Separate additional work
   from a change in cost per iteration.
2. Select the matching [order-N case](../../docs/benchmarks.md#order-n-solver-checks).
   For conventional DC, compare [cluster and exchange times](../../docs/profiling.md#attribute-a-change)
   per call. Separate a DOS pass from SCF work.
   For Krylov, distinguish parallelism across atoms from parallelism
   within one atom. Check local projection costs and storage per atom.
   For [DC-LNO](../../docs/benchmarks.md#local-dc-lno-solves), check
   the rank count against the atom count and record explicit solver
   choices. For band calculations, compare overlap and Hamiltonian solve
   counts, matrix assembly, basis transforms and eigenvector exchange.
   Use the [density matrix timer](../../docs/profiling.md#attribute-a-change)
   to separate state sums over periodic images from the eigensolve.
   Check how many distinct central atoms can share the projection.
   Check the cache budget against the actual k-point distribution.
   For grid changes, compare `Set_Density_Grid` and `Set_Hamiltonian`
   per iteration. Include a second MPI and OpenMP layout to exercise
   received orbital rows and changes in the thread reduction order.
3. If forces dominate, inspect [force terms](../../docs/profiling.md#diagnose-force-calculations)
   on individual ranks. Compare `Force_VNA` before its nested counters.
   A different MPI partition can move center work into the local
   endpoint loop. For [atomic Hartree integrals](../../docs/profiling.md#atomic-hartree-quadrature),
   compare the combined force, stress and total energy time per rank.
   Include a displaced system to test sensitivity to repeated distances.
   Count nested timers once and check for waiting on idle ranks.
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
