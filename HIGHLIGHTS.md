# Key Changes from Upstream

These are the main changes in this unofficial fork relative to unmodified
[OpenMX](https://www.openmx-square.org/) with [patch 4.0.1](docs/openmx4.md).
The [benchmark tables](BENCHMARKS.md) compare the complete programs under
matched conditions.

- **Radial integrals.** Evaluate [spherical Bessel functions](openmx4.0/tests/README.md#numerical-checks) without per-point allocation. Reuse tabulated orbitals and nonlocal projectors across neighbor pairs, keeping spin-orbit channels distinct.
- **Atomic Hartree energy.** Integrate each distinct distance once per rank for a given ordered species pair and on-site flag. Reuse the result for energy, forces and stress while preserving [periodic image directions](openmx4.0/tests/README.md#atomic-hartree-checks).
- **DC-LNO.** Project Hamiltonian and overlap blocks in parallel by column. Solve eligible [local eigenproblems](docs/benchmarks.md#local-dc-lno-solves) with LAPACK or cuSOLVER. Both paths check overlap conditioning before accepting the eigenvectors.
- **Divide and conquer.** SCF and DOS share [local eigensystems](openmx4.0/tests/README.md#local-eigensystems). Reuse the overlap basis across SCF iterations and discard both spinor states for each excluded spatial mode.
- **Krylov subspaces.** Both [OpenMP layouts](docs/benchmarks.md#order-n-solver-checks) project directly from the stored basis. Embedding uses batched matrix products in the existing projection workspace, with one temporary vector per worker when the workspace is too small. A subspace spanning the cluster avoids explicit multiplication by an identity basis.
- **Band calculations.** Distribute density matrix projections over central atoms and reuse the state sum for all periodic images of an ordered pair. Cache eligible overlap transforms across SCF iterations within a [per-rank memory budget](openmx4.0/tests/README.md#band-reuse-and-mpi-layout).
- **Real-space grids.** Reuse atomic grids at fixed geometry. On the CPU, [Hamiltonian integration](openmx4.0/source/Set_Hamiltonian.c) shares neighbor orbitals between adjacent rows and preserves the grid point order in each matrix element. [PBE exchange](openmx4.0/source/XC_PBE.c) evaluates identical spin contributions once when both densities and gradients match.
- **Optional CUDA grids.** Share orbitals and overlap lists across spin components and SCF iterations for Hamiltonian integration and density contraction. The [single-rank device path](docs/benchmarks.md#optional-cuda-check) covers unpolarized, collinear and noncollinear calculations, including spin–orbit coupling.
- **Forces and stress.** Reuse neutral projector products for forces on the center when both endpoints and the center share a rank and the pair sum is triangular. Uncontracted nonmagnetic and collinear calculations also share derivatives with the stress calculation. See the [force checks](docs/force-performance.md#local-projector-reuse).
- **XMCD.** Apply the noncollinear spin constraint to overlap blocks that span MPI ranks. The [MnO test](openmx4.0/tests/README.md#xmcd-spin-constraint-across-ranks) checks total and site spin moments with one and two ranks.
- **Memory.** Size [two-center work arrays](docs/profiling.md#attribute-a-change) from the selected basis shells. Read local density blocks in place and skip FFT communication buffers for local transposes.
- **FFT grids.** Correct the highest positive frequency on [odd axes](docs/cpu-comparison.md#odd-and-even-grids) while preserving the even-grid Nyquist convention.
- **SCF mixing.** Check coefficients with a [common constrained solver](openmx4.0/source/pulay.c) and handle singular or nonfinite histories. In reciprocal space, reuse [inner products](openmx4.0/source/DIIS_Mixing_Rhok.c) between unchanged residuals on consecutive Pulay steps.
- **Closest Wannier functions.** Separate spin contributions to molecular-orbital guides in band calculations and restore the cluster partial density. [Guide checks](openmx4.0/tests/README.md#closest-wannier-functions) cover spin balance and invalid selections.
- **Regression tests.** Share the calculation driver across the CLI, C API and tests. Check SCF convergence at each [displacement or strain](openmx4.0/tests/README.md#force-and-stress-checks).
- **Analysis.** Add [command-line tools and optional skills](skills/README.md) for input checks, SCF diagnostics, convergence studies, band and DOS analysis, profiling and regression tests.
