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
h3 { font-size: 1rem; margin: 1em 0 0; }
p { margin: 0.5em 0; }
div { overflow-x: auto; }
svg { display: block; width: 44rem; max-width: 100%; min-width: 38rem; font-size: 14px; }
table { border-collapse: collapse; font-variant-numeric: tabular-nums; }
th, td { border: 1px solid #aaa; padding: 0.3em 0.4em; text-align: left; }
td { white-space: nowrap; }
</style></head><body>
{:/nomarkdown}

## Benchmark results

### Intel(R) Xeon(R) Gold 6338 CPU @ 2.00GHz

2 sockets, 64 physical cores, 125.5 GiB · C and Fortran Intel LLVM 2023.1.0 · Intel MPI 2021.9.0 · OpenMP libiomp5 2023.1.0 · ScaLAPACK MKL 2023.1.0 · MKL 2023.1.0 · ELPA 2018.05.001 · [Environment](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/environments/b0293cf2bdee5f70811badda92accba92a4194e7bf39519b216d4d64bbf067da.json)

<div tabindex="0" markdown="1">

{::nomarkdown}
<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 702 332" role="img" aria-label="Upstream and development wall times in seconds, logarithmic axes">
<line x1="66.00" y1="16.00" x2="66.00" y2="272.00" stroke="black" />
<line x1="66.00" y1="272.00" x2="322.00" y2="272.00" stroke="black" />
<line x1="91.47" y1="272.00" x2="91.47" y2="276.00" stroke="black" />
<line x1="62.00" y1="246.53" x2="66.00" y2="246.53" stroke="black" />
<text x="91.47" y="293.00" text-anchor="middle">5</text>
<text x="57.00" y="251.53" text-anchor="end">5</text>
<line x1="130.00" y1="272.00" x2="130.00" y2="276.00" stroke="black" />
<line x1="62.00" y1="208.00" x2="66.00" y2="208.00" stroke="black" />
<text x="130.00" y="293.00" text-anchor="middle">10</text>
<text x="57.00" y="213.00" text-anchor="end">10</text>
<line x1="168.53" y1="272.00" x2="168.53" y2="276.00" stroke="black" />
<line x1="62.00" y1="169.47" x2="66.00" y2="169.47" stroke="black" />
<text x="168.53" y="293.00" text-anchor="middle">20</text>
<text x="57.00" y="174.47" text-anchor="end">20</text>
<line x1="219.47" y1="272.00" x2="219.47" y2="276.00" stroke="black" />
<line x1="62.00" y1="118.53" x2="66.00" y2="118.53" stroke="black" />
<text x="219.47" y="293.00" text-anchor="middle">50</text>
<text x="57.00" y="123.53" text-anchor="end">50</text>
<line x1="258.00" y1="272.00" x2="258.00" y2="276.00" stroke="black" />
<line x1="62.00" y1="80.00" x2="66.00" y2="80.00" stroke="black" />
<text x="258.00" y="293.00" text-anchor="middle">100</text>
<text x="57.00" y="85.00" text-anchor="end">100</text>
<line x1="296.53" y1="272.00" x2="296.53" y2="276.00" stroke="black" />
<line x1="62.00" y1="41.47" x2="66.00" y2="41.47" stroke="black" />
<text x="296.53" y="293.00" text-anchor="middle">200</text>
<text x="57.00" y="46.47" text-anchor="end">200</text>
<line x1="66.00" y1="272.00" x2="322.00" y2="16.00" stroke="black" />
<line x1="104.53" y1="272.00" x2="322.00" y2="54.53" stroke="black" stroke-dasharray="4 4" opacity="0.55" />
<line x1="155.47" y1="272.00" x2="322.00" y2="105.47" stroke="black" stroke-dasharray="4 4" opacity="0.55" />
<line x1="194.00" y1="272.00" x2="322.00" y2="144.00" stroke="black" stroke-dasharray="4 4" opacity="0.55" />
<text x="194.00" y="318.00" text-anchor="middle">OpenMX 4.0.1 (s)</text>
<text x="-144.00" y="16.00" text-anchor="middle" transform="rotate(-90)">Development (s)</text>
<line x1="308.26" y1="92.64" x2="366.00" y2="80.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="308.26" cy="92.64" r="3.5" />
<text x="373.00" y="85.00" text-anchor="start">Si, diamond, LNO · N=8 · 1 × 8 · 3.100×</text>
<line x1="175.69" y1="197.00" x2="366.00" y2="112.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="175.69" cy="197.00" r="3.5" />
<text x="373.00" y="117.00" text-anchor="start">GaAs, zinc blende, SOC · N=2 · 1 × 4 · 1.867×</text>
<line x1="181.75" y1="201.15" x2="366.00" y2="144.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="181.75" cy="201.15" r="3.5" />
<text x="373.00" y="149.00" text-anchor="start">C, diamond · N=2 · 1 × 4 · 2.243×</text>
<line x1="177.00" y1="208.01" x2="366.00" y2="176.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="177.00" cy="208.01" r="3.5" />
<text x="373.00" y="181.00" text-anchor="start">BCC Fe · N=1 · 1 × 4 · 2.330×</text>
<line x1="87.61" y1="250.29" x2="366.00" y2="208.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="87.61" cy="250.29" r="3.5" />
<text x="373.00" y="213.00" text-anchor="start">CH₄ · N=5 · 1 × 4 · 0.998×</text>
<text x="327.00" y="21.00" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">1×</text>
<text x="327.00" y="59.53" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">2×</text>
<text x="327.00" y="110.47" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">5×</text>
<text x="327.00" y="149.00" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">10×</text>
</svg>
{:/nomarkdown}

</div>

**standard v1** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [a598ec1](https://github.com/cohsh/OpenMX-GitHub/commit/a598ec1f7f94dc2731579bfecd5ab7f0c668bfc1) · 2026-12-28 · [Record](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-28-standard-2b19f7875e49.json)

<div tabindex="0" markdown="1">

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Methane | 4.664 | 4.674 | 0.998× | 491.58 | 490.16 | 5 | 8 | 1 | 4 | 1×1×1 | 64×64×64 | 2.5e-11 | 3e-12 | Pass |
| Cdia | 25.367 | 11.310 | 2.243× | 624.81 | 614.98 | 2 | 26 | 1 | 4 | 1×1×2 | 16×16×16 | 0 | 1e-12 | Pass |
| GaAs · SOC | 22.750 | 12.189 | 1.867× | 944.53 | 945.34 | 2 | 26 | 1 | 4 | 3×3×3 | 24×24×24 | 1.9e-11 | 4e-12 | Pass |
| BCC Fe | 23.292 | 9.998 | 2.330× | 897.04 | 897.28 | 1 | 22 | 1 | 4 | 5×5×5 | 27×27×27 | 8e-12 | 1e-12 | Pass |

</div>

2 sockets, 64 physical cores, 125.5 GiB · C and Fortran Intel LLVM 2023.1.0 · Intel MPI 2021.9.0 · OpenMP libiomp5 2023.1.0 · ScaLAPACK MKL 2023.1.0 · MKL 2023.1.0 · ELPA 2018.05.001 · [Environment](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/environments/b0293cf2bdee5f70811badda92accba92a4194e7bf39519b216d4d64bbf067da.json)

**large v1 · subset** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [a598ec1](https://github.com/cohsh/OpenMX-GitHub/commit/a598ec1f7f94dc2731579bfecd5ab7f0c668bfc1) · 2026-12-28 · [Record](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-28-large-53ec78a997ee.json)

<div tabindex="0" markdown="1">

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Si · DC-LNO | 246.973 | 79.664 | 3.100× | 1346.25 | 1364.62 | 8 | 104 | 1 | 8 | 1×1×1 | 56×56×56 | 4.87e-08 | 2.96e-09 | Pass |

</div>

The axes use the same log scale. Points below the diagonal are faster. N counts atoms. Layouts are MPI ranks × threads. Times and peak process RSS are medians. ΔE and ΔF are the largest absolute differences.

[Methods](https://github.com/cohsh/OpenMX-GitHub/blob/develop/docs/benchmarks.md) · [Details](https://github.com/cohsh/OpenMX-GitHub/blob/develop/BENCHMARKS.md) · [Measurement history](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/README.md)

## Key changes from upstream

- **DC-LNO.** Solve eligible [local eigenproblems](https://github.com/cohsh/OpenMX-GitHub/blob/develop/docs/benchmarks.md#local-dc-lno-solves) directly with LAPACK and retain the spectral method for poorly conditioned overlaps.
- **Band calculations.** For each k point and spin block, reuse the density matrix sum for all periodic images of an ordered atom pair. Cache eligible overlap transforms across SCF iterations within a [per-rank memory budget](https://github.com/cohsh/OpenMX-GitHub/blob/develop/openmx4.0/tests/README.md#band-reuse-and-mpi-layout).
- **Real-space grids.** Process independent grid points and Hamiltonian columns in parallel. Combine thread-local densities once per central atom to reduce synchronization for systems with many neighbors. See [grid timings](https://github.com/cohsh/OpenMX-GitHub/blob/develop/docs/profiling.md#attribute-a-change).
- **Forces and stress.** Reuse neutral projector derivatives for stress with uncontracted collinear or nonmagnetic orbitals. Split neighbor work when threads outnumber local atoms. See the [derivative checks](https://github.com/cohsh/OpenMX-GitHub/blob/develop/docs/force-performance.md#neutral-projector-derivatives).
- **XMCD.** Apply the noncollinear spin constraint to overlap blocks that span MPI ranks. The [MnO test](https://github.com/cohsh/OpenMX-GitHub/blob/develop/openmx4.0/tests/README.md#xmcd-spin-constraint-across-ranks) checks total and site spin moments with one and two ranks.
- **Memory.** Read local density blocks in place and remove two FFT work arrays, saving [4 MiB of workspace for a 64³ grid on one rank](https://github.com/cohsh/OpenMX-GitHub/blob/develop/docs/cpu-comparison.md#elapsed-time-and-memory).
- **FFT grids.** Correct the highest positive frequency on [odd axes](https://github.com/cohsh/OpenMX-GitHub/blob/develop/docs/cpu-comparison.md#odd-and-even-grids) while preserving the even-grid Nyquist convention.
- **SCF mixing.** Use a [common constrained solver](https://github.com/cohsh/OpenMX-GitHub/blob/develop/openmx4.0/source/pulay.c) to check Pulay coefficients and handle singular or nonfinite histories.
- **Closest Wannier functions.** Separate spin contributions to molecular-orbital guides in band calculations and restore the cluster partial density. [Guide checks](https://github.com/cohsh/OpenMX-GitHub/blob/develop/openmx4.0/tests/README.md#closest-wannier-functions) cover spin balance and invalid selections.
- **Regression tests.** Share the calculation driver across the CLI, C API and tests. Check SCF convergence at each [displacement or strain](https://github.com/cohsh/OpenMX-GitHub/blob/develop/openmx4.0/tests/README.md#force-and-stress-checks).
- **Analysis.** Add [command-line tools and optional skills](https://github.com/cohsh/OpenMX-GitHub/blob/develop/skills/README.md) for input checks, SCF diagnostics, convergence studies, band and DOS analysis, profiling and regression tests.

[Unofficial fork](https://github.com/cohsh/OpenMX-GitHub) of [OpenMX](https://www.openmx-square.org/).

{::nomarkdown}
</body></html>
{:/nomarkdown}
