# Key Changes from Upstream

This unofficial fork builds on [OpenMX](https://www.openmx-square.org/)
with [patch 4.0.1](docs/openmx4.md). The following changes are specific to this fork.

- **Radial integrals.** Evaluate [spherical Bessel functions](openmx4.0/tests/README.md#numerical-checks) without per-point allocation. Reuse tabulated orbitals and nonlocal projectors across neighbor pairs, keeping spin-orbit channels distinct.
- **Atomic Hartree energy.** Integrate each distinct distance once per rank for a given ordered species pair and on-site flag. Reuse the result for energy, forces and stress while preserving [periodic image directions](openmx4.0/tests/README.md#atomic-hartree-checks).
- **DC-LNO.** Project Hamiltonian and overlap blocks in parallel by column. Solve eligible [local eigenproblems](docs/benchmarks.md#local-dc-lno-solves) with LAPACK or cuSOLVER. Both paths check overlap conditioning before accepting the eigenvectors.
- **Band calculations.** Distribute density matrix projections over central atoms and reuse the state sum for all periodic images of an ordered pair. Cache eligible overlap transforms across SCF iterations within a [per-rank memory budget](openmx4.0/tests/README.md#band-reuse-and-mpi-layout).
- **Real-space grids.** Build atom grids once per geometry and match periodic images in sorted order. Reuse local fields on one MPI rank and share vectorized orbital contractions across density, force and stress calculations. See [grid timings](docs/profiling.md#attribute-a-change).
- **Optional CUDA grids.** Reuse orbitals and overlap lists across SCF iterations for Hamiltonian integration and density contraction. The [device path](docs/benchmarks.md#optional-cuda-check) supports selected unpolarized calculations on one MPI rank.
- **Forces and stress.** Reuse neutral projector products for forces on the center when both endpoints and the center share a rank and the pair sum is triangular. Uncontracted nonmagnetic and collinear calculations also share derivatives with the stress calculation. See the [force checks](docs/force-performance.md#local-projector-reuse).
- **XMCD.** Apply the noncollinear spin constraint to overlap blocks that span MPI ranks. The [MnO test](openmx4.0/tests/README.md#xmcd-spin-constraint-across-ranks) checks total and site spin moments with one and two ranks.
- **Memory.** Size [two-center work arrays](docs/profiling.md#attribute-a-change) from the selected basis shells. Read local density blocks in place and remove two FFT work arrays, saving [4 MiB of workspace for a 64³ grid on one rank](docs/cpu-comparison.md#elapsed-time-and-memory).
- **FFT grids.** Correct the highest positive frequency on [odd axes](docs/cpu-comparison.md#odd-and-even-grids) while preserving the even-grid Nyquist convention.
- **SCF mixing.** Use a [common constrained solver](openmx4.0/source/pulay.c) to check Pulay coefficients and handle singular or nonfinite histories.
- **Closest Wannier functions.** Separate spin contributions to molecular-orbital guides in band calculations and restore the cluster partial density. [Guide checks](openmx4.0/tests/README.md#closest-wannier-functions) cover spin balance and invalid selections.
- **Regression tests.** Share the calculation driver across the CLI, C API and tests. Check SCF convergence at each [displacement or strain](openmx4.0/tests/README.md#force-and-stress-checks).
- **Analysis.** Add [command-line tools and optional skills](skills/README.md) for input checks, SCF diagnostics, convergence studies, band and DOS analysis, profiling and regression tests.
