---
name: openmx-validation
description: Test OpenMX CPU and local CUDA solver changes against independent references and regression cases. Diagnose failed numerical checks, mismatched physical states and incomplete benchmark reports.
---

# Validate an OpenMX change

Define the observable, unit and tolerance before measuring. Start from
the [comparison checklist](../../CONTRIBUTING.md). The
[CPU checks](../../openmx4.0/tests/README.md) give runnable examples in
this unofficial fork. For an official release, use its bundled examples
and available test modes. Record which checks the release supports.

For conventional DC, run the [local eigensystem checks](../../openmx4.0/tests/README.md#local-eigensystems).
For changes shared with Krylov, exercise both [order-N controls](../../docs/benchmarks.md#order-n-solver-checks).
For DC-LNO or orbital grids, use the [optional CUDA check](../../docs/benchmarks.md#optional-cuda-check).
Verify device use at each geometry, then hide the device to check CPU recovery.
For grid changes, check [redistribution](../../openmx4.0/tests/README.md#grid-redistribution)
on one and four ranks. After changes to the Poisson or SCF transforms, run the
[distributed FFT checks](../../openmx4.0/tests/README.md#distributed-fft-checks)
on the same layouts. Use the diamond stress case and a methane relaxation
to check derivatives and cache invalidation across steps.

For an example of isolating a grid correction from a mixing change,
consult the [CPU comparison](../../docs/cpu-comparison.md). Use its
values only for the specified cases.

## Review a fixed benchmark

[Prepare the pinned toolkit](../../docs/benchmarks.md#prepare-the-python-tools).
Replay with `python3 tools/openmx_suite.py report study`. Inspect both
`invalid` and `regressions` even if the overall status is `incomplete`.

- Check `conditions.reference` and the build IDs. For a
  [saved baseline](../../docs/benchmarks.md#reuse-an-upstream-measurement),
  supply the original study with `--reuse-upstream` on replay. Report
  its date separately. Require a direct standard comparison with
  unmodified 4.0.1 and matching current CPU sources for cumulative claims.
  Rows marked **Previous build** cannot satisfy this requirement. A failed
  current run must stay visible even if an older comparison passed.
- For a [GPU comparison](../../docs/benchmarks.md#gpu-comparison), replay
  the private study with its dispatch traces. Reject a CPU-only upstream
  run or any fallback in the requested fork kernels. Report host RSS
  separately from GPU capacity.
- For a [size, mesh or scaling series](../../docs/benchmarks.md#separate-size-sampling-and-parallelism),
  check the case list and layouts against the selected catalog. Keep
  subsets distinct. Verify agreement between layouts before reporting
  efficiency. Repeated cells and denser meshes change the physics sampled.
- For [periodic materials](../../docs/benchmarks.md#compare-periodic-materials),
  check the intended magnetic branch, including signed site moments
  where specified. Agreement in total magnetization alone can hide a collapse.
- For an invalid case, locate the first rejection, including warm-ups.
  Check the [suite requirements](../../docs/benchmarks.md#interpret-the-checks)
  against the observed layout, grid, species and physical state. Trace a
  failed electronic step with the [SCF guide](../openmx-scf/SKILL.md).
  Preserve the failed comparison without quoting a speedup.
- A cost regression can have valid physics. Review timing and memory
  [in the performance guide](../openmx-performance/SKILL.md#diagnose-a-slow-run).
  Inspect missing environment data before attributing a change to code.
- A pass establishes agreement for the tested cases. Test
  [parameter convergence](../openmx-convergence/SKILL.md) separately.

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

For radial integrals, run [`test-bessel` and `test-radial`](../../openmx4.0/tests/README.md#numerical-checks)
and the [spin-orbit restart checks](../../openmx4.0/tests/README.md#radial-transform-restarts).
Compare SCF histories, forces and stress as well as final energies.

For a change to band diagonalization, follow the
[band reuse checks](../../openmx4.0/tests/README.md#band-reuse-and-mpi-layout).
Compare the number of solves with the actual k-point distribution.
Compare serial and threaded projections with repeated periodic images.
Check memory-limited replay as well as reuse. Keep spin channels,
occupations and spin-orbit coupling consistent across runs.

For force or stress changes, run the [matrix and derivative checks](../../openmx4.0/tests/README.md#force-and-stress-checks).
Include a displaced atom or a skew cell with nonzero components.
For neutral projectors and [atomic Hartree terms](../../openmx4.0/tests/README.md#atomic-hartree-checks),
compare forces with stress enabled and disabled. Force replay omits
the Hartree contribution applied during total energy evaluation.
Exercise unequal thread groups (two local atoms and three threads),
then distribute the atoms across ranks. Check spinor cases separately.
Report the difference between builds separately from the error against
an energy derivative. When SCF trajectories differ, use
[force replay](../../openmx4.0/tests/README.md#compare-forces-at-fixed-electronic-state)
for eligible systems to isolate the force calculation. Verify that the
reference evaluates the changed kernel independently. For projector
reuse, include [displaced methane](../../docs/force-performance.md#local-projector-reuse)
to exercise transposed blocks with unequal orbital counts.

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
Printed positions have limited precision. Verify the basis, reciprocal
sampling and data files independently. For magnetic cases, check
[site moments](../openmx-magnetism/SKILL.md#identify-the-converged-state)
even when the total passes. For relaxations, inspect
[the optimization outcome](../openmx-geometry/SKILL.md#decide-whether-the-relaxation-succeeded).
A final snapshot cannot validate a trajectory.
