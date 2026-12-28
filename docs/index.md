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

**standard v1** · Before change [f9e1aff](https://github.com/cohsh/OpenMX-GitHub/commit/f9e1aff96b162e930a0ddf3b2d6866a927ee0835) → [b12529e](https://github.com/cohsh/OpenMX-GitHub/commit/b12529e44b8251cf01d4e17c06a7a52456c40248) · 2026-12-28 · [AMD EPYC 7763 64-Core Processor, Intel LLVM 2022.2.1](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/environments/120ecf46d5bed565c15dbe25379b62f9e035356137d75e0a8a2f22b0be80f12a.json) · [Record](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-28-standard-9bf183cda847.json)

<div tabindex="0" markdown="1">

| System | Before (s) | After (s) | Speedup | RSS before (MiB) | RSS after (MiB) | ΔE (Ha) | ΔF (Ha/Bohr) | k grid | FFT grid | MPI × OMP | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Methane | 4.520 | 4.540 | 0.996× | 499.56 | 499.61 | 0 | 1e-12 | 1×1×1 | 64×64×64 | 1 × 4 | Pass |
| Cdia | 11.980 | 12.015 | 0.997× | 625.90 | 625.64 | 0 | 1e-12 | 1×1×2 | 16×16×16 | 1 × 4 | Pass |
| GaAs · SOC | 14.717 | 14.211 | 1.036× | 955.63 | 955.57 | 8.98e-12 | 4e-12 | 3×3×3 | 24×24×24 | 1 × 4 | Pass |
| BCC Fe | 22.763 | 22.698 | 1.003× | 905.23 | 905.11 | 3e-12 | 0 | 5×5×5 | 27×27×27 | 1 × 4 | Pass, mixed timing |

</div>

Medians of wall time and peak process RSS. ΔE and ΔF are the largest absolute differences. [Methods](https://github.com/cohsh/OpenMX-GitHub/blob/develop/docs/benchmarks.md) · [Full results and history](https://github.com/cohsh/OpenMX-GitHub/blob/develop/BENCHMARKS.md)

## Key changes from upstream

- **Band calculations.** Reuse eigenvectors during occupation searches and cache eligible overlap transforms across SCF iterations within a [per-rank memory budget](https://github.com/cohsh/OpenMX-GitHub/blob/develop/openmx4.0/tests/README.md#band-reuse-and-mpi-layout).
- **Forces and stress.** Share projector exchange and parallelize independent orbital columns. In [standard v1 on EPYC 7763](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-28-standard-9bf183cda847.json) with one rank and four threads, median force time fell 13% for GaAs with SOC, rose 1% for Cdia and 3% for BCC Fe, and was unchanged at the reported precision for Methane.
- **Memory.** Read local density blocks in place and remove two FFT work arrays, saving [4 MiB of workspace for a 64³ grid on one rank](https://github.com/cohsh/OpenMX-GitHub/blob/develop/docs/cpu-comparison.md#elapsed-time-and-memory).
- **FFT grids.** Correct the highest positive frequency on [odd axes](https://github.com/cohsh/OpenMX-GitHub/blob/develop/docs/cpu-comparison.md#odd-and-even-grids) while preserving the even-grid Nyquist convention.
- **SCF mixing.** Use a [common constrained solver](https://github.com/cohsh/OpenMX-GitHub/blob/develop/openmx4.0/source/pulay.c) to check Pulay coefficients and handle singular or nonfinite histories.
- **Regression tests.** Share the calculation driver across the CLI, C API and tests. Check SCF convergence at each [displacement or strain](https://github.com/cohsh/OpenMX-GitHub/blob/develop/openmx4.0/tests/README.md#force-and-stress-checks).
- **Analysis.** Add [command-line tools and optional skills](https://github.com/cohsh/OpenMX-GitHub/blob/develop/skills/README.md) for input checks, SCF diagnostics, convergence studies, band and DOS analysis, profiling and regression tests.

[Unofficial fork](https://github.com/cohsh/OpenMX-GitHub) of [OpenMX](https://www.openmx-square.org/).

{::nomarkdown}
</body></html>
{:/nomarkdown}
