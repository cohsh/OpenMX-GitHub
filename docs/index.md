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

### Intel(R) Xeon(R) CPU Max 9480

2 sockets, 112 physical cores, 124.8 GiB · C Intel LLVM 2023.2.0 · Fortran unknown unknown · MPI unknown · OpenMP libiomp5 unknown · ScaLAPACK MKL unknown · MKL unknown · ELPA 2018.05.001 · [Environment](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/environments/464159eb3edeeb7e91ec8de8690ebddd911e23a62db68f7421db0f5c1131d4c3.json)

**standard v1** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Fork [5689faa](https://github.com/cohsh/OpenMX-GitHub/commit/5689faa28c828e2d99b300ffc6e2cf10bbae9c38) · 2027-01-01 · [Record](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2027-01-01-standard-945ad3f25861.json)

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
<line x1="246.93" y1="176.46" x2="366.00" y2="96.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="246.93" cy="176.46" r="3.5" />
<text x="373.00" y="101.00" text-anchor="start">BCC Fe · N=1 · 1 × 4 · 4.647×</text>
<line x1="254.80" y1="177.03" x2="366.00" y2="128.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="254.80" cy="177.03" r="3.5" />
<text x="373.00" y="133.00" text-anchor="start">C, diamond · N=2 · 1 × 4 · 5.408×</text>
<line x1="246.43" y1="177.22" x2="366.00" y2="160.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="246.43" cy="177.22" r="3.5" />
<text x="373.00" y="165.00" text-anchor="start">GaAs, zinc blende, SOC · N=2 · 1 × 4 · 4.669×</text>
<line x1="162.74" y1="210.51" x2="366.00" y2="192.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="162.74" cy="210.51" r="3.5" />
<text x="373.00" y="197.00" text-anchor="start">CH₄ · N=5 · 1 × 4 · 1.885×</text>
<text x="327.00" y="21.00" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">1×</text>
<text x="327.00" y="59.53" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">2×</text>
<text x="327.00" y="110.47" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">5×</text>
<text x="327.00" y="149.00" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">10×</text>
</svg>
{:/nomarkdown}

</div>

<div tabindex="0" markdown="1">

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Methane | 5.699 | 3.023 | 1.885× | 532.38 | 224.89 | 5 | 8 | 1 | 4 | 1×1×1 | 64×64×64 | 4.55e-10 | 9.9e-11 | Pass |
| Cdia | 29.853 | 5.521 | 5.408× | 659.39 | 259.49 | 2 | 26 | 1 | 4 | 1×1×2 | 16×16×16 | 0 | 1e-12 | Pass |
| GaAs · SOC | 25.683 | 5.501 | 4.669× | 986.48 | 331.49 | 2 | 26 | 1 | 4 | 3×3×3 | 24×24×24 | 6e-12 | 8e-12 | Pass |
| BCC Fe | 25.913 | 5.577 | 4.647× | 937.90 | 404.44 | 1 | 22 | 1 | 4 | 5×5×5 | 27×27×27 | 6e-12 | 1e-12 | Pass |

</div>

### AMD EPYC 7763 64-Core Processor

2 sockets, 128 physical cores, 251.2 GiB · C and Fortran Intel LLVM 2022.2.1 · Intel MPI 2021.12 · OpenMP libiomp5 2022.2.1 · ScaLAPACK MKL 2024.1 · MKL 2024.1 · ELPA 2018.05.001 · [Environment](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/environments/01ccb9d062687767acecd4cb0e07cdb04c9ca8a041912d417e1b54525c5029fd.json)

**standard v1 · Previous build (current version unmeasured)** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Fork [cca5cd1](https://github.com/cohsh/OpenMX-GitHub/commit/cca5cd1a554ca73617ba19f4ded865afb98065c8) · 2026-12-30 · [Record](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-30-standard-1e4474665cec.json)

<div tabindex="0" markdown="1">

{::nomarkdown}
<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 702 332" role="img" aria-label="Upstream and development wall times in seconds, logarithmic axes">
<line x1="66.00" y1="16.00" x2="66.00" y2="272.00" stroke="black" />
<line x1="66.00" y1="272.00" x2="322.00" y2="272.00" stroke="black" />
<line x1="66.00" y1="272.00" x2="66.00" y2="276.00" stroke="black" />
<line x1="62.00" y1="272.00" x2="66.00" y2="272.00" stroke="black" />
<text x="66.00" y="293.00" text-anchor="middle">1</text>
<text x="57.00" y="277.00" text-anchor="end">1</text>
<line x1="91.69" y1="272.00" x2="91.69" y2="276.00" stroke="black" />
<line x1="62.00" y1="246.31" x2="66.00" y2="246.31" stroke="black" />
<text x="91.69" y="293.00" text-anchor="middle">2</text>
<text x="57.00" y="251.31" text-anchor="end">2</text>
<line x1="125.65" y1="272.00" x2="125.65" y2="276.00" stroke="black" />
<line x1="62.00" y1="212.35" x2="66.00" y2="212.35" stroke="black" />
<text x="125.65" y="293.00" text-anchor="middle">5</text>
<text x="57.00" y="217.35" text-anchor="end">5</text>
<line x1="151.33" y1="272.00" x2="151.33" y2="276.00" stroke="black" />
<line x1="62.00" y1="186.67" x2="66.00" y2="186.67" stroke="black" />
<text x="151.33" y="293.00" text-anchor="middle">10</text>
<text x="57.00" y="191.67" text-anchor="end">10</text>
<line x1="177.02" y1="272.00" x2="177.02" y2="276.00" stroke="black" />
<line x1="62.00" y1="160.98" x2="66.00" y2="160.98" stroke="black" />
<text x="177.02" y="293.00" text-anchor="middle">20</text>
<text x="57.00" y="165.98" text-anchor="end">20</text>
<line x1="210.98" y1="272.00" x2="210.98" y2="276.00" stroke="black" />
<line x1="62.00" y1="127.02" x2="66.00" y2="127.02" stroke="black" />
<text x="210.98" y="293.00" text-anchor="middle">50</text>
<text x="57.00" y="132.02" text-anchor="end">50</text>
<line x1="236.67" y1="272.00" x2="236.67" y2="276.00" stroke="black" />
<line x1="62.00" y1="101.33" x2="66.00" y2="101.33" stroke="black" />
<text x="236.67" y="293.00" text-anchor="middle">100</text>
<text x="57.00" y="106.33" text-anchor="end">100</text>
<line x1="262.35" y1="272.00" x2="262.35" y2="276.00" stroke="black" />
<line x1="62.00" y1="75.65" x2="66.00" y2="75.65" stroke="black" />
<text x="262.35" y="293.00" text-anchor="middle">200</text>
<text x="57.00" y="80.65" text-anchor="end">200</text>
<line x1="296.31" y1="272.00" x2="296.31" y2="276.00" stroke="black" />
<line x1="62.00" y1="41.69" x2="66.00" y2="41.69" stroke="black" />
<text x="296.31" y="293.00" text-anchor="middle">500</text>
<text x="57.00" y="46.69" text-anchor="end">500</text>
<line x1="322.00" y1="272.00" x2="322.00" y2="276.00" stroke="black" />
<line x1="62.00" y1="16.00" x2="66.00" y2="16.00" stroke="black" />
<text x="322.00" y="293.00" text-anchor="middle">1000</text>
<text x="57.00" y="21.00" text-anchor="end">1000</text>
<line x1="66.00" y1="272.00" x2="322.00" y2="16.00" stroke="black" />
<line x1="91.69" y1="272.00" x2="322.00" y2="41.69" stroke="black" stroke-dasharray="4 4" opacity="0.55" />
<line x1="125.65" y1="272.00" x2="322.00" y2="75.65" stroke="black" stroke-dasharray="4 4" opacity="0.55" />
<line x1="151.33" y1="272.00" x2="322.00" y2="101.33" stroke="black" stroke-dasharray="4 4" opacity="0.55" />
<text x="194.00" y="318.00" text-anchor="middle">OpenMX 4.0.1 (s)</text>
<text x="-144.00" y="16.00" text-anchor="middle" transform="rotate(-90)">Development (s)</text>
<line x1="277.46" y1="101.58" x2="366.00" y2="80.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="277.46" cy="101.58" r="3.5" />
<text x="373.00" y="85.00" text-anchor="start">C · DC · N=216 · 1 × 8 · 3.027×</text>
<line x1="177.34" y1="199.47" x2="366.00" y2="112.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="177.34" cy="199.47" r="3.5" />
<text x="373.00" y="117.00" text-anchor="start">BCC Fe · N=1 · 1 × 4 · 2.850×</text>
<line x1="165.56" y1="206.81" x2="366.00" y2="144.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="165.56" cy="206.81" r="3.5" />
<text x="373.00" y="149.00" text-anchor="start">GaAs, zinc blende, SOC · N=2 · 1 × 4 · 2.528×</text>
<line x1="156.44" y1="217.93" x2="366.00" y2="176.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="156.44" cy="217.93" r="3.5" />
<text x="373.00" y="181.00" text-anchor="start">C, diamond · N=2 · 1 × 4 · 2.668×</text>
<line x1="109.90" y1="241.82" x2="366.00" y2="208.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="109.90" cy="241.82" r="3.5" />
<text x="373.00" y="213.00" text-anchor="start">CH₄ · N=5 · 1 × 4 · 1.448×</text>
<text x="327.00" y="21.00" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">1×</text>
<text x="327.00" y="46.69" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">2×</text>
<text x="327.00" y="80.65" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">5×</text>
<text x="327.00" y="106.33" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">10×</text>
</svg>
{:/nomarkdown}

</div>

<div tabindex="0" markdown="1">

| System | Upstream (s) | Earlier build (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Methane | 3.269 | 2.258 | 1.448× | 499.55 | 193.00 | 5 | 8 | 1 | 4 | 1×1×1 | 64×64×64 | 2.1e-11 | 3e-12 | Pass |
| Cdia | 11.476 | 4.302 | 2.668× | 625.61 | 232.35 | 2 | 26 | 1 | 4 | 1×1×2 | 16×16×16 | 0 | 1e-12 | Pass |
| GaAs · SOC | 14.679 | 5.807 | 2.528× | 955.11 | 315.53 | 2 | 26 | 1 | 4 | 3×3×3 | 24×24×24 | 3e-11 | 7e-12 | Pass |
| BCC Fe | 20.173 | 7.079 | 2.850× | 904.68 | 384.55 | 1 | 22 | 1 | 4 | 5×5×5 | 27×27×27 | 4.01e-12 | 1e-12 | Pass |

</div>

2 sockets, 128 physical cores, 251.2 GiB · C and Fortran Intel LLVM 2022.2.1 · Intel MPI 2021.12 · OpenMP libiomp5 2022.2.1 · ScaLAPACK MKL 2024.1 · MKL 2024.1 · ELPA 2018.05.001 · [Environment](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/environments/01ccb9d062687767acecd4cb0e07cdb04c9ca8a041912d417e1b54525c5029fd.json)

**large v1 · subset · Previous build (current version unmeasured)** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Fork [cca5cd1](https://github.com/cohsh/OpenMX-GitHub/commit/cca5cd1a554ca73617ba19f4ded865afb98065c8) · 2026-12-30 · [Record](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-30-large-45e18006d5c5.json)

<div tabindex="0" markdown="1">

| System | Upstream (s) | Earlier build (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| C · DC | 300.666 | 99.335 | 3.027× | 6293.01 | 4306.13 | 216 | 864 | 1 | 8 | 1×1×1 | 70×70×70 | 7.05e-12 | 1.2e-11 | Pass |

</div>

2 sockets, 128 physical cores, 251.2 GiB · C and Fortran Intel LLVM 2022.2.1 · Intel MPI 2021.12 · OpenMP libiomp5 2022.2.1 · ScaLAPACK MKL 2024.1 · MKL 2024.1 · ELPA 2018.05.001 · [Environment](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/environments/120ecf46d5bed565c15dbe25379b62f9e035356137d75e0a8a2f22b0be80f12a.json)

**large v1 · subset · Previous build (current version unmeasured)** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Fork [e8f66cf](https://github.com/cohsh/OpenMX-GitHub/commit/e8f66cf88e85c345b758bae44a3f0026abc0028f) · 2026-12-30 · [Record](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-30-large-ebaf66252503.json)

<div tabindex="0" markdown="1">

| System | Upstream (s) | Earlier build (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Methane · EF | 14.244 | 6.882 | 2.070× | 1215.88 | 247.13 | 5 | 16 | 1 | 8 | 1×1×1 | 70×63×70 | 3.1e-08 | 5.9e-08 | Pass |

</div>

2 sockets, 128 physical cores, 251.2 GiB · C and Fortran Intel LLVM 2022.2.1 · Intel MPI 2021.12 · OpenMP libiomp5 2022.2.1 · ScaLAPACK MKL 2024.1 · MKL 2024.1 · ELPA 2018.05.001 · [Environment](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/environments/92b64045038813dc826250e555800d0ad3ec57131e182a07ec8a161830878f4f.json)

**large v1 · subset · Previous build (current version unmeasured)** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Fork [bb15482](https://github.com/cohsh/OpenMX-GitHub/commit/bb1548241050de96ad84c5fd148b23c53bed2060) · 2026-12-30 · [Record](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-30-large-4c23436b7822.json)

<div tabindex="0" markdown="1">

| System | Upstream (s) | Earlier build (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Si · DC-LNO | 355.412 | 92.607 | 3.838× | 1318.54 | 1299.96 | 8 | 104 | 1 | 8 | 1×1×1 | 56×56×56 | 3.57e-08 | 3.93e-09 | Pass |

</div>

2 sockets, 128 physical cores, 251.2 GiB · C and Fortran Intel LLVM 2022.2.1 · Intel MPI 2021.12 · OpenMP libiomp5 2022.2.1 · ScaLAPACK MKL 2024.1 · MKL 2024.1 · ELPA 2018.05.001 · [Environment](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/environments/120ecf46d5bed565c15dbe25379b62f9e035356137d75e0a8a2f22b0be80f12a.json)

**materials v3 · subset · Previous build (current version unmeasured)** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Fork [7984a3c](https://github.com/cohsh/OpenMX-GitHub/commit/7984a3c3ceb89a959026a2aa5ad1a92ee980dbbc) · 2026-12-29 · [Record](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-857060ea1604.json)

<div tabindex="0" markdown="1">

| System | Upstream (s) | Earlier build (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| V(C₆H₆) chain | 63.457 | 28.958 | 2.191× | 2794.61 | 2399.24 | 13 | 151 | 1 | 4 | 1×1×7 | 162×162×32 | 1.2e-11 | 3e-12 | Pass |

</div>

2 sockets, 128 physical cores, 251.2 GiB · C and Fortran Intel LLVM 2022.2.1 · Intel MPI 2021.12 · OpenMP libiomp5 2022.2.1 · ScaLAPACK MKL 2024.1 · MKL 2024.1 · ELPA 2018.05.001 · Environments [120ecf46](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/environments/120ecf46d5bed565c15dbe25379b62f9e035356137d75e0a8a2f22b0be80f12a.json) · [92b64045](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/environments/92b64045038813dc826250e555800d0ad3ec57131e182a07ec8a161830878f4f.json)

**materials v3 · subset · Previous build (current version unmeasured)** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Fork [c74e398](https://github.com/cohsh/OpenMX-GitHub/commit/c74e398767a9b2c52d72cda3fbf4380ec130bd0d) · 2026-12-29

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
<line x1="236.60" y1="146.88" x2="366.00" y2="27.64" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="236.60" cy="146.88" r="3.5" />
<text x="373.00" y="32.64" text-anchor="start">Pd(111) · N=5 · 1 × 4 · 2.266×</text>
<line x1="227.55" y1="149.97" x2="366.00" y2="50.91" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="227.55" cy="149.97" r="3.5" />
<text x="373.00" y="55.91" text-anchor="start">Al(111) · N=5 · 1 × 4 · 2.036×</text>
<line x1="227.29" y1="150.58" x2="366.00" y2="74.18" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="227.29" cy="150.58" r="3.5" />
<text x="373.00" y="79.18" text-anchor="start">Ag(111) · N=5 · 1 × 4 · 2.049×</text>
<line x1="250.72" y1="151.26" x2="366.00" y2="97.45" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="250.72" cy="151.26" r="3.5" />
<text x="373.00" y="102.45" text-anchor="start">FeO · U · N=4 · 1 × 4 · 3.161×</text>
<line x1="251.36" y1="153.48" x2="366.00" y2="120.73" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="251.36" cy="153.48" r="3.5" />
<text x="373.00" y="125.73" text-anchor="start">FePt · N=4 · 1 × 4 · 3.328×</text>
<line x1="222.35" y1="157.62" x2="366.00" y2="144.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="222.35" cy="157.62" r="3.5" />
<text x="373.00" y="149.00" text-anchor="start">Au(111) · N=5 · 1 × 4 · 2.127×</text>
<line x1="226.79" y1="176.35" x2="366.00" y2="167.27" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="226.79" cy="176.35" r="3.5" />
<text x="373.00" y="172.27" text-anchor="start">CoO · U · N=4 · 1 × 4 · 3.228×</text>
<line x1="220.90" y1="191.24" x2="366.00" y2="190.55" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="220.90" cy="191.24" r="3.5" />
<text x="373.00" y="195.55" text-anchor="start">NiO · U · N=4 · 1 × 4 · 3.795×</text>
<line x1="177.83" y1="219.48" x2="366.00" y2="213.82" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="177.83" cy="219.48" r="3.5" />
<text x="373.00" y="218.82" text-anchor="start">Ca · fcc · N=1 · 1 × 4 · 2.906×</text>
<line x1="204.29" y1="220.55" x2="366.00" y2="237.09" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="204.29" cy="220.55" r="3.5" />
<text x="373.00" y="242.09" text-anchor="start">Cu · fcc · N=1 · 1 × 4 · 4.769×</text>
<line x1="134.60" y1="261.35" x2="366.00" y2="260.36" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="134.60" cy="261.35" r="3.5" />
<text x="373.00" y="265.36" text-anchor="start">NaCl · N=2 · 1 × 4 · 2.836×</text>
<text x="327.00" y="21.00" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">1×</text>
<text x="327.00" y="59.53" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">2×</text>
<text x="327.00" y="110.47" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">5×</text>
<text x="327.00" y="149.00" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">10×</text>
</svg>
{:/nomarkdown}

</div>

<div tabindex="0" markdown="1">

| System | Upstream (s) | Earlier build (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| [Ca · fcc](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-b2181d2ec176.json) | 23.640 | 8.134 | 2.906× | 1152.05 | 693.01 | 1 | 23 | 1 | 4 | 6×6×6 | 36×36×36 | 0 | 0 | Pass |
| [Cu · fcc](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-a71c303256b2.json) | 38.053 | 7.979 | 4.769× | 1016.48 | 381.95 | 1 | 34 | 1 | 4 | 6×6×6 | 20×20×20 | 1.99e-12 | 0 | Pass |
| [FePt](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-e370ae6a84d1.json) | 88.739 | 26.662 | 3.328× | 1354.54 | 802.15 | 4 | 64 | 1 | 4 | 4×4×4 | 32×32×32 | 4.84e-10 | 1.3e-11 | Pass |
| [NaCl](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-d66b05d6a5fd.json) | 10.862 | 3.830 | 2.836× | 942.93 | 301.92 | 2 | 21 | 1 | 4 | 4×4×4 | 24×24×24 | 0 | 0 | Pass |
| [CoO · U](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-da6466ce65e0.json) | 57.037 | 17.670 | 3.228× | 1217.74 | 768.89 | 4 | 76 | 1 | 4 | 3×3×3 | 28×28×28 | 2.66e-09 | 1.5e-09 | Pass |
| [FeO · U](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-84915ae98113.json) | 87.726 | 27.754 | 3.161× | 1423.48 | 765.09 | 4 | 76 | 1 | 4 | 3×3×3 | 28×28×28 | 5e-12 | 9e-12 | Pass |
| [NiO · U](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-f5149e06f64b.json) | 51.301 | 13.518 | 3.795× | 923.71 | 444.11 | 4 | 76 | 1 | 4 | 3×3×3 | 18×18×18 | 1.02e-12 | 9e-12 | Pass |
| [Al(111)](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-b6d13a96903c.json) | 57.819 | 28.401 | 2.036× | 1456.30 | 1154.58 | 5 | 70 | 1 | 4 | 1×4×4 | 729×25×25 | 6e-12 | 4e-12 | Pass |
| [Ag(111)](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-8e04e5c20457.json) | 57.554 | 28.092 | 2.049× | 1774.84 | 1281.82 | 5 | 70 | 1 | 4 | 1×4×4 | 735×27×27 | 5.49e-11 | 1.9e-11 | Pass |
| [Au(111)](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-ab7aa6b8cf59.json) | 52.657 | 24.752 | 2.127× | 1842.27 | 1297.02 | 5 | 70 | 1 | 4 | 1×4×4 | 735×27×27 | 3.96e-10 | 2e-12 | Pass |
| [Pd(111)](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-5a0ddd972873.json) | 68.045 | 30.027 | 2.266× | 1525.06 | 1227.75 | 5 | 70 | 1 | 4 | 1×4×4 | 700×25×25 | 3.7e-11 | 2.8e-11 | Pass |

</div>

2 sockets, 128 physical cores, 251.2 GiB · C and Fortran Intel LLVM 2022.2.1 · Intel MPI 2021.12 · OpenMP libiomp5 2022.2.1 · ScaLAPACK MKL 2024.1 · MKL 2024.1 · ELPA 2018.05.001 · Environments [01ccb9d0](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/environments/01ccb9d062687767acecd4cb0e07cdb04c9ca8a041912d417e1b54525c5029fd.json) · [120ecf46](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/environments/120ecf46d5bed565c15dbe25379b62f9e035356137d75e0a8a2f22b0be80f12a.json) · [8e8d9e7d](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/environments/8e8d9e7d8e71c37fb2c88aeca379c67d56ab932db362bbd3e3ff0b71b91b5d17.json) · [92b64045](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/environments/92b64045038813dc826250e555800d0ad3ec57131e182a07ec8a161830878f4f.json) · [de2d4460](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/environments/de2d4460d943ef6774d9cc5f3afe5aec89729e675c4cf658e84a12a45493937e.json)

**materials v3 · subset · Previous build (current version unmeasured)** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Fork [eef9e8d](https://github.com/cohsh/OpenMX-GitHub/commit/eef9e8d72e58f730045ddfaa880f45353d7fc39b) · 2026-12-29

<div tabindex="0" markdown="1">

{::nomarkdown}
<svg xmlns="http://www.w3.org/2000/svg" style="min-width: 803px" viewBox="0 0 803 433" role="img" aria-label="Upstream and development wall times in seconds, logarithmic axes">
<line x1="66.00" y1="16.00" x2="66.00" y2="373.00" stroke="black" />
<line x1="66.00" y1="373.00" x2="423.00" y2="373.00" stroke="black" />
<line x1="66.00" y1="373.00" x2="66.00" y2="377.00" stroke="black" />
<line x1="62.00" y1="373.00" x2="66.00" y2="373.00" stroke="black" />
<text x="66.00" y="394.00" text-anchor="middle">1</text>
<text x="57.00" y="378.00" text-anchor="end">1</text>
<line x1="108.99" y1="373.00" x2="108.99" y2="377.00" stroke="black" />
<line x1="62.00" y1="330.01" x2="66.00" y2="330.01" stroke="black" />
<text x="108.99" y="394.00" text-anchor="middle">2</text>
<text x="57.00" y="335.01" text-anchor="end">2</text>
<line x1="165.81" y1="373.00" x2="165.81" y2="377.00" stroke="black" />
<line x1="62.00" y1="273.19" x2="66.00" y2="273.19" stroke="black" />
<text x="165.81" y="394.00" text-anchor="middle">5</text>
<text x="57.00" y="278.19" text-anchor="end">5</text>
<line x1="208.80" y1="373.00" x2="208.80" y2="377.00" stroke="black" />
<line x1="62.00" y1="230.20" x2="66.00" y2="230.20" stroke="black" />
<text x="208.80" y="394.00" text-anchor="middle">10</text>
<text x="57.00" y="235.20" text-anchor="end">10</text>
<line x1="251.79" y1="373.00" x2="251.79" y2="377.00" stroke="black" />
<line x1="62.00" y1="187.21" x2="66.00" y2="187.21" stroke="black" />
<text x="251.79" y="394.00" text-anchor="middle">20</text>
<text x="57.00" y="192.21" text-anchor="end">20</text>
<line x1="308.61" y1="373.00" x2="308.61" y2="377.00" stroke="black" />
<line x1="62.00" y1="130.39" x2="66.00" y2="130.39" stroke="black" />
<text x="308.61" y="394.00" text-anchor="middle">50</text>
<text x="57.00" y="135.39" text-anchor="end">50</text>
<line x1="351.60" y1="373.00" x2="351.60" y2="377.00" stroke="black" />
<line x1="62.00" y1="87.40" x2="66.00" y2="87.40" stroke="black" />
<text x="351.60" y="394.00" text-anchor="middle">100</text>
<text x="57.00" y="92.40" text-anchor="end">100</text>
<line x1="394.59" y1="373.00" x2="394.59" y2="377.00" stroke="black" />
<line x1="62.00" y1="44.41" x2="66.00" y2="44.41" stroke="black" />
<text x="394.59" y="394.00" text-anchor="middle">200</text>
<text x="57.00" y="49.41" text-anchor="end">200</text>
<line x1="66.00" y1="373.00" x2="423.00" y2="16.00" stroke="black" />
<line x1="108.99" y1="373.00" x2="423.00" y2="58.99" stroke="black" stroke-dasharray="4 4" opacity="0.55" />
<line x1="165.81" y1="373.00" x2="423.00" y2="115.81" stroke="black" stroke-dasharray="4 4" opacity="0.55" />
<line x1="208.80" y1="373.00" x2="423.00" y2="158.80" stroke="black" stroke-dasharray="4 4" opacity="0.55" />
<text x="244.50" y="419.00" text-anchor="middle">OpenMX 4.0.1 (s)</text>
<text x="-194.50" y="16.00" text-anchor="middle" transform="rotate(-90)">Development (s)</text>
<line x1="401.16" y1="98.63" x2="467.00" y2="26.50" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="401.16" cy="98.63" r="3.5" />
<text x="474.00" y="31.50" text-anchor="start">Ni · fcc · N=4 · 1 × 4 · 2.665×</text>
<line x1="389.25" y1="101.09" x2="467.00" y2="47.50" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="389.25" cy="101.09" r="3.5" />
<text x="474.00" y="52.50" text-anchor="start">Bi₂Se₃ · SOC · N=5 · 1 × 4 · 2.288×</text>
<line x1="347.74" y1="145.95" x2="467.00" y2="68.50" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="347.74" cy="145.95" r="3.5" />
<text x="474.00" y="73.50" text-anchor="start">SrVO₃ · N=5 · 1 × 4 · 2.416×</text>
<line x1="349.68" y1="146.91" x2="467.00" y2="89.50" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="349.68" cy="146.91" r="3.5" />
<text x="474.00" y="94.50" text-anchor="start">Co · hcp · N=2 · 1 × 4 · 2.531×</text>
<line x1="319.78" y1="174.29" x2="467.00" y2="110.50" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="319.78" cy="174.29" r="3.5" />
<text x="474.00" y="115.50" text-anchor="start">V₂O₅ · N=14 · 1 × 4 · 2.430×</text>
<line x1="324.86" y1="177.64" x2="467.00" y2="131.50" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="324.86" cy="177.64" r="3.5" />
<text x="474.00" y="136.50" text-anchor="start">Mn · fcc, spin off · N=1 · 1 × 4 · 2.784×</text>
<line x1="313.70" y1="191.34" x2="467.00" y2="152.50" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="313.70" cy="191.34" r="3.5" />
<text x="474.00" y="157.50" text-anchor="start">VO₂ · rutile · N=6 · 1 × 4 · 2.901×</text>
<line x1="312.68" y1="193.76" x2="467.00" y2="173.50" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="312.68" cy="193.76" r="3.5" />
<text x="474.00" y="178.50" text-anchor="start">CaVO₃ · N=5 · 1 × 4 · 2.966×</text>
<line x1="294.21" y1="194.74" x2="467.00" y2="194.50" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="294.21" cy="194.74" r="3.5" />
<text x="474.00" y="199.50" text-anchor="start">Bi(111) · SOC · N=2 · 1 × 4 · 2.238×</text>
<line x1="298.70" y1="206.52" x2="467.00" y2="215.50" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="298.70" cy="206.52" r="3.5" />
<text x="474.00" y="220.50" text-anchor="start">ScN · N=2 · 1 × 4 · 2.909×</text>
<line x1="269.90" y1="225.98" x2="467.00" y2="236.50" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="269.90" cy="225.98" r="3.5" />
<text x="474.00" y="241.50" text-anchor="start">Al on Si(111) · N=10 · 1 × 4 · 2.502×</text>
<line x1="278.13" y1="228.81" x2="467.00" y2="257.50" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="278.13" cy="228.81" r="3.5" />
<text x="474.00" y="262.50" text-anchor="start">Si₇C · N=8 · 1 × 4 · 2.991×</text>
<line x1="253.30" y1="236.07" x2="467.00" y2="278.50" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="253.30" cy="236.07" r="3.5" />
<text x="474.00" y="283.50" text-anchor="start">TiO₂ · N=6 · 1 × 4 · 2.253×</text>
<line x1="258.92" y1="249.66" x2="467.00" y2="299.50" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="258.92" cy="249.66" r="3.5" />
<text x="474.00" y="304.50" text-anchor="start">TiN · N=2 · 1 × 4 · 3.070×</text>
<line x1="236.74" y1="256.23" x2="467.00" y2="320.50" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="236.74" cy="256.23" r="3.5" />
<text x="474.00" y="325.50" text-anchor="start">MoS₂ · N=3 · 1 × 4 · 2.388×</text>
<line x1="241.88" y1="266.48" x2="467.00" y2="341.50" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="241.88" cy="266.48" r="3.5" />
<text x="474.00" y="346.50" text-anchor="start">VN · N=2 · 1 × 4 · 3.060×</text>
<line x1="157.58" y1="315.21" x2="467.00" y2="362.50" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="157.58" cy="315.21" r="3.5" />
<text x="474.00" y="367.50" text-anchor="start">Graphene · buckled · N=2 · 1 × 4 · 1.724×</text>
<text x="428.00" y="21.00" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">1×</text>
<text x="428.00" y="63.99" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">2×</text>
<text x="428.00" y="120.81" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">5×</text>
<text x="428.00" y="163.80" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">10×</text>
</svg>
{:/nomarkdown}

</div>

<div tabindex="0" markdown="1">

| System | Upstream (s) | Earlier build (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| [Co · hcp](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-34d93a55ad20.json) | 96.959 | 38.304 | 2.531× | 1108.14 | 749.22 | 2 | 36 | 1 | 4 | 5×5×3 | 32×32×60 | 1.09e-10 | 6.9e-11 | Pass |
| [Ni · fcc](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-df9585e26adc.json) | 222.348 | 83.439 | 2.665× | 1596.78 | 1259.91 | 4 | 72 | 1 | 4 | 4×4×4 | 54×54×54 | 1.61e-10 | 4.7e-11 | Pass |
| [Mn · fcc, spin off](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-2aa48f99a895.json) | 64.970 | 23.339 | 2.784× | 1602.64 | 1122.54 | 1 | 34 | 1 | 4 | 6×6×6 | 36×36×36 | 3e-12 | 1e-12 | Pass |
| [ScN](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-bbae49ac9586.json) | 42.613 | 14.650 | 2.909× | 1079.08 | 704.27 | 2 | 27 | 1 | 4 | 4×4×4 | 28×28×28 | 9.95e-13 | 2e-12 | Pass |
| [TiN](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-271f035454af.json) | 22.437 | 7.307 | 3.070× | 855.06 | 465.84 | 2 | 27 | 1 | 4 | 4×4×4 | 27×27×27 | 3.91e-10 | 3e-12 | Pass |
| [VN](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-2b61ec677498.json) | 17.048 | 5.571 | 3.060× | 715.61 | 360.02 | 2 | 27 | 1 | 4 | 4×4×4 | 25×25×25 | 5.77e-10 | 1e-12 | Pass |
| [Bi(111) · SOC](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-bb29fe969a38.json) | 39.639 | 17.714 | 2.238× | 1509.77 | 1009.08 | 2 | 44 | 1 | 4 | 5×5×1 | 40×40×210 | 9.95e-13 | 6e-12 | Pass · [rejected run (mismatch)](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-17ddd094c289.json) |
| [Bi₂Se₃ · SOC](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-b3a26c872d34.json) | 183.511 | 80.193 | 2.288× | 2108.39 | 1478.57 | 5 | 109 | 1 | 4 | 3×3×3 | 48×48×48 | 4e-11 | 5.44e-10 | Pass |
| [CuGaS₂ · SOC](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-3fdc93340a3d.json) | — | — | — | — | — | 8 | 188 | 1 | 4 | 2×2×2 | — | — | — | incomplete |
| [MnO](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-9a87c09a09fe.json) | — | — | — | — | — | 4 | 28 | 1 | 4 | 3×3×3 | — | — | — | mismatch |
| [MoS₂](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-61e3900e9e06.json) | 15.692 | 6.572 | 2.388× | 771.94 | 422.85 | 3 | 31 | 1 | 4 | 5×5×1 | 24×24×840 | 9.95e-13 | 0 | Pass |
| [TiO₂](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-9aaccc557de7.json) | 20.494 | 9.097 | 2.253× | 1034.65 | 649.78 | 6 | 46 | 1 | 4 | 3×3×3 | 50×50×32 | 5.7e-11 | 4.25e-10 | Pass |
| [V₂O₅](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-d11fa84fda37.json) | 59.862 | 24.634 | 2.430× | 1441.40 | 1146.12 | 14 | 182 | 1 | 4 | 2×4×2 | 128×40×50 | 5.64e-10 | 1.91e-10 | Pass |
| [VO₂ · rutile](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-5504b4e2eac0.json) | 54.278 | 18.712 | 2.901× | 1230.34 | 754.95 | 6 | 104 | 1 | 4 | 3×3×3 | 48×48×30 | 9.95e-13 | 0 | Pass |
| [CaVO₃](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-0d9db52d6b59.json) | 53.387 | 17.997 | 2.966× | 1454.90 | 883.77 | 5 | 77 | 1 | 4 | 3×3×3 | 36×36×36 | 1.99e-12 | 1.1e-11 | Pass |
| [SrVO₃](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-73b0faab932c.json) | 93.969 | 38.901 | 2.416× | 1594.66 | 1062.27 | 5 | 70 | 1 | 4 | 3×3×3 | 40×40×40 | 1.48e-10 | 1.5e-11 | Pass · [rejected run (mismatch)](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-77d02242f215.json) |
| [Si₇C](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-9ce70dcef8fe.json) | 30.585 | 10.227 | 2.991× | 937.32 | 583.48 | 8 | 104 | 1 | 4 | 3×3×3 | 42×42×42 | 0 | 2e-12 | Pass |
| [Al on Si(111)](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-acf69c47c807.json) | 26.786 | 10.705 | 2.502× | 859.53 | 615.54 | 10 | 130 | 1 | 4 | 1×3×3 | 256×25×25 | 3.43e-10 | 1.9e-11 | Pass |
| [Graphene · buckled](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-72c6fafe7b1d.json) | 4.378 | 2.539 | 1.724× | 496.00 | 172.94 | 2 | 16 | 1 | 4 | 7×7×1 | 16×16×75 | 9e-11 | 4.45e-10 | Pass · [rejected run (mismatch)](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-3a188bb6338e.json) |

</div>

### GPU · NVIDIA GH200

1 socket, 72 physical cores, 212.9 GiB · Host Neoverse V2, GPU count 1, VRAM 97871 MiB · C GCC 12.4.0 · Fortran GNU Fortran 12.4.0 · Open MPI 4.1.6 · OpenMP libgomp unknown · OpenBLAS 0.3.21 · FFTW unknown · ELPA 2018.05.001 · CUDA 12.6.77 · GPU driver NVIDIA 615.71.09 · cuBLAS 12.6.4 · cuSOLVER 11.7.1 · NVBLAS 12.6.4 · [Environment](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/environments/37d053c0c719fc7ed328769ab49702797cb79859ae486791af9380cfa3807f83.json)

Both builds link NVBLAS. The fork also uses CUDA grid kernels. Each record lists GPU DGEMM calls through NVBLAS for both builds. The ratio includes all solver changes. Peak RSS covers host memory only.

**standard v1 · subset · Previous build (current version unmeasured)** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Fork [d8eb202](https://github.com/cohsh/OpenMX-GitHub/commit/d8eb2020f2153b71c0c13d75bb6176fdc9cdaf70) · 2026-12-29

<div tabindex="0" markdown="1">

{::nomarkdown}
<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 702 332" role="img" aria-label="Upstream and development wall times in seconds, logarithmic axes">
<line x1="66.00" y1="16.00" x2="66.00" y2="272.00" stroke="black" />
<line x1="66.00" y1="272.00" x2="322.00" y2="272.00" stroke="black" />
<line x1="66.00" y1="272.00" x2="66.00" y2="276.00" stroke="black" />
<line x1="62.00" y1="272.00" x2="66.00" y2="272.00" stroke="black" />
<text x="66.00" y="293.00" text-anchor="middle">1</text>
<text x="57.00" y="277.00" text-anchor="end">1</text>
<line x1="91.69" y1="272.00" x2="91.69" y2="276.00" stroke="black" />
<line x1="62.00" y1="246.31" x2="66.00" y2="246.31" stroke="black" />
<text x="91.69" y="293.00" text-anchor="middle">2</text>
<text x="57.00" y="251.31" text-anchor="end">2</text>
<line x1="125.65" y1="272.00" x2="125.65" y2="276.00" stroke="black" />
<line x1="62.00" y1="212.35" x2="66.00" y2="212.35" stroke="black" />
<text x="125.65" y="293.00" text-anchor="middle">5</text>
<text x="57.00" y="217.35" text-anchor="end">5</text>
<line x1="151.33" y1="272.00" x2="151.33" y2="276.00" stroke="black" />
<line x1="62.00" y1="186.67" x2="66.00" y2="186.67" stroke="black" />
<text x="151.33" y="293.00" text-anchor="middle">10</text>
<text x="57.00" y="191.67" text-anchor="end">10</text>
<line x1="177.02" y1="272.00" x2="177.02" y2="276.00" stroke="black" />
<line x1="62.00" y1="160.98" x2="66.00" y2="160.98" stroke="black" />
<text x="177.02" y="293.00" text-anchor="middle">20</text>
<text x="57.00" y="165.98" text-anchor="end">20</text>
<line x1="210.98" y1="272.00" x2="210.98" y2="276.00" stroke="black" />
<line x1="62.00" y1="127.02" x2="66.00" y2="127.02" stroke="black" />
<text x="210.98" y="293.00" text-anchor="middle">50</text>
<text x="57.00" y="132.02" text-anchor="end">50</text>
<line x1="236.67" y1="272.00" x2="236.67" y2="276.00" stroke="black" />
<line x1="62.00" y1="101.33" x2="66.00" y2="101.33" stroke="black" />
<text x="236.67" y="293.00" text-anchor="middle">100</text>
<text x="57.00" y="106.33" text-anchor="end">100</text>
<line x1="262.35" y1="272.00" x2="262.35" y2="276.00" stroke="black" />
<line x1="62.00" y1="75.65" x2="66.00" y2="75.65" stroke="black" />
<text x="262.35" y="293.00" text-anchor="middle">200</text>
<text x="57.00" y="80.65" text-anchor="end">200</text>
<line x1="296.31" y1="272.00" x2="296.31" y2="276.00" stroke="black" />
<line x1="62.00" y1="41.69" x2="66.00" y2="41.69" stroke="black" />
<text x="296.31" y="293.00" text-anchor="middle">500</text>
<text x="57.00" y="46.69" text-anchor="end">500</text>
<line x1="322.00" y1="272.00" x2="322.00" y2="276.00" stroke="black" />
<line x1="62.00" y1="16.00" x2="66.00" y2="16.00" stroke="black" />
<text x="322.00" y="293.00" text-anchor="middle">1000</text>
<text x="57.00" y="21.00" text-anchor="end">1000</text>
<line x1="66.00" y1="272.00" x2="322.00" y2="16.00" stroke="black" />
<line x1="91.69" y1="272.00" x2="322.00" y2="41.69" stroke="black" stroke-dasharray="4 4" opacity="0.55" />
<line x1="125.65" y1="272.00" x2="322.00" y2="75.65" stroke="black" stroke-dasharray="4 4" opacity="0.55" />
<line x1="151.33" y1="272.00" x2="322.00" y2="101.33" stroke="black" stroke-dasharray="4 4" opacity="0.55" />
<text x="194.00" y="318.00" text-anchor="middle">OpenMX 4.0.1 (s)</text>
<text x="-144.00" y="16.00" text-anchor="middle" transform="rotate(-90)">Development (s)</text>
<line x1="279.09" y1="192.32" x2="366.00" y2="112.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="279.09" cy="192.32" r="3.5" />
<text x="373.00" y="117.00" text-anchor="start">Si, diamond, LNO · N=8 · 1 × 8 · 36.590×</text>
<line x1="158.56" y1="222.19" x2="366.00" y2="144.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="158.56" cy="222.19" r="3.5" />
<text x="373.00" y="149.00" text-anchor="start">GaAs, zinc blende, SOC · N=2 · 1 × 4 · 3.169×</text>
<line x1="170.45" y1="225.35" x2="366.00" y2="176.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="170.45" cy="225.35" r="3.5" />
<text x="373.00" y="181.00" text-anchor="start">BCC Fe · N=1 · 1 × 4 · 4.757×</text>
<text x="327.00" y="21.00" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">1×</text>
<text x="327.00" y="46.69" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">2×</text>
<text x="327.00" y="80.65" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">5×</text>
<text x="327.00" y="106.33" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">10×</text>
</svg>
{:/nomarkdown}

</div>

<div tabindex="0" markdown="1">

| System | Upstream + NVBLAS (s) | Earlier build + CUDA (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| [BCC Fe](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-standard-ba9ddc1132da.json) | 16.751 | 3.521 | 4.757× | 1105.12 | 712.38 | 1 | 22 | 1 | 4 | 5×5×5 | 27×27×27 | 3.99e-12 | 0 | Pass |
| [GaAs · SOC](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-standard-4d62c8f8d856.json) | 12.153 | 3.835 | 3.169× | 1261.00 | 648.38 | 2 | 26 | 1 | 4 | 3×3×3 | 24×24×24 | 1.2e-11 | 5e-12 | Pass |

</div>

1 socket, 72 physical cores, 212.9 GiB · Host Neoverse V2, GPU count 1, VRAM 97871 MiB · C GCC 12.4.0 · Fortran GNU Fortran 12.4.0 · Open MPI 4.1.6 · OpenMP libgomp unknown · OpenBLAS 0.3.21 · FFTW unknown · ELPA 2018.05.001 · CUDA 12.6.77 · GPU driver NVIDIA 615.71.09 · cuBLAS 12.6.4 · cuSOLVER 11.7.1 · NVBLAS 12.6.4 · [Environment](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/environments/37d053c0c719fc7ed328769ab49702797cb79859ae486791af9380cfa3807f83.json)

Both builds link NVBLAS. The fork also uses cuSOLVER and CUDA grid kernels. Each record lists GPU DGEMM calls through NVBLAS for both builds. The ratio includes all solver changes. Peak RSS covers host memory only.

**large v1 · subset · Previous build (current version unmeasured)** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Fork [d8eb202](https://github.com/cohsh/OpenMX-GitHub/commit/d8eb2020f2153b71c0c13d75bb6176fdc9cdaf70) · 2026-12-29 · [Record](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-large-875366f9d856.json)

<div tabindex="0" markdown="1">

| System | Upstream + NVBLAS (s) | Earlier build + CUDA (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Si · DC-LNO | 314.157 | 8.586 | 36.590× | 1769.38 | 1779.75 | 8 | 104 | 1 | 8 | 1×1×1 | 56×56×56 | 4.91e-08 | 3.35e-09 | Pass |

</div>

### Intel(R) Xeon(R) Gold 6338 CPU @ 2.00GHz

2 sockets, 64 physical cores, 125.5 GiB · C and Fortran Intel LLVM 2023.1.0 · Intel MPI 2021.9.0 · OpenMP libiomp5 2023.1.0 · ScaLAPACK MKL 2023.1.0 · MKL 2023.1.0 · ELPA 2018.05.001 · [Environment](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/environments/b0293cf2bdee5f70811badda92accba92a4194e7bf39519b216d4d64bbf067da.json)

**standard v1 · Previous build (current version unmeasured)** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Fork [eef9e8d](https://github.com/cohsh/OpenMX-GitHub/commit/eef9e8d72e58f730045ddfaa880f45353d7fc39b) · 2026-12-29 · [Record](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-standard-c490b1432158.json)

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
<line x1="311.21" y1="80.66" x2="366.00" y2="80.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="311.21" cy="80.66" r="3.5" />
<text x="373.00" y="85.00" text-anchor="start">Si, diamond, LNO · N=8 · 1 × 8 · 3.358×</text>
<line x1="206.93" y1="180.05" x2="366.00" y2="112.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="206.93" cy="180.05" r="3.5" />
<text x="373.00" y="117.00" text-anchor="start">BCC Fe · N=1 · 1 × 4 · 3.009×</text>
<line x1="205.32" y1="185.69" x2="366.00" y2="144.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="205.32" cy="185.69" r="3.5" />
<text x="373.00" y="149.00" text-anchor="start">GaAs, zinc blende, SOC · N=2 · 1 × 4 · 3.294×</text>
<line x1="210.02" y1="189.61" x2="366.00" y2="176.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="210.02" cy="189.61" r="3.5" />
<text x="373.00" y="181.00" text-anchor="start">C, diamond · N=2 · 1 × 4 · 3.998×</text>
<line x1="135.15" y1="219.14" x2="366.00" y2="208.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="135.15" cy="219.14" r="3.5" />
<text x="373.00" y="213.00" text-anchor="start">CH₄ · N=5 · 1 × 4 · 1.442×</text>
<text x="327.00" y="21.00" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">1×</text>
<text x="327.00" y="51.83" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">2×</text>
<text x="327.00" y="92.57" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">5×</text>
<text x="327.00" y="123.40" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">10×</text>
</svg>
{:/nomarkdown}

</div>

<div tabindex="0" markdown="1">

| System | Upstream (s) | Earlier build (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Methane | 4.734 | 3.283 | 1.442× | 489.81 | 201.37 | 5 | 8 | 1 | 4 | 1×1×1 | 64×64×64 | 1.7e-11 | 2e-12 | Pass |
| Cdia | 25.492 | 6.376 | 3.998× | 622.82 | 229.70 | 2 | 26 | 1 | 4 | 1×1×2 | 16×16×16 | 0 | 1e-12 | Pass |
| GaAs · SOC | 22.936 | 6.964 | 3.294× | 942.61 | 314.74 | 2 | 26 | 1 | 4 | 3×3×3 | 24×24×24 | 8.98e-12 | 4e-12 | Pass |
| BCC Fe | 23.785 | 7.905 | 3.009× | 894.59 | 389.98 | 1 | 22 | 1 | 4 | 5×5×5 | 27×27×27 | 3.99e-12 | 1e-12 | Pass |

</div>

2 sockets, 64 physical cores, 125.5 GiB · C and Fortran Intel LLVM 2023.1.0 · Intel MPI 2021.9.0 · OpenMP libiomp5 2023.1.0 · ScaLAPACK MKL 2023.1.0 · MKL 2023.1.0 · ELPA 2018.05.001 · [Environment](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/environments/b0293cf2bdee5f70811badda92accba92a4194e7bf39519b216d4d64bbf067da.json)

**large v1 · subset · Previous build (current version unmeasured)** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Fork [eef9e8d](https://github.com/cohsh/OpenMX-GitHub/commit/eef9e8d72e58f730045ddfaa880f45353d7fc39b) · 2026-12-29 · [Record](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-large-154e0d445d31.json)

<div tabindex="0" markdown="1">

| System | Upstream (s) | Earlier build (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Si · DC-LNO | 248.109 | 73.887 | 3.358× | 1321.42 | 1303.28 | 8 | 104 | 1 | 8 | 1×1×1 | 56×56×56 | 4.07e-08 | 2.74e-09 | Pass |

</div>

2 sockets, 64 physical cores, 125.5 GiB · C and Fortran Intel LLVM 2023.1.0 · Intel MPI 2021.9.0 · OpenMP libiomp5 2023.1.0 · ScaLAPACK MKL 2023.1.0 · MKL 2023.1.0 · ELPA 2018.05.001 · [Environment](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/environments/b0293cf2bdee5f70811badda92accba92a4194e7bf39519b216d4d64bbf067da.json)

**large v1 · subset · Previous build (current version unmeasured)** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Fork [05690d7](https://github.com/cohsh/OpenMX-GitHub/commit/05690d7660ef3226c45328e1dbc8267210da27c4) · 2026-12-28 · [Record](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-28-large-90192116002f.json)

<div tabindex="0" markdown="1">

| System | Upstream (s) | Earlier build (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Methane · EF | 17.586 | 15.163 | 1.160× | 1192.95 | 254.48 | 5 | 16 | 1 | 8 | 1×1×1 | 70×63×70 | 2.46e-08 | 4.05e-08 | Pass |

</div>

### Neoverse V2

1 socket, 72 physical cores, 212.9 GiB · C GCC 12.4.0 · Fortran GNU Fortran 12.4.0 · Open MPI 4.1.6 · OpenMP libgomp unknown · OpenBLAS 0.3.21 · FFTW unknown · ELPA 2018.05.001 · [Environment](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/environments/9d297d4cc727aa88da806e2ac574df2510e396721a428613801c0aea9f439f3b.json)

**large v1 · subset · Previous build (current version unmeasured)** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Fork [eef9e8d](https://github.com/cohsh/OpenMX-GitHub/commit/eef9e8d72e58f730045ddfaa880f45353d7fc39b) · 2026-12-29 · [Record](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-large-27f42f2dac3c.json)

<div tabindex="0" markdown="1">

| System | Upstream (s) | Earlier build (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Si · DC-LNO | 363.719 | 97.675 | 3.724× | 1374.38 | 1331.38 | 8 | 104 | 1 | 8 | 1×1×1 | 56×56×56 | 4.09e-08 | 3.06e-09 | Pass |

</div>

The axes use the same log scale. Points below the diagonal are faster. N counts atoms. Layouts are MPI ranks × threads. Times and peak process RSS are medians. ΔE and ΔF are the largest absolute differences.

[Size, k-point and parallel series](https://github.com/cohsh/OpenMX-GitHub/blob/develop/BENCHMARKS.md#controlled-series)

[Methods](https://github.com/cohsh/OpenMX-GitHub/blob/develop/docs/benchmarks.md) · [Details](https://github.com/cohsh/OpenMX-GitHub/blob/develop/BENCHMARKS.md) · [Measurement history](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/README.md)

## Key changes from upstream

These are the main changes in this unofficial fork relative to unmodified [OpenMX](https://www.openmx-square.org/) with [patch 4.0.1](https://github.com/cohsh/OpenMX-GitHub/blob/develop/docs/openmx4.md). The [benchmark tables](https://github.com/cohsh/OpenMX-GitHub/blob/develop/BENCHMARKS.md) compare the complete programs under matched conditions.

- **Radial integrals.** Evaluate [spherical Bessel functions](https://github.com/cohsh/OpenMX-GitHub/blob/develop/openmx4.0/tests/README.md#numerical-checks) without per-point allocation. Reuse tabulated orbitals and nonlocal projectors across neighbor pairs, keeping spin-orbit channels distinct.
- **Atomic Hartree energy.** Integrate each distinct distance once per rank for a given ordered species pair and on-site flag. Reuse the result for energy, forces and stress while preserving [periodic image directions](https://github.com/cohsh/OpenMX-GitHub/blob/develop/openmx4.0/tests/README.md#atomic-hartree-checks).
- **DC-LNO.** Project Hamiltonian and overlap blocks in parallel by column. Solve eligible [local eigenproblems](https://github.com/cohsh/OpenMX-GitHub/blob/develop/docs/benchmarks.md#local-dc-lno-solves) with LAPACK or cuSOLVER. Both paths check overlap conditioning before accepting the eigenvectors.
- **Divide and conquer.** SCF and DOS share [local eigensystems](https://github.com/cohsh/OpenMX-GitHub/blob/develop/openmx4.0/tests/README.md#local-eigensystems). Reuse the overlap basis across SCF iterations and discard both spinor states for each excluded spatial mode. Store the retained eigenvector rows once per orbital and form pole residues from them as needed. See the [216-atom diamond comparison](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-30-large-45e18006d5c5.json) and the [GaAs spinor limitation](https://github.com/cohsh/OpenMX-GitHub/blob/develop/docs/benchmarks.md#spinor-dc-diagnostic).
- **DFT+U.** Reset the double-counting scheme for [each input to the C API](https://github.com/cohsh/OpenMX-GitHub/blob/develop/openmx4.0/tests/README.md#run-two-dftu-inputs-in-one-process). A preceding cFLL or cAMF calculation could suppress spin polarization in the next calculation, even with the Hubbard term disabled.
- **Krylov subspaces.** [Check the spin setting](https://github.com/cohsh/OpenMX-GitHub/blob/develop/openmx4.0/tests/README.md#krylov-spin-selection) so scalar and collinear LSDA-PW inputs can use Krylov. Both [OpenMP layouts](https://github.com/cohsh/OpenMX-GitHub/blob/develop/docs/benchmarks.md#order-n-solver-checks) project directly from the stored basis. Embedding uses batched matrix products in the existing projection workspace, with one temporary vector per worker when the workspace is too small. A subspace spanning the cluster avoids explicit multiplication by an identity basis.
- **Band calculations.** Distribute density matrix projections over central atoms and reuse the state sum for all periodic images of an ordered pair. Cache eligible overlap transforms across SCF iterations within a [per-rank memory budget](https://github.com/cohsh/OpenMX-GitHub/blob/develop/openmx4.0/tests/README.md#band-reuse-and-mpi-layout).
- **Real-space grids.** Reuse atomic grids at fixed geometry. On the CPU, [Hamiltonian integration](https://github.com/cohsh/OpenMX-GitHub/blob/develop/openmx4.0/source/Set_Hamiltonian.c) shares neighbor orbitals between adjacent rows and preserves the grid point order in each matrix element. [PBE exchange](https://github.com/cohsh/OpenMX-GitHub/blob/develop/openmx4.0/source/XC_PBE.c) evaluates identical spin contributions once when both densities and gradients match. Density and potential transfers between the atomic and FFT partitions share one [exchange routine](https://github.com/cohsh/OpenMX-GitHub/blob/develop/openmx4.0/tests/README.md#grid-redistribution) and copy points that stay on a rank directly.
- **Optional CUDA grids.** Share orbitals and overlap lists across spin components and SCF iterations for Hamiltonian integration and density contraction. The [single-rank device path](https://github.com/cohsh/OpenMX-GitHub/blob/develop/docs/benchmarks.md#optional-cuda-check) covers unpolarized, collinear and noncollinear calculations, including spin–orbit coupling.
- **Forces and stress.** Reuse neutral projector products for forces on the center when both endpoints and the center share a rank and the pair sum is triangular. Uncontracted nonmagnetic and collinear calculations also share derivatives with the stress calculation. See the [force checks](https://github.com/cohsh/OpenMX-GitHub/blob/develop/docs/force-performance.md#local-projector-reuse).
- **XMCD.** Apply the noncollinear spin constraint to overlap blocks that span MPI ranks. The [MnO test](https://github.com/cohsh/OpenMX-GitHub/blob/develop/openmx4.0/tests/README.md#xmcd-spin-constraint-across-ranks) checks total and site spin moments with one and two ranks.
- **Memory.** Size [two-center work arrays](https://github.com/cohsh/OpenMX-GitHub/blob/develop/docs/profiling.md#attribute-a-change) from the selected basis shells. Read local density blocks in place and skip FFT communication buffers for local transposes.
- **FFT grids.** Correct the highest positive frequency on [odd axes](https://github.com/cohsh/OpenMX-GitHub/blob/develop/docs/cpu-comparison.md#odd-and-even-grids) while preserving the even-grid Nyquist convention. Poisson, ESM, NEGF and SCF mixing share one [distributed transform](https://github.com/cohsh/OpenMX-GitHub/blob/develop/openmx4.0/tests/README.md#distributed-fft-checks) and keep its plans until the grid changes.
- **SCF mixing.** Check coefficients with a [common constrained solver](https://github.com/cohsh/OpenMX-GitHub/blob/develop/openmx4.0/source/pulay.c) and handle singular or nonfinite histories. In reciprocal space, reuse [inner products](https://github.com/cohsh/OpenMX-GitHub/blob/develop/openmx4.0/source/DIIS_Mixing_Rhok.c) between unchanged residuals on consecutive Pulay steps.
- **Closest Wannier functions.** Separate spin contributions to molecular-orbital guides in band calculations and restore the cluster partial density. [Guide checks](https://github.com/cohsh/OpenMX-GitHub/blob/develop/openmx4.0/tests/README.md#closest-wannier-functions) cover spin balance and invalid selections.
- **Regression tests.** Share the calculation driver across the CLI, C API and tests. Check SCF convergence at each [displacement or strain](https://github.com/cohsh/OpenMX-GitHub/blob/develop/openmx4.0/tests/README.md#force-and-stress-checks).
- **Analysis.** Add [command-line tools and optional skills](https://github.com/cohsh/OpenMX-GitHub/blob/develop/skills/README.md) for input checks, SCF diagnostics, convergence studies, band and DOS analysis, profiling and regression tests.

[Source code](https://github.com/cohsh/OpenMX-GitHub)

{::nomarkdown}
</body></html>
{:/nomarkdown}
