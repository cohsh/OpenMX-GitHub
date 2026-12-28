# Key Changes from Upstream

This unofficial fork builds on [OpenMX](https://www.openmx-square.org/)
with [patch 4.0.1](docs/openmx4.md). The following changes are specific to this fork.

- **Band calculations.** Reuse eigenvectors during occupation searches and cache eligible overlap transforms across SCF iterations within a [per-rank memory budget](openmx4.0/tests/README.md#band-reuse-and-mpi-layout).
- **Forces and stress.** Share projector exchange and parallelize independent orbital columns. The [force measurements](docs/force-performance.md) document the dependence on the input and parallel layout.
- **Memory.** Read local density blocks in place and remove two FFT work arrays, saving [4 MiB of workspace for a 64³ grid on one rank](docs/cpu-comparison.md#elapsed-time-and-memory).
- **FFT grids.** Correct the highest positive frequency on [odd axes](docs/cpu-comparison.md#odd-and-even-grids) while preserving the even-grid Nyquist convention.
- **SCF mixing.** Use a [common constrained solver](openmx4.0/source/pulay.c) to check Pulay coefficients and handle singular or nonfinite histories.
- **Closest Wannier functions.** Separate spin contributions to molecular-orbital guides in band calculations and restore the cluster partial density. [Guide checks](openmx4.0/tests/README.md#closest-wannier-functions) cover spin balance and invalid selections.
- **Regression tests.** Share the calculation driver across the CLI, C API and tests. Check SCF convergence at each [displacement or strain](openmx4.0/tests/README.md#force-and-stress-checks).
- **Analysis.** Add [command-line tools and optional skills](skills/README.md) for input checks, SCF diagnostics, convergence studies, band and DOS analysis, profiling and regression tests.
