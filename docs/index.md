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
<line x1="292.90" y1="87.02" x2="366.00" y2="32.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="292.90" cy="87.02" r="3.5" />
<text x="373.00" y="37.00" text-anchor="start">C, diamond, 2×2×2 · N=64 · 1 × 8 · 2.126×</text>
<line x1="243.22" y1="132.25" x2="366.00" y2="64.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="243.22" cy="132.25" r="3.5" />
<text x="373.00" y="69.00" text-anchor="start">C, diamond, 2×2×2 · N=32 · 1 × 8 · 1.962×</text>
<line x1="241.07" y1="148.01" x2="366.00" y2="96.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="241.07" cy="148.01" r="3.5" />
<text x="373.00" y="101.00" text-anchor="start">BCC Fe · N=1 · 1 × 4 · 2.506×</text>
<line x1="239.64" y1="148.44" x2="366.00" y2="128.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="239.64" cy="148.44" r="3.5" />
<text x="373.00" y="133.00" text-anchor="start">GaAs, zinc blende, SOC · N=2 · 1 × 4 · 2.462×</text>
<line x1="245.68" y1="152.45" x2="366.00" y2="160.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="245.68" cy="152.45" r="3.5" />
<text x="373.00" y="165.00" text-anchor="start">C, diamond · N=2 · 1 × 4 · 2.949×</text>
<line x1="204.96" y1="166.23" x2="366.00" y2="192.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="204.96" cy="166.23" r="3.5" />
<text x="373.00" y="197.00" text-anchor="start">C, diamond, 2×2×2 · N=16 · 1 × 8 · 1.817×</text>
<line x1="174.52" y1="193.38" x2="366.00" y2="224.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="174.52" cy="193.38" r="3.5" />
<text x="373.00" y="229.00" text-anchor="start">C, diamond, 2×2×2 · N=8 · 1 × 8 · 1.712×</text>
<line x1="150.77" y1="202.34" x2="366.00" y2="256.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="150.77" cy="202.34" r="3.5" />
<text x="373.00" y="261.00" text-anchor="start">CH₄ · N=5 · 1 × 4 · 1.312×</text>
<text x="327.00" y="21.00" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">1×</text>
<text x="327.00" y="59.53" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">2×</text>
<text x="327.00" y="110.47" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">5×</text>
<text x="327.00" y="149.00" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">10×</text>
</svg>
{:/nomarkdown}

</div>

**standard v1** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [33870e4](https://github.com/cohsh/OpenMX-GitHub/commit/33870e42220b5c3b6dbcbbb919d8fe30ce69193a) · 2026-12-28 · [Record](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-28-standard-84e042d31fff.json)

<div tabindex="0" markdown="1">

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Methane | 4.594 | 3.501 | 1.312× | 489.61 | 490.02 | 5 | 8 | 1 | 4 | 1×1×1 | 64×64×64 | 5.8e-11 | 7e-12 | Pass |
| Cdia | 25.335 | 8.590 | 2.949× | 622.98 | 618.48 | 2 | 26 | 1 | 4 | 1×1×2 | 16×16×16 | 0 | 1e-12 | Pass |
| GaAs · SOC | 22.728 | 9.233 | 2.462× | 943.09 | 946.90 | 2 | 26 | 1 | 4 | 3×3×3 | 24×24×24 | 2.4e-11 | 4e-12 | Pass |
| BCC Fe | 23.322 | 9.305 | 2.506× | 894.78 | 896.37 | 1 | 22 | 1 | 4 | 5×5×5 | 27×27×27 | 6.99e-12 | 1e-12 | Pass |

</div>

2 sockets, 64 physical cores, 125.5 GiB · C and Fortran Intel LLVM 2023.1.0 · Intel MPI 2021.9.0 · OpenMP libiomp5 2023.1.0 · ScaLAPACK MKL 2023.1.0 · MKL 2023.1.0 · ELPA 2018.05.001 · [Environment](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/environments/b0293cf2bdee5f70811badda92accba92a4194e7bf39519b216d4d64bbf067da.json)

**size v2 · subset** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [33870e4](https://github.com/cohsh/OpenMX-GitHub/commit/33870e42220b5c3b6dbcbbb919d8fe30ce69193a) · 2026-12-28 · [d8-k2](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-28-size-0d6eec21fdff.json) · [d16-k2](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-28-size-9736c867dd2a.json) · [d32-k2](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-28-size-08de97c34905.json) · [d64-k2](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-28-size-37c0554f5199.json)

<div tabindex="0" markdown="1">

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Diamond · 8 · 2×2×2 | 7.044 | 4.114 | 1.712× | 900.70 | 903.12 | 8 | 32 | 1 | 8 | 2×2×2 | 24×24×24 | 0 | 1e-12 | Pass |
| Diamond · 16 · 2×2×2 | 12.180 | 6.704 | 1.817× | 1006.49 | 1005.96 | 16 | 64 | 1 | 8 | 2×2×2 | 48×24×24 | 0 | 1e-12 | Pass |
| Diamond · 32 · 2×2×2 | 24.239 | 12.354 | 1.962× | 1207.38 | 1211.67 | 32 | 128 | 1 | 8 | 2×2×2 | 48×48×24 | 0 | 1e-12 | Pass |
| Diamond · 64 · 2×2×2 | 59.250 | 27.873 | 2.126× | 1623.14 | 1613.66 | 64 | 256 | 1 | 8 | 2×2×2 | 48×48×48 | 9.66e-13 | 1e-12 | Pass |

</div>

The axes use the same log scale. Points below the diagonal are faster. N counts atoms. Layouts are MPI ranks × threads. Times and peak process RSS are medians. ΔE and ΔF are the largest absolute differences.

[Methods](https://github.com/cohsh/OpenMX-GitHub/blob/develop/docs/benchmarks.md) · [Details](https://github.com/cohsh/OpenMX-GitHub/blob/develop/BENCHMARKS.md) · [Measurement history](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/README.md)

## Key changes from upstream

- **Radial integrals.** Evaluate [spherical Bessel functions](https://github.com/cohsh/OpenMX-GitHub/blob/develop/openmx4.0/tests/README.md#numerical-checks) without per-point allocation. Use upward recurrence for large arguments and share the radial grid values between spin-orbit channels.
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
