# Key Changes from Upstream

This unofficial fork builds on [OpenMX](https://www.openmx-square.org/)
with [patch 4.0.1](docs/openmx4.md). The following changes are specific to this fork.

- **DC-LNO.** Solve eligible [local eigenproblems](docs/benchmarks.md#local-dc-lno-solves) directly with LAPACK and retain the spectral method for poorly conditioned overlaps. The [eight-atom silicon test](benchmarks/history/2026-12-28-large-c53cd0c9779e.json) ran 3.00× faster than OpenMX 4.0.1 on one MPI rank with eight threads, using 18 SCF iterations versus 17 upstream.
- **Band calculations.** Reuse eigenvectors during occupation searches and cache eligible overlap transforms across SCF iterations within a [per-rank memory budget](openmx4.0/tests/README.md#band-reuse-and-mpi-layout).
- **Forces and stress.** Reuse neutral projector derivatives for stress with uncontracted collinear or nonmagnetic orbitals. Split neighbor work when threads outnumber local atoms. The [standard Cdia calculation](benchmarks/history/2026-12-28-standard-bce51f9e01f4.json) ran 2.23× faster overall than OpenMX 4.0.1 on one MPI rank with four threads. See the [derivative checks](docs/force-performance.md#neutral-projector-derivatives).
- **XMCD.** Apply the noncollinear spin constraint to overlap blocks that span MPI ranks. The [MnO test](openmx4.0/tests/README.md#xmcd-spin-constraint-across-ranks) checks total and site spin moments with one and two ranks.
- **Memory.** Read local density blocks in place and remove two FFT work arrays, saving [4 MiB of workspace for a 64³ grid on one rank](docs/cpu-comparison.md#elapsed-time-and-memory).
- **FFT grids.** Correct the highest positive frequency on [odd axes](docs/cpu-comparison.md#odd-and-even-grids) while preserving the even-grid Nyquist convention.
- **SCF mixing.** Use a [common constrained solver](openmx4.0/source/pulay.c) to check Pulay coefficients and handle singular or nonfinite histories.
- **Closest Wannier functions.** Separate spin contributions to molecular-orbital guides in band calculations and restore the cluster partial density. [Guide checks](openmx4.0/tests/README.md#closest-wannier-functions) cover spin balance and invalid selections.
- **Regression tests.** Share the calculation driver across the CLI, C API and tests. Check SCF convergence at each [displacement or strain](openmx4.0/tests/README.md#force-and-stress-checks).
- **Analysis.** Add [command-line tools and optional skills](skills/README.md) for input checks, SCF diagnostics, convergence studies, band and DOS analysis, profiling and regression tests.
