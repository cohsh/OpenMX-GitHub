---
name: openmx-validation
description: Design and interpret OpenMX regression, accuracy, memory and MPI or OpenMP scaling comparisons for a CPU code change.
---

# Validate an OpenMX CPU change

Define the observable, unit and tolerance before measuring. Start from
the [comparison checklist](../../CONTRIBUTING.md). The
[CPU checks](../../openmx4.0/tests/README.md) give runnable examples in
this unofficial fork. For an official release, use its bundled examples
and available test modes. Record which checks the release supports.

For an example of isolating a grid correction from a mixing change,
consult the [CPU comparison](../../docs/cpu-comparison.md). Use its
values only for the specified cases.

## Review a fixed benchmark

Use the [suite protocol](../../docs/benchmarks.md#interpret-the-checks)
and replay the study with `python3 tools/openmx_suite.py report study`.
Inspect the first rejected run, including warm-ups. Compare the requested
and observed grid, ordered species, total and local spin, convergence of
each step and any residual forces after relaxation. Diagnose mismatches
with the [SCF guide](../openmx-scf/SKILL.md). Retain an invalid result if
the builds reach different states. Revisit the underlying physics before
considering any change to a versioned tolerance.

Review the [measurement record](../../BENCHMARKS.md) separately for cost
regressions. A slower but numerically consistent case remains comparable.
Inspect `unknown` environment fields before comparing independent studies.

## Separate the sources of a difference

1. Compare the same executable with itself to estimate repeatability.
   Record the actual grid, solver, spin treatment, basis and restart state.
   Discard comparisons between different physical states.
2. Isolate the changed operation with an independent reference. For
   example, enumerate integer modes for a Fourier mapping or use
   orthogonal residuals with known weights for a constrained solve.
   Exercise degenerate inputs and explicit failure paths.
3. Compare full calculations at fixed parallelism. Check convergence
   at every step before comparing final observables. Inspect the first
   differing iteration when histories diverge. A small final energy
   difference alone does not establish agreement of the trajectory.
4. Change one parallel dimension at a time. Include uneven partitions
   and a case exercising the changed boundary or spin branch. Check for
   communication or indexing errors before attributing discrepancies
   to roundoff.

For a change to band diagonalization, follow the
[band reuse checks](../../openmx4.0/tests/README.md#band-reuse-and-mpi-layout).
Compare the number of solves with the actual k-point distribution.
Check memory-limited replay as well as reuse. Keep spin channels,
occupations and spin-orbit coupling consistent across runs.

For force or stress changes, run the [matrix and derivative checks](../../openmx4.0/tests/README.md#force-and-stress-checks).
Include a displaced atom or a skew cell with nonzero components.
Report the difference between builds separately from the error against
an energy derivative. When SCF trajectories differ, use
[force replay](../../openmx4.0/tests/README.md#compare-forces-at-fixed-electronic-state)
for eligible systems to isolate the force calculation.

## Check fixed-structure runs

Use one directory per calculation. Keep a single standard output file
with suffix `.std` and the corresponding merged `.out`. If `input.dat`
is present, the reader verifies its text against the input embedded by
[Merge_LogFile.c](../../openmx4.0/source/Merge_LogFile.c). Preserve
the original even after editing a new input. Consult the release
[output guide](https://www.openmx-square.org/openmx_man4.0/s9_output-files.html)
for file roles.

```sh
python3 tools/openmx_results.py show baseline
python3 tools/openmx_results.py compare baseline candidate \
  --energy-tol 1e-8 --force-tol 1e-7
```

The [reader](../../tools/openmx_results.py) emits JSON. Choose absolute
tolerances for the entire cell in Hartree, maximum force component in
Ha/Bohr, optionally `--stress-tol` in Ha/Bohr³ and `--spin-tol` in Bohr
magnetons. The numbers above illustrate the syntax. Compare requires
confirmed SCF convergence, matching FFT grids, matching ordered atoms
and all requested values. A failure gives a nonzero exit code.

For an archived system file without stdout, `show system.out` extracts
available data with status `unknown` and exit 1. Recover the original
stdout before using it as a regression reference.

Check cell vectors and coordinates in the original inputs independently.
Printed positions have limited precision. Compare the final Mulliken
spin moment together with local orientations, especially for compensated
states. Verify the electronic state, basis, reciprocal sampling and data
files separately. A final snapshot cannot validate a trajectory.

## Measure cost

Use the same executable inputs, placement, thread settings and numerical
libraries. Separate warm-up from measurement and alternate execution order.
Report sample count, median wall time and spread. Include the SCF iteration
count and time per iteration when available. Keep startup and I/O in the
end-to-end figure.

State whether memory is a per-process high-water mark, a scheduler's
node-level measurement or an estimate from buffer sizes. Per-process
peaks need not occur simultaneously. For fixed-size scaling, divide
the baseline time by the parallel time and normalize by the ratio of
allocated processing elements to report efficiency.

Keep the raw measurements with the exact command and revision. Report
failures, noise and untested conditions alongside any improvement.
