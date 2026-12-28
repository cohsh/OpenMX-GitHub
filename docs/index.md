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
<line x1="104.53" y1="272.00" x2="104.53" y2="276.00" stroke="black" />
<line x1="62.00" y1="233.47" x2="66.00" y2="233.47" stroke="black" />
<text x="104.53" y="293.00" text-anchor="middle">2</text>
<text x="57.00" y="238.47" text-anchor="end">2</text>
<line x1="155.47" y1="272.00" x2="155.47" y2="276.00" stroke="black" />
<line x1="62.00" y1="182.53" x2="66.00" y2="182.53" stroke="black" />
<text x="155.47" y="293.00" text-anchor="middle">5</text>
<text x="57.00" y="187.53" text-anchor="end">5</text>
<line x1="194.00" y1="272.00" x2="194.00" y2="276.00" stroke="black" />
<line x1="62.00" y1="144.00" x2="66.00" y2="144.00" stroke="black" />
<text x="194.00" y="293.00" text-anchor="middle">10</text>
<text x="57.00" y="149.00" text-anchor="end">10</text>
<line x1="232.53" y1="272.00" x2="232.53" y2="276.00" stroke="black" />
<line x1="62.00" y1="105.47" x2="66.00" y2="105.47" stroke="black" />
<text x="232.53" y="293.00" text-anchor="middle">20</text>
<text x="57.00" y="110.47" text-anchor="end">20</text>
<line x1="283.47" y1="272.00" x2="283.47" y2="276.00" stroke="black" />
<line x1="62.00" y1="54.53" x2="66.00" y2="54.53" stroke="black" />
<text x="283.47" y="293.00" text-anchor="middle">50</text>
<text x="57.00" y="59.53" text-anchor="end">50</text>
<line x1="322.00" y1="272.00" x2="322.00" y2="276.00" stroke="black" />
<line x1="62.00" y1="16.00" x2="66.00" y2="16.00" stroke="black" />
<text x="322.00" y="293.00" text-anchor="middle">100</text>
<text x="57.00" y="21.00" text-anchor="end">100</text>
<line x1="66.00" y1="272.00" x2="322.00" y2="16.00" stroke="black" />
<line x1="104.53" y1="272.00" x2="322.00" y2="54.53" stroke="black" stroke-dasharray="4 4" opacity="0.55" />
<line x1="155.47" y1="272.00" x2="322.00" y2="105.47" stroke="black" stroke-dasharray="4 4" opacity="0.55" />
<line x1="194.00" y1="272.00" x2="322.00" y2="144.00" stroke="black" stroke-dasharray="4 4" opacity="0.55" />
<text x="194.00" y="318.00" text-anchor="middle">OpenMX 4.0.1 (s)</text>
<text x="-144.00" y="16.00" text-anchor="middle" transform="rotate(-90)">Development (s)</text>
<line x1="293.62" y1="115.97" x2="366.00" y2="30.22" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="293.62" cy="115.97" r="3.5" />
<text x="373.00" y="35.22" text-anchor="start">C, diamond, 2×2×2 · N=64 · 1 × 8 · 3.625×</text>
<line x1="225.38" y1="120.86" x2="366.00" y2="58.67" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="225.38" cy="120.86" r="3.5" />
<text x="373.00" y="63.67" text-anchor="start">CH₄, EF · N=5 · 1 × 8 · 1.160×</text>
<line x1="241.40" y1="154.53" x2="366.00" y2="87.11" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="241.40" cy="154.53" r="3.5" />
<text x="373.00" y="92.11" text-anchor="start">BCC Fe · N=1 · 1 × 4 · 2.835×</text>
<line x1="243.71" y1="161.18" x2="366.00" y2="115.56" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="243.71" cy="161.18" r="3.5" />
<text x="373.00" y="120.56" text-anchor="start">C, diamond, 2×2×2 · N=32 · 1 × 8 · 3.331×</text>
<line x1="239.83" y1="162.63" x2="366.00" y2="144.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="239.83" cy="162.63" r="3.5" />
<text x="373.00" y="149.00" text-anchor="start">GaAs, zinc blende, SOC · N=2 · 1 × 4 · 3.189×</text>
<line x1="245.77" y1="168.87" x2="366.00" y2="172.44" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="245.77" cy="168.87" r="3.5" />
<text x="373.00" y="177.44" text-anchor="start">C, diamond · N=2 · 1 × 4 · 3.969×</text>
<line x1="205.96" y1="191.32" x2="366.00" y2="200.89" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="205.96" cy="191.32" r="3.5" />
<text x="373.00" y="205.89" text-anchor="start">C, diamond, 2×2×2 · N=16 · 1 × 8 · 2.905×</text>
<line x1="151.88" y1="205.42" x2="366.00" y2="229.33" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="151.88" cy="205.42" r="3.5" />
<text x="373.00" y="234.33" text-anchor="start">CH₄ · N=5 · 1 × 4 · 1.415×</text>
<line x1="175.57" y1="214.32" x2="366.00" y2="257.78" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="175.57" cy="214.32" r="3.5" />
<text x="373.00" y="262.78" text-anchor="start">C, diamond, 2×2×2 · N=8 · 1 × 8 · 2.543×</text>
<text x="327.00" y="21.00" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">1×</text>
<text x="327.00" y="59.53" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">2×</text>
<text x="327.00" y="110.47" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">5×</text>
<text x="327.00" y="149.00" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">10×</text>
</svg>
{:/nomarkdown}

</div>

**standard v1** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [05690d7](https://github.com/cohsh/OpenMX-GitHub/commit/05690d7660ef3226c45328e1dbc8267210da27c4) · 2026-12-28 · [Record](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-28-standard-80f67d12f97c.json)

<div tabindex="0" markdown="1">

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Methane | 4.687 | 3.312 | 1.415× | 489.20 | 201.61 | 5 | 8 | 1 | 4 | 1×1×1 | 64×64×64 | 3e-11 | 4e-12 | Pass |
| Cdia | 25.378 | 6.393 | 3.969× | 624.72 | 233.39 | 2 | 26 | 1 | 4 | 1×1×2 | 16×16×16 | 0 | 1e-12 | Pass |
| GaAs · SOC | 22.808 | 7.152 | 3.189× | 944.92 | 321.75 | 2 | 26 | 1 | 4 | 3×3×3 | 24×24×24 | 1.7e-11 | 5e-12 | Pass |
| BCC Fe | 23.458 | 8.274 | 2.835× | 894.98 | 390.99 | 1 | 22 | 1 | 4 | 5×5×5 | 27×27×27 | 3e-12 | 1e-12 | Pass |

</div>

2 sockets, 64 physical cores, 125.5 GiB · C and Fortran Intel LLVM 2023.1.0 · Intel MPI 2021.9.0 · OpenMP libiomp5 2023.1.0 · ScaLAPACK MKL 2023.1.0 · MKL 2023.1.0 · ELPA 2018.05.001 · [Environment](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/environments/b0293cf2bdee5f70811badda92accba92a4194e7bf39519b216d4d64bbf067da.json)

**large v1 · subset** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [05690d7](https://github.com/cohsh/OpenMX-GitHub/commit/05690d7660ef3226c45328e1dbc8267210da27c4) · 2026-12-28 · [Record](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-28-large-90192116002f.json)

<div tabindex="0" markdown="1">

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Methane · EF | 17.586 | 15.163 | 1.160× | 1192.95 | 254.48 | 5 | 16 | 1 | 8 | 1×1×1 | 70×63×70 | 2.46e-08 | 4.05e-08 | Pass |

</div>

2 sockets, 64 physical cores, 125.5 GiB · C and Fortran Intel LLVM 2023.1.0 · Intel MPI 2021.9.0 · OpenMP libiomp5 2023.1.0 · ScaLAPACK MKL 2023.1.0 · MKL 2023.1.0 · ELPA 2018.05.001 · [Environment](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/environments/b0293cf2bdee5f70811badda92accba92a4194e7bf39519b216d4d64bbf067da.json)

**size v2 · subset** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [05690d7](https://github.com/cohsh/OpenMX-GitHub/commit/05690d7660ef3226c45328e1dbc8267210da27c4) · 2026-12-28 · [d8-k2](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-28-size-2eab9afeb564.json) · [d16-k2](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-28-size-31c3b1b46e4e.json) · [d32-k2](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-28-size-88e626b0b933.json) · [d64-k2](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-28-size-96458ec06bf3.json)

<div tabindex="0" markdown="1">

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Diamond · 8 · 2×2×2 | 7.179 | 2.823 | 2.543× | 902.93 | 237.89 | 8 | 32 | 1 | 8 | 2×2×2 | 24×24×24 | 0 | 1e-12 | Pass |
| Diamond · 16 · 2×2×2 | 12.400 | 4.269 | 2.905× | 1002.50 | 343.18 | 16 | 64 | 1 | 8 | 2×2×2 | 48×24×24 | 0 | 1e-12 | Pass |
| Diamond · 32 · 2×2×2 | 24.452 | 7.341 | 3.331× | 1207.12 | 558.13 | 32 | 128 | 1 | 8 | 2×2×2 | 48×48×24 | 0 | 1e-12 | Pass |
| Diamond · 64 · 2×2×2 | 60.021 | 16.557 | 3.625× | 1616.68 | 1005.84 | 64 | 256 | 1 | 8 | 2×2×2 | 48×48×48 | 1.02e-12 | 1e-12 | Pass |

</div>

The axes use the same log scale. Points below the diagonal are faster. N counts atoms. Layouts are MPI ranks × threads. Times and peak process RSS are medians. ΔE and ΔF are the largest absolute differences.

[Methods](https://github.com/cohsh/OpenMX-GitHub/blob/develop/docs/benchmarks.md) · [Details](https://github.com/cohsh/OpenMX-GitHub/blob/develop/BENCHMARKS.md) · [Measurement history](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/README.md)

## Key changes from upstream

- **Radial integrals.** Evaluate [spherical Bessel functions](https://github.com/cohsh/OpenMX-GitHub/blob/develop/openmx4.0/tests/README.md#numerical-checks) without per-point allocation. Reuse tabulated orbitals and nonlocal projectors across neighbor pairs, keeping spin-orbit channels distinct.
- **Atomic Hartree energy.** Integrate each distinct distance once per rank for a given ordered species pair and on-site flag. Reuse the result for energy, forces and stress while preserving [periodic image directions](https://github.com/cohsh/OpenMX-GitHub/blob/develop/openmx4.0/tests/README.md#atomic-hartree-checks).
- **DC-LNO.** Solve eligible [local eigenproblems](https://github.com/cohsh/OpenMX-GitHub/blob/develop/docs/benchmarks.md#local-dc-lno-solves) directly with LAPACK and retain the spectral method for poorly conditioned overlaps.
- **Band calculations.** Distribute density matrix projections over central atoms and reuse the state sum for all periodic images of an ordered pair. Cache eligible overlap transforms across SCF iterations within a [per-rank memory budget](https://github.com/cohsh/OpenMX-GitHub/blob/develop/openmx4.0/tests/README.md#band-reuse-and-mpi-layout).
- **Real-space grids.** Process independent grid points and Hamiltonian columns in parallel. Combine thread-local densities once per central atom to reduce synchronization for systems with many neighbors. See [grid timings](https://github.com/cohsh/OpenMX-GitHub/blob/develop/docs/profiling.md#attribute-a-change).
- **Forces and stress.** Reuse neutral projector products for forces on the center when both endpoints and the center share a rank and the pair sum is triangular. Uncontracted nonmagnetic and collinear calculations also share derivatives with the stress calculation. See the [force checks](https://github.com/cohsh/OpenMX-GitHub/blob/develop/docs/force-performance.md#local-projector-reuse).
- **XMCD.** Apply the noncollinear spin constraint to overlap blocks that span MPI ranks. The [MnO test](https://github.com/cohsh/OpenMX-GitHub/blob/develop/openmx4.0/tests/README.md#xmcd-spin-constraint-across-ranks) checks total and site spin moments with one and two ranks.
- **Memory.** Size [two-center work arrays](https://github.com/cohsh/OpenMX-GitHub/blob/develop/docs/profiling.md#attribute-a-change) from the selected basis shells. Read local density blocks in place and remove two FFT work arrays, saving [4 MiB of workspace for a 64³ grid on one rank](https://github.com/cohsh/OpenMX-GitHub/blob/develop/docs/cpu-comparison.md#elapsed-time-and-memory).
- **FFT grids.** Correct the highest positive frequency on [odd axes](https://github.com/cohsh/OpenMX-GitHub/blob/develop/docs/cpu-comparison.md#odd-and-even-grids) while preserving the even-grid Nyquist convention.
- **SCF mixing.** Use a [common constrained solver](https://github.com/cohsh/OpenMX-GitHub/blob/develop/openmx4.0/source/pulay.c) to check Pulay coefficients and handle singular or nonfinite histories.
- **Closest Wannier functions.** Separate spin contributions to molecular-orbital guides in band calculations and restore the cluster partial density. [Guide checks](https://github.com/cohsh/OpenMX-GitHub/blob/develop/openmx4.0/tests/README.md#closest-wannier-functions) cover spin balance and invalid selections.
- **Regression tests.** Share the calculation driver across the CLI, C API and tests. Check SCF convergence at each [displacement or strain](https://github.com/cohsh/OpenMX-GitHub/blob/develop/openmx4.0/tests/README.md#force-and-stress-checks).
- **Analysis.** Add [command-line tools and optional skills](https://github.com/cohsh/OpenMX-GitHub/blob/develop/skills/README.md) for input checks, SCF diagnostics, convergence studies, band and DOS analysis, profiling and regression tests.

[Unofficial fork](https://github.com/cohsh/OpenMX-GitHub) of [OpenMX](https://www.openmx-square.org/).

{::nomarkdown}
</body></html>
{:/nomarkdown}
