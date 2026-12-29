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

### AMD EPYC 7763 64-Core Processor

2 sockets, 128 physical cores, 251.2 GiB · C and Fortran Intel LLVM 2022.2.1 · Intel MPI 2021.12 · OpenMP libiomp5 2022.2.1 · ScaLAPACK MKL 2024.1 · MKL 2024.1 · ELPA 2018.05.001 · [Environment](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/environments/120ecf46d5bed565c15dbe25379b62f9e035356137d75e0a8a2f22b0be80f12a.json)

<div tabindex="0" markdown="1">

{::nomarkdown}
<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 702 332" role="img" aria-label="Upstream and development wall times in seconds, logarithmic axes">
<line x1="66.00" y1="16.00" x2="66.00" y2="272.00" stroke="black" />
<line x1="66.00" y1="272.00" x2="322.00" y2="272.00" stroke="black" />
<line x1="66.00" y1="272.00" x2="66.00" y2="276.00" stroke="black" />
<line x1="62.00" y1="272.00" x2="66.00" y2="272.00" stroke="black" />
<text x="66.00" y="293.00" text-anchor="middle">1</text>
<text x="57.00" y="277.00" text-anchor="end">1</text>
<line x1="117.38" y1="272.00" x2="117.38" y2="276.00" stroke="black" />
<line x1="62.00" y1="220.62" x2="66.00" y2="220.62" stroke="black" />
<text x="117.38" y="293.00" text-anchor="middle">2</text>
<text x="57.00" y="225.62" text-anchor="end">2</text>
<line x1="185.29" y1="272.00" x2="185.29" y2="276.00" stroke="black" />
<line x1="62.00" y1="152.71" x2="66.00" y2="152.71" stroke="black" />
<text x="185.29" y="293.00" text-anchor="middle">5</text>
<text x="57.00" y="157.71" text-anchor="end">5</text>
<line x1="236.67" y1="272.00" x2="236.67" y2="276.00" stroke="black" />
<line x1="62.00" y1="101.33" x2="66.00" y2="101.33" stroke="black" />
<text x="236.67" y="293.00" text-anchor="middle">10</text>
<text x="57.00" y="106.33" text-anchor="end">10</text>
<line x1="288.04" y1="272.00" x2="288.04" y2="276.00" stroke="black" />
<line x1="62.00" y1="49.96" x2="66.00" y2="49.96" stroke="black" />
<text x="288.04" y="293.00" text-anchor="middle">20</text>
<text x="57.00" y="54.96" text-anchor="end">20</text>
<line x1="66.00" y1="272.00" x2="322.00" y2="16.00" stroke="black" />
<line x1="117.38" y1="272.00" x2="322.00" y2="67.38" stroke="black" stroke-dasharray="4 4" opacity="0.55" />
<line x1="185.29" y1="272.00" x2="322.00" y2="135.29" stroke="black" stroke-dasharray="4 4" opacity="0.55" />
<line x1="236.67" y1="272.00" x2="322.00" y2="186.67" stroke="black" stroke-dasharray="4 4" opacity="0.55" />
<text x="194.00" y="318.00" text-anchor="middle">OpenMX 4.0.1 (s)</text>
<text x="-144.00" y="16.00" text-anchor="middle" transform="rotate(-90)">Development (s)</text>
<line x1="286.63" y1="125.47" x2="366.00" y2="96.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="286.63" cy="125.47" r="3.5" />
<text x="373.00" y="101.00" text-anchor="start">BCC Fe · N=1 · 1 × 4 · 2.717×</text>
<line x1="265.68" y1="140.30" x2="366.00" y2="128.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="265.68" cy="140.30" r="3.5" />
<text x="373.00" y="133.00" text-anchor="start">GaAs, zinc blende, SOC · N=2 · 1 × 4 · 2.502×</text>
<line x1="246.43" y1="164.32" x2="366.00" y2="160.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="246.43" cy="164.32" r="3.5" />
<text x="373.00" y="165.00" text-anchor="start">C, diamond · N=2 · 1 × 4 · 2.668×</text>
<line x1="152.99" y1="209.24" x2="366.00" y2="192.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="152.99" cy="209.24" r="3.5" />
<text x="373.00" y="197.00" text-anchor="start">CH₄ · N=5 · 1 × 4 · 1.387×</text>
<text x="327.00" y="21.00" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">1×</text>
<text x="327.00" y="72.38" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">2×</text>
<text x="327.00" y="140.29" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">5×</text>
<text x="327.00" y="191.67" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">10×</text>
</svg>
{:/nomarkdown}

</div>

**standard v1** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [c74e398](https://github.com/cohsh/OpenMX-GitHub/commit/c74e398767a9b2c52d72cda3fbf4380ec130bd0d) · 2026-12-29 · [Record](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-standard-da0b2db32f2b.json)

<div tabindex="0" markdown="1">

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Methane | 3.234 | 2.332 | 1.387× | 499.59 | 193.02 | 5 | 8 | 1 | 4 | 1×1×1 | 64×64×64 | 1.76e-10 | 2e-11 | Pass |
| Cdia | 11.408 | 4.275 | 2.668× | 625.59 | 233.09 | 2 | 26 | 1 | 4 | 1×1×2 | 16×16×16 | 0 | 1e-12 | Pass |
| GaAs · SOC | 14.792 | 5.911 | 2.502× | 955.54 | 315.43 | 2 | 26 | 1 | 4 | 3×3×3 | 24×24×24 | 7.99e-12 | 8e-12 | Pass |
| BCC Fe | 19.622 | 7.221 | 2.717× | 904.54 | 384.47 | 1 | 22 | 1 | 4 | 5×5×5 | 27×27×27 | 3e-12 | 1e-12 | Pass |

</div>

2 sockets, 128 physical cores, 251.2 GiB · C and Fortran Intel LLVM 2022.2.1 · Intel MPI 2021.12 · OpenMP libiomp5 2022.2.1 · ScaLAPACK MKL 2024.1 · MKL 2024.1 · ELPA 2018.05.001 · Environments [120ecf46](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/environments/120ecf46d5bed565c15dbe25379b62f9e035356137d75e0a8a2f22b0be80f12a.json) · [92b64045](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/environments/92b64045038813dc826250e555800d0ad3ec57131e182a07ec8a161830878f4f.json)

<div tabindex="0" markdown="1">

{::nomarkdown}
<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 702 332" role="img" aria-label="Upstream and development wall times in seconds, logarithmic axes">
<line x1="66.00" y1="16.00" x2="66.00" y2="272.00" stroke="black" />
<line x1="66.00" y1="272.00" x2="322.00" y2="272.00" stroke="black" />
<line x1="66.00" y1="272.00" x2="66.00" y2="276.00" stroke="black" />
<line x1="62.00" y1="272.00" x2="66.00" y2="272.00" stroke="black" />
<text x="66.00" y="293.00" text-anchor="middle">10</text>
<text x="57.00" y="277.00" text-anchor="end">10</text>
<line x1="117.38" y1="272.00" x2="117.38" y2="276.00" stroke="black" />
<line x1="62.00" y1="220.62" x2="66.00" y2="220.62" stroke="black" />
<text x="117.38" y="293.00" text-anchor="middle">20</text>
<text x="57.00" y="225.62" text-anchor="end">20</text>
<line x1="185.29" y1="272.00" x2="185.29" y2="276.00" stroke="black" />
<line x1="62.00" y1="152.71" x2="66.00" y2="152.71" stroke="black" />
<text x="185.29" y="293.00" text-anchor="middle">50</text>
<text x="57.00" y="157.71" text-anchor="end">50</text>
<line x1="236.67" y1="272.00" x2="236.67" y2="276.00" stroke="black" />
<line x1="62.00" y1="101.33" x2="66.00" y2="101.33" stroke="black" />
<text x="236.67" y="293.00" text-anchor="middle">100</text>
<text x="57.00" y="106.33" text-anchor="end">100</text>
<line x1="288.04" y1="272.00" x2="288.04" y2="276.00" stroke="black" />
<line x1="62.00" y1="49.96" x2="66.00" y2="49.96" stroke="black" />
<text x="288.04" y="293.00" text-anchor="middle">200</text>
<text x="57.00" y="54.96" text-anchor="end">200</text>
<line x1="66.00" y1="272.00" x2="322.00" y2="16.00" stroke="black" />
<line x1="117.38" y1="272.00" x2="322.00" y2="67.38" stroke="black" stroke-dasharray="4 4" opacity="0.55" />
<line x1="185.29" y1="272.00" x2="322.00" y2="135.29" stroke="black" stroke-dasharray="4 4" opacity="0.55" />
<line x1="236.67" y1="272.00" x2="322.00" y2="186.67" stroke="black" stroke-dasharray="4 4" opacity="0.55" />
<text x="194.00" y="318.00" text-anchor="middle">OpenMX 4.0.1 (s)</text>
<text x="-144.00" y="16.00" text-anchor="middle" transform="rotate(-90)">Development (s)</text>
<line x1="208.13" y1="190.50" x2="366.00" y2="96.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="208.13" cy="190.50" r="3.5" />
<text x="373.00" y="101.00" text-anchor="start">Pd(111) · N=5 · 1 × 4 · 2.266×</text>
<line x1="196.06" y1="194.63" x2="366.00" y2="128.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="196.06" cy="194.63" r="3.5" />
<text x="373.00" y="133.00" text-anchor="start">Al(111) · N=5 · 1 × 4 · 2.036×</text>
<line x1="195.72" y1="195.44" x2="366.00" y2="160.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="195.72" cy="195.44" r="3.5" />
<text x="373.00" y="165.00" text-anchor="start">Ag(111) · N=5 · 1 × 4 · 2.049×</text>
<line x1="189.13" y1="204.82" x2="366.00" y2="192.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="189.13" cy="204.82" r="3.5" />
<text x="373.00" y="197.00" text-anchor="start">Au(111) · N=5 · 1 × 4 · 2.127×</text>
<text x="327.00" y="21.00" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">1×</text>
<text x="327.00" y="72.38" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">2×</text>
<text x="327.00" y="140.29" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">5×</text>
<text x="327.00" y="191.67" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">10×</text>
</svg>
{:/nomarkdown}

</div>

**materials v3 · subset** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [c74e398](https://github.com/cohsh/OpenMX-GitHub/commit/c74e398767a9b2c52d72cda3fbf4380ec130bd0d) · 2026-12-29

<div tabindex="0" markdown="1">

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| [Al(111)](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-b6d13a96903c.json) | 57.819 | 28.401 | 2.036× | 1456.30 | 1154.58 | 5 | 70 | 1 | 4 | 1×4×4 | 729×25×25 | 6e-12 | 4e-12 | Pass |
| [Ag(111)](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-8e04e5c20457.json) | 57.554 | 28.092 | 2.049× | 1774.84 | 1281.82 | 5 | 70 | 1 | 4 | 1×4×4 | 735×27×27 | 5.49e-11 | 1.9e-11 | Pass |
| [Au(111)](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-ab7aa6b8cf59.json) | 52.657 | 24.752 | 2.127× | 1842.27 | 1297.02 | 5 | 70 | 1 | 4 | 1×4×4 | 735×27×27 | 3.96e-10 | 2e-12 | Pass |
| [Pd(111)](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-5a0ddd972873.json) | 68.045 | 30.027 | 2.266× | 1525.06 | 1227.75 | 5 | 70 | 1 | 4 | 1×4×4 | 700×25×25 | 3.7e-11 | 2.8e-11 | Pass |

</div>

The axes use the same log scale. Points below the diagonal are faster. N counts atoms. Layouts are MPI ranks × threads. Times and peak process RSS are medians. ΔE and ΔF are the largest absolute differences.

[Methods](https://github.com/cohsh/OpenMX-GitHub/blob/develop/docs/benchmarks.md) · [Details](https://github.com/cohsh/OpenMX-GitHub/blob/develop/BENCHMARKS.md) · [Measurement history](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/README.md)

## Key changes from upstream

These are the main changes in this unofficial fork relative to unmodified [OpenMX](https://www.openmx-square.org/) with [patch 4.0.1](https://github.com/cohsh/OpenMX-GitHub/blob/develop/docs/openmx4.md). The [benchmark tables](https://github.com/cohsh/OpenMX-GitHub/blob/develop/BENCHMARKS.md) compare the complete programs under matched conditions.

- **Radial integrals.** Evaluate [spherical Bessel functions](https://github.com/cohsh/OpenMX-GitHub/blob/develop/openmx4.0/tests/README.md#numerical-checks) without per-point allocation. Reuse tabulated orbitals and nonlocal projectors across neighbor pairs, keeping spin-orbit channels distinct.
- **Atomic Hartree energy.** Integrate each distinct distance once per rank for a given ordered species pair and on-site flag. Reuse the result for energy, forces and stress while preserving [periodic image directions](https://github.com/cohsh/OpenMX-GitHub/blob/develop/openmx4.0/tests/README.md#atomic-hartree-checks).
- **DC-LNO.** Project Hamiltonian and overlap blocks in parallel by column. Solve eligible [local eigenproblems](https://github.com/cohsh/OpenMX-GitHub/blob/develop/docs/benchmarks.md#local-dc-lno-solves) with LAPACK or cuSOLVER. Both paths check overlap conditioning before accepting the eigenvectors.
- **Band calculations.** Distribute density matrix projections over central atoms and reuse the state sum for all periodic images of an ordered pair. Cache eligible overlap transforms across SCF iterations within a [per-rank memory budget](https://github.com/cohsh/OpenMX-GitHub/blob/develop/openmx4.0/tests/README.md#band-reuse-and-mpi-layout).
- **Real-space grids.** Reuse atomic grids within a geometry and vectorize orbital contractions. Hamiltonian and force calculations now share the same local potential terms. The GGA grid routine reuses gradient storage when callers do not need separate derivatives. See [grid timings](https://github.com/cohsh/OpenMX-GitHub/blob/develop/docs/profiling.md#attribute-a-change).
- **Optional CUDA grids.** Reuse orbitals and overlap lists across SCF iterations for Hamiltonian integration and density contraction. The [device path](https://github.com/cohsh/OpenMX-GitHub/blob/develop/docs/benchmarks.md#optional-cuda-check) supports selected unpolarized calculations on one MPI rank.
- **Forces and stress.** Reuse neutral projector products for forces on the center when both endpoints and the center share a rank and the pair sum is triangular. Uncontracted nonmagnetic and collinear calculations also share derivatives with the stress calculation. See the [force checks](https://github.com/cohsh/OpenMX-GitHub/blob/develop/docs/force-performance.md#local-projector-reuse).
- **XMCD.** Apply the noncollinear spin constraint to overlap blocks that span MPI ranks. The [MnO test](https://github.com/cohsh/OpenMX-GitHub/blob/develop/openmx4.0/tests/README.md#xmcd-spin-constraint-across-ranks) checks total and site spin moments with one and two ranks.
- **Memory.** Size [two-center work arrays](https://github.com/cohsh/OpenMX-GitHub/blob/develop/docs/profiling.md#attribute-a-change) from the selected basis shells. Read local density blocks in place and skip FFT communication buffers for local transposes.
- **FFT grids.** Correct the highest positive frequency on [odd axes](https://github.com/cohsh/OpenMX-GitHub/blob/develop/docs/cpu-comparison.md#odd-and-even-grids) while preserving the even-grid Nyquist convention.
- **SCF mixing.** Check Pulay coefficients with a [common constrained solver](https://github.com/cohsh/OpenMX-GitHub/blob/develop/openmx4.0/source/pulay.c) and handle singular or nonfinite histories. Parallelize reciprocal-space weights and shift only the residual columns needed for later steps.
- **Closest Wannier functions.** Separate spin contributions to molecular-orbital guides in band calculations and restore the cluster partial density. [Guide checks](https://github.com/cohsh/OpenMX-GitHub/blob/develop/openmx4.0/tests/README.md#closest-wannier-functions) cover spin balance and invalid selections.
- **Regression tests.** Share the calculation driver across the CLI, C API and tests. Check SCF convergence at each [displacement or strain](https://github.com/cohsh/OpenMX-GitHub/blob/develop/openmx4.0/tests/README.md#force-and-stress-checks).
- **Analysis.** Add [command-line tools and optional skills](https://github.com/cohsh/OpenMX-GitHub/blob/develop/skills/README.md) for input checks, SCF diagnostics, convergence studies, band and DOS analysis, profiling and regression tests.

[Source code](https://github.com/cohsh/OpenMX-GitHub)

{::nomarkdown}
</body></html>
{:/nomarkdown}
