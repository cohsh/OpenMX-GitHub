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
<line x1="66.00" y1="272.00" x2="66.00" y2="276.00" stroke="black" />
<line x1="62.00" y1="272.00" x2="66.00" y2="272.00" stroke="black" />
<text x="66.00" y="293.00" text-anchor="middle">1</text>
<text x="57.00" y="277.00" text-anchor="end">1</text>
<line x1="96.83" y1="272.00" x2="96.83" y2="276.00" stroke="black" />
<line x1="62.00" y1="241.17" x2="66.00" y2="241.17" stroke="black" />
<text x="96.83" y="293.00" text-anchor="middle">2</text>
<text x="57.00" y="246.17" text-anchor="end">2</text>
<line x1="137.57" y1="272.00" x2="137.57" y2="276.00" stroke="black" />
<line x1="62.00" y1="200.43" x2="66.00" y2="200.43" stroke="black" />
<text x="137.57" y="293.00" text-anchor="middle">5</text>
<text x="57.00" y="205.43" text-anchor="end">5</text>
<line x1="168.40" y1="272.00" x2="168.40" y2="276.00" stroke="black" />
<line x1="62.00" y1="169.60" x2="66.00" y2="169.60" stroke="black" />
<text x="168.40" y="293.00" text-anchor="middle">10</text>
<text x="57.00" y="174.60" text-anchor="end">10</text>
<line x1="199.23" y1="272.00" x2="199.23" y2="276.00" stroke="black" />
<line x1="62.00" y1="138.77" x2="66.00" y2="138.77" stroke="black" />
<text x="199.23" y="293.00" text-anchor="middle">20</text>
<text x="57.00" y="143.77" text-anchor="end">20</text>
<line x1="239.97" y1="272.00" x2="239.97" y2="276.00" stroke="black" />
<line x1="62.00" y1="98.03" x2="66.00" y2="98.03" stroke="black" />
<text x="239.97" y="293.00" text-anchor="middle">50</text>
<text x="57.00" y="103.03" text-anchor="end">50</text>
<line x1="270.80" y1="272.00" x2="270.80" y2="276.00" stroke="black" />
<line x1="62.00" y1="67.20" x2="66.00" y2="67.20" stroke="black" />
<text x="270.80" y="293.00" text-anchor="middle">100</text>
<text x="57.00" y="72.20" text-anchor="end">100</text>
<line x1="301.63" y1="272.00" x2="301.63" y2="276.00" stroke="black" />
<line x1="62.00" y1="36.37" x2="66.00" y2="36.37" stroke="black" />
<text x="301.63" y="293.00" text-anchor="middle">200</text>
<text x="57.00" y="41.37" text-anchor="end">200</text>
<line x1="66.00" y1="272.00" x2="322.00" y2="16.00" stroke="black" />
<line x1="96.83" y1="272.00" x2="322.00" y2="46.83" stroke="black" stroke-dasharray="4 4" opacity="0.55" />
<line x1="137.57" y1="272.00" x2="322.00" y2="87.57" stroke="black" stroke-dasharray="4 4" opacity="0.55" />
<line x1="168.40" y1="272.00" x2="322.00" y2="118.40" stroke="black" stroke-dasharray="4 4" opacity="0.55" />
<text x="194.00" y="318.00" text-anchor="middle">OpenMX 4.0.1 (s)</text>
<text x="-144.00" y="16.00" text-anchor="middle" transform="rotate(-90)">Development (s)</text>
<line x1="311.11" y1="77.94" x2="366.00" y2="28.80" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="311.11" cy="77.94" r="3.5" />
<text x="373.00" y="33.80" text-anchor="start">Si, diamond, LNO · N=8 · 1 × 8 · 3.152×</text>
<line x1="247.76" y1="131.18" x2="366.00" y2="54.40" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="247.76" cy="131.18" r="3.5" />
<text x="373.00" y="59.40" text-anchor="start">C, diamond, 2×2×2 · N=64 · 1 × 8 · 2.511×</text>
<line x1="189.72" y1="153.92" x2="366.00" y2="80.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="189.72" cy="153.92" r="3.5" />
<text x="373.00" y="85.00" text-anchor="start">CH₄, EF · N=5 · 1 × 8 · 1.135×</text>
<line x1="207.79" y1="168.36" x2="366.00" y2="105.60" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="207.79" cy="168.36" r="3.5" />
<text x="373.00" y="110.60" text-anchor="start">C, diamond, 2×2×2 · N=32 · 1 × 8 · 2.358×</text>
<line x1="206.00" y1="175.18" x2="366.00" y2="131.20" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="206.00" cy="175.18" r="3.5" />
<text x="373.00" y="136.20" text-anchor="start">BCC Fe · N=1 · 1 × 4 · 2.640×</text>
<line x1="204.55" y1="176.61" x2="366.00" y2="156.80" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="204.55" cy="176.61" r="3.5" />
<text x="373.00" y="161.80" text-anchor="start">GaAs, zinc blende, SOC · N=2 · 1 × 4 · 2.639×</text>
<line x1="209.78" y1="182.76" x2="366.00" y2="182.40" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="209.78" cy="182.76" r="3.5" />
<text x="373.00" y="187.40" text-anchor="start">C, diamond · N=2 · 1 × 4 · 3.408×</text>
<line x1="178.61" y1="194.29" x2="366.00" y2="208.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="178.61" cy="194.29" r="3.5" />
<text x="373.00" y="213.00" text-anchor="start">C, diamond, 2×2×2 · N=16 · 1 × 8 · 2.192×</text>
<line x1="153.67" y1="213.74" x2="366.00" y2="233.60" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="153.67" cy="213.74" r="3.5" />
<text x="373.00" y="238.60" text-anchor="start">C, diamond, 2×2×2 · N=8 · 1 × 8 · 1.937×</text>
<line x1="137.50" y1="217.23" x2="366.00" y2="259.20" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="137.50" cy="217.23" r="3.5" />
<text x="373.00" y="264.20" text-anchor="start">CH₄ · N=5 · 1 × 4 · 1.457×</text>
<text x="327.00" y="21.00" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">1×</text>
<text x="327.00" y="51.83" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">2×</text>
<text x="327.00" y="92.57" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">5×</text>
<text x="327.00" y="123.40" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">10×</text>
</svg>
{:/nomarkdown}

</div>

**standard v1** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [3b4937c](https://github.com/cohsh/OpenMX-GitHub/commit/3b4937c8e749381acf6da7a27ba8ab3a9217d64c) · 2026-12-28 · [Record](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-28-standard-72dd6781fb3e.json)

<div tabindex="0" markdown="1">

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Methane | 4.991 | 3.427 | 1.457× | 491.79 | 487.24 | 5 | 8 | 1 | 4 | 1×1×1 | 64×64×64 | 1.8e-11 | 2e-12 | Pass |
| Cdia | 25.354 | 7.439 | 3.408× | 621.58 | 616.64 | 2 | 26 | 1 | 4 | 1×1×2 | 16×16×16 | 0 | 1e-12 | Pass |
| GaAs · SOC | 22.544 | 8.541 | 2.639× | 944.65 | 945.20 | 2 | 26 | 1 | 4 | 3×3×3 | 24×24×24 | 1.4e-11 | 6e-12 | Pass |
| BCC Fe | 23.290 | 8.821 | 2.640× | 892.91 | 896.47 | 1 | 22 | 1 | 4 | 5×5×5 | 27×27×27 | 5e-12 | 1e-12 | Pass |

</div>

2 sockets, 64 physical cores, 125.5 GiB · C and Fortran Intel LLVM 2023.1.0 · Intel MPI 2021.9.0 · OpenMP libiomp5 2023.1.0 · ScaLAPACK MKL 2023.1.0 · MKL 2023.1.0 · ELPA 2018.05.001 · [Environment](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/environments/b0293cf2bdee5f70811badda92accba92a4194e7bf39519b216d4d64bbf067da.json)

**large v1 · subset** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [3b4937c](https://github.com/cohsh/OpenMX-GitHub/commit/3b4937c8e749381acf6da7a27ba8ab3a9217d64c) · 2026-12-28 · [Record](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-28-large-400a1e89c56a.json)

<div tabindex="0" markdown="1">

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Si · DC-LNO | 247.555 | 78.547 | 3.152× | 1342.04 | 1362.59 | 8 | 104 | 1 | 8 | 1×1×1 | 56×56×56 | 2.01e-08 | 3.26e-09 | Pass |

</div>

2 sockets, 64 physical cores, 125.5 GiB · C and Fortran Intel LLVM 2023.1.0 · Intel MPI 2021.9.0 · OpenMP libiomp5 2023.1.0 · ScaLAPACK MKL 2023.1.0 · MKL 2023.1.0 · ELPA 2018.05.001 · [Environment](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/environments/b0293cf2bdee5f70811badda92accba92a4194e7bf39519b216d4d64bbf067da.json)

**large v1 · subset** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [3b4937c](https://github.com/cohsh/OpenMX-GitHub/commit/3b4937c8e749381acf6da7a27ba8ab3a9217d64c) · 2026-12-28 · [Record](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-28-large-c667d7ba94ac.json)

<div tabindex="0" markdown="1">

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Methane · EF | 16.152 | 14.227 | 1.135× | 1195.55 | 1287.49 | 5 | 16 | 1 | 8 | 1×1×1 | 70×63×70 | 3.76e-08 | 5.43e-08 | Pass, RSS regression (+7.69%) |

</div>

2 sockets, 64 physical cores, 125.5 GiB · C and Fortran Intel LLVM 2023.1.0 · Intel MPI 2021.9.0 · OpenMP libiomp5 2023.1.0 · ScaLAPACK MKL 2023.1.0 · MKL 2023.1.0 · ELPA 2018.05.001 · [Environment](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/environments/b0293cf2bdee5f70811badda92accba92a4194e7bf39519b216d4d64bbf067da.json)

**size v2 · subset** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [3b4937c](https://github.com/cohsh/OpenMX-GitHub/commit/3b4937c8e749381acf6da7a27ba8ab3a9217d64c) · 2026-12-28 · [d8-k2](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-28-size-949847d5e8a9.json) · [d16-k2](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-28-size-cb652c7d3a65.json) · [d32-k2](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-28-size-ab54bb5fcf27.json) · [d64-k2](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-28-size-c72cc9c711ad.json)

<div tabindex="0" markdown="1">

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Diamond · 8 · 2×2×2 | 7.181 | 3.706 | 1.937× | 902.50 | 903.18 | 8 | 32 | 1 | 8 | 2×2×2 | 24×24×24 | 0 | 1e-12 | Pass |
| Diamond · 16 · 2×2×2 | 12.581 | 5.739 | 2.192× | 1006.70 | 1007.89 | 16 | 64 | 1 | 8 | 2×2×2 | 48×24×24 | 0 | 1e-12 | Pass |
| Diamond · 32 · 2×2×2 | 24.248 | 10.284 | 2.358× | 1210.62 | 1209.86 | 32 | 128 | 1 | 8 | 2×2×2 | 48×48×24 | 0 | 1e-12 | Pass |
| Diamond · 64 · 2×2×2 | 59.560 | 23.722 | 2.511× | 1612.84 | 1610.27 | 64 | 256 | 1 | 8 | 2×2×2 | 48×48×48 | 1.02e-12 | 1e-12 | Pass |

</div>

The axes use the same log scale. Points below the diagonal are faster. N counts atoms. Layouts are MPI ranks × threads. Times and peak process RSS are medians. ΔE and ΔF are the largest absolute differences.

[Methods](https://github.com/cohsh/OpenMX-GitHub/blob/develop/docs/benchmarks.md) · [Details](https://github.com/cohsh/OpenMX-GitHub/blob/develop/BENCHMARKS.md) · [Measurement history](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/README.md)

## Key changes from upstream

- **Radial integrals.** Evaluate [spherical Bessel functions](https://github.com/cohsh/OpenMX-GitHub/blob/develop/openmx4.0/tests/README.md#numerical-checks) without per-point allocation. Use upward recurrence for large arguments and share the radial grid values between spin-orbit channels.
- **Atomic Hartree energy.** Integrate each distinct distance once per rank for a given ordered species pair and on-site flag. Reuse the result for energy, forces and stress while preserving [periodic image directions](https://github.com/cohsh/OpenMX-GitHub/blob/develop/openmx4.0/tests/README.md#atomic-hartree-checks).
- **DC-LNO.** Solve eligible [local eigenproblems](https://github.com/cohsh/OpenMX-GitHub/blob/develop/docs/benchmarks.md#local-dc-lno-solves) directly with LAPACK and retain the spectral method for poorly conditioned overlaps.
- **Band calculations.** For each k point and spin block, reuse the density matrix sum for all periodic images of an ordered atom pair. Cache eligible overlap transforms across SCF iterations within a [per-rank memory budget](https://github.com/cohsh/OpenMX-GitHub/blob/develop/openmx4.0/tests/README.md#band-reuse-and-mpi-layout).
- **Real-space grids.** Process independent grid points and Hamiltonian columns in parallel. Combine thread-local densities once per central atom to reduce synchronization for systems with many neighbors. See [grid timings](https://github.com/cohsh/OpenMX-GitHub/blob/develop/docs/profiling.md#attribute-a-change).
- **Forces and stress.** Reuse neutral projector products for forces on the center when both endpoints and the center share a rank and the pair sum is triangular. Uncontracted nonmagnetic and collinear calculations also share derivatives with the stress calculation. See the [force checks](https://github.com/cohsh/OpenMX-GitHub/blob/develop/docs/force-performance.md#local-projector-reuse).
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
