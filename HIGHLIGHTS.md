# Key Changes from Upstream

This independent fork builds on the [OpenMX developers’ CPU release](https://www.openmx-square.org/download.html)
with [patch 4.0.1](docs/openmx4.md). OpenMX supplies the electronic
structure methods, solvers and example systems. The changes below
describe this fork.

- **Band calculations.** Reuse eigenvectors during the occupation
  search and retain eligible overlap transforms between SCF iterations.
  The [per-rank cache](openmx4.0/tests/README.md#band-reuse-and-mpi-layout)
  has a configurable budget. Setting it to zero permits a comparison
  with recomputation on the multiple-k-point path.
- **Forces and stress.** Share projector exchange, gradient contractions
  and thread reductions. Independent orbital columns can be evaluated
  together while retaining the order of the projector sum. On one rank
  with four threads the measured force stage fell by 26% for both
  [diamond and GaAs](docs/force-performance.md#single-rank-study).
- **Workspace and parallelism.** Read owned density blocks in place,
  allocate received neighbors contiguously and size thread buffers
  before the parallel region. Two fewer FFT work arrays save
  [4 MiB for a 64³ density grid](docs/cpu-comparison.md#elapsed-time-and-memory)
  on one rank. Process peak memory depends on the rest of the run.
- **Odd FFT dimensions.** A common signed-index conversion preserves
  the highest positive frequency on an odd axis and the negative
  Nyquist mode on an even axis. A [15³ and 16³ grid comparison](docs/cpu-comparison.md#odd-and-even-grids)
  isolates the numerical effect.
- **SCF mixing.** The [shared Pulay solver](openmx4.0/source/pulay.c)
  solves the constrained coefficient problem directly, checks the
  computed solution and handles singular or nonfinite histories.
  Electronic convergence still depends on the input and physical state.
- **Consistent execution and validation.** The CLI, C API and regression
  suites use a common calculation driver. [Derivative checks](openmx4.0/tests/README.md#force-and-stress-checks)
  require convergence at every displacement or strain. Reusing one
  reference geometry reduces the force test from nine solves to seven.
- **Research workflows.** The [command-line tools and optional agent skills](skills/README.md)
  cover input checks, SCF diagnostics, convergence studies, band and DOS
  analysis, profiling and numerical comparisons. The [DOS checks](docs/dos-validation.md)
  include repeated eigenvalues and projected weights.
