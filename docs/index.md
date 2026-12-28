---
layout: null
permalink: /index.html
---
{::nomarkdown}
<!DOCTYPE html>
<html lang="en"><head>
<meta charset="utf-8" />
<meta name="viewport" content="width=device-width, initial-scale=1" />
<title>OpenMX benchmark results</title>
<style>
body { max-width: 82rem; margin: 1rem auto; padding: 0 1rem; background: white; color: black; font: 1rem/1.5 system-ui, sans-serif; }
h2 { font-size: 1.125rem; margin: 1em 0 0.5em; }
div { overflow-x: auto; }
table { border-collapse: collapse; font-variant-numeric: tabular-nums; }
th, td { border: 1px solid #aaa; padding: 0.3em 0.5em; text-align: left; }
td { white-space: nowrap; }
</style></head><body>
{:/nomarkdown}

## Benchmark results

| Reference | Status |
| --- | --- |
| Upstream 4.0.1 | Not measured |

No direct standard measurement is available for the current CPU sources.

[Methods](https://github.com/cohsh/OpenMX-GitHub/blob/develop/docs/benchmarks.md) · [Full results and history](https://github.com/cohsh/OpenMX-GitHub/blob/develop/BENCHMARKS.md)

## Key changes from upstream

- **Band calculations.** Reuse eigenvectors during occupation searches and cache eligible overlap transforms across SCF iterations within a [per-rank memory budget](https://github.com/cohsh/OpenMX-GitHub/blob/develop/openmx4.0/tests/README.md#band-reuse-and-mpi-layout).
- **Forces and stress.** Share projector exchange and parallelize independent orbital columns. The [force measurements](https://github.com/cohsh/OpenMX-GitHub/blob/develop/docs/force-performance.md) document the dependence on the input and parallel layout.
- **Memory.** Read local density blocks in place and remove two FFT work arrays, saving [4 MiB of workspace for a 64³ grid on one rank](https://github.com/cohsh/OpenMX-GitHub/blob/develop/docs/cpu-comparison.md#elapsed-time-and-memory).
- **FFT grids.** Correct the highest positive frequency on [odd axes](https://github.com/cohsh/OpenMX-GitHub/blob/develop/docs/cpu-comparison.md#odd-and-even-grids) while preserving the even-grid Nyquist convention.
- **SCF mixing.** Use a [common constrained solver](https://github.com/cohsh/OpenMX-GitHub/blob/develop/openmx4.0/source/pulay.c) to check Pulay coefficients and handle singular or nonfinite histories.
- **Regression tests.** Share the calculation driver across the CLI, C API and tests. Check SCF convergence at each [displacement or strain](https://github.com/cohsh/OpenMX-GitHub/blob/develop/openmx4.0/tests/README.md#force-and-stress-checks).
- **Analysis.** Add [command-line tools and optional skills](https://github.com/cohsh/OpenMX-GitHub/blob/develop/skills/README.md) for input checks, SCF diagnostics, convergence studies, band and DOS analysis, profiling and regression tests.

[Unofficial fork](https://github.com/cohsh/OpenMX-GitHub) of [OpenMX](https://www.openmx-square.org/).

{::nomarkdown}
</body></html>
{:/nomarkdown}
