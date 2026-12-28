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

2 sockets, 128 physical cores, 251.2 GiB · C and Fortran Intel LLVM 2022.2.1 · Intel MPI 2021.12 · OpenMP libiomp5 2022.2.1 · ScaLAPACK MKL 2024.1 · MKL 2024.1 · ELPA 2018.05.001 · [Environment](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/environments/8e8d9e7d8e71c37fb2c88aeca379c67d56ab932db362bbd3e3ff0b71b91b5d17.json)

**Previous revision.** Current sources unmeasured for this study.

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
<line x1="288.28" y1="45.32" x2="366.00" y2="96.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="288.28" cy="45.32" r="3.5" />
<text x="373.00" y="101.00" text-anchor="start">BCC Fe · N=1 · 1 × 4 · 0.942×</text>
<line x1="264.97" y1="82.52" x2="366.00" y2="128.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="264.97" cy="82.52" r="3.5" />
<text x="373.00" y="133.00" text-anchor="start">GaAs, zinc blende, SOC · N=2 · 1 × 4 · 1.137×</text>
<line x1="246.67" y1="96.17" x2="366.00" y2="160.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="246.67" cy="96.17" r="3.5" />
<text x="373.00" y="165.00" text-anchor="start">C, diamond · N=2 · 1 × 4 · 1.067×</text>
<line x1="154.69" y1="183.00" x2="366.00" y2="192.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="154.69" cy="183.00" r="3.5" />
<text x="373.00" y="197.00" text-anchor="start">CH₄ · N=5 · 1 × 4 · 0.996×</text>
<text x="327.00" y="21.00" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">1×</text>
<text x="327.00" y="72.38" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">2×</text>
<text x="327.00" y="140.29" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">5×</text>
<text x="327.00" y="191.67" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">10×</text>
</svg>
{:/nomarkdown}

</div>

**standard v1** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [b12529e](https://github.com/cohsh/OpenMX-GitHub/commit/b12529e44b8251cf01d4e17c06a7a52456c40248) · 2026-12-28 · [Record](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-28-standard-06bf97dc9b28.json)

<div tabindex="0" markdown="1">

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Methane | 3.309 | 3.323 | 0.996× | 499.75 | 499.98 | 5 | 8 | 1 | 4 | 1×1×1 | 64×64×64 | 3.4e-11 | 4e-12 | Pass |
| Cdia | 11.445 | 10.722 | 1.067× | 625.62 | 625.64 | 2 | 26 | 1 | 4 | 1×1×2 | 16×16×16 | 0 | 1e-12 | Pass |
| GaAs · SOC | 14.650 | 12.889 | 1.137× | 955.20 | 955.44 | 2 | 26 | 1 | 4 | 3×3×3 | 24×24×24 | 7.99e-12 | 5e-12 | Pass |
| BCC Fe | 20.063 | 21.290 | 0.942× | 904.68 | 905.23 | 1 | 22 | 1 | 4 | 5×5×5 | 27×27×27 | 6e-12 | 0 | Pass |

</div>

2 sockets, 128 physical cores, 251.2 GiB · C and Fortran Intel LLVM 2022.2.1 · Intel MPI 2021.12 · OpenMP libiomp5 2022.2.1 · ScaLAPACK MKL 2024.1 · MKL 2024.1 · ELPA 2018.05.001 · [Environment](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/environments/8e8d9e7d8e71c37fb2c88aeca379c67d56ab932db362bbd3e3ff0b71b91b5d17.json)

**Previous revision.** Current sources unmeasured for this study.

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
<line x1="288.25" y1="45.09" x2="366.00" y2="96.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="288.25" cy="45.09" r="3.5" />
<text x="373.00" y="101.00" text-anchor="start">BCC Fe · N=1 · 1 × 4 · 0.939×</text>
<line x1="265.14" y1="82.15" x2="366.00" y2="128.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="265.14" cy="82.15" r="3.5" />
<text x="373.00" y="133.00" text-anchor="start">GaAs, zinc blende, SOC · N=2 · 1 × 4 · 1.133×</text>
<line x1="246.79" y1="95.87" x2="366.00" y2="160.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="246.79" cy="95.87" r="3.5" />
<text x="373.00" y="165.00" text-anchor="start">C, diamond · N=2 · 1 × 4 · 1.065×</text>
<line x1="153.61" y1="181.97" x2="366.00" y2="192.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="153.61" cy="181.97" r="3.5" />
<text x="373.00" y="197.00" text-anchor="start">CH₄ · N=5 · 1 × 4 · 0.968×</text>
<text x="327.00" y="21.00" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">1×</text>
<text x="327.00" y="72.38" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">2×</text>
<text x="327.00" y="140.29" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">5×</text>
<text x="327.00" y="191.67" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">10×</text>
</svg>
{:/nomarkdown}

</div>

**standard v1** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [2f22374](https://github.com/cohsh/OpenMX-GitHub/commit/2f22374d1d81a8611abf572032107134e5bd3626) · 2026-12-28 · [Record](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-28-standard-7624db2485dc.json)

<div tabindex="0" markdown="1">

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Methane | 3.261 | 3.369 | 0.968× | 499.72 | 499.66 | 5 | 8 | 1 | 4 | 1×1×1 | 64×64×64 | 1.6e-11 | 2e-12 | Pass, mixed timing |
| Cdia | 11.464 | 10.765 | 1.065× | 625.64 | 625.46 | 2 | 26 | 1 | 4 | 1×1×2 | 16×16×16 | 1.1e-11 | 9.7e-11 | Pass |
| GaAs · SOC | 14.683 | 12.954 | 1.133× | 955.40 | 955.62 | 2 | 26 | 1 | 4 | 3×3×3 | 24×24×24 | 1.3e-11 | 5e-12 | Pass |
| BCC Fe | 20.056 | 21.358 | 0.939× | 904.70 | 905.34 | 1 | 22 | 1 | 4 | 5×5×5 | 27×27×27 | 2e-12 | 1e-12 | Pass |

</div>

2 sockets, 128 physical cores, 251.2 GiB · C and Fortran Intel LLVM 2022.2.1 · Intel MPI 2021.12 · OpenMP libiomp5 2022.2.1 · ScaLAPACK MKL 2024.1 · MKL 2024.1 · ELPA 2018.05.001 · [Environment](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/environments/92b64045038813dc826250e555800d0ad3ec57131e182a07ec8a161830878f4f.json)

**Previous revision.** Current sources unmeasured for this study.

<div tabindex="0" markdown="1">

{::nomarkdown}
<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 702 332" role="img" aria-label="Upstream and development wall times in seconds, logarithmic axes">
<line x1="66.00" y1="16.00" x2="66.00" y2="272.00" stroke="black" />
<line x1="66.00" y1="272.00" x2="322.00" y2="272.00" stroke="black" />
<line x1="99.96" y1="272.00" x2="99.96" y2="276.00" stroke="black" />
<line x1="62.00" y1="238.04" x2="66.00" y2="238.04" stroke="black" />
<text x="99.96" y="293.00" text-anchor="middle">5</text>
<text x="57.00" y="243.04" text-anchor="end">5</text>
<line x1="151.33" y1="272.00" x2="151.33" y2="276.00" stroke="black" />
<line x1="62.00" y1="186.67" x2="66.00" y2="186.67" stroke="black" />
<text x="151.33" y="293.00" text-anchor="middle">10</text>
<text x="57.00" y="191.67" text-anchor="end">10</text>
<line x1="202.71" y1="272.00" x2="202.71" y2="276.00" stroke="black" />
<line x1="62.00" y1="135.29" x2="66.00" y2="135.29" stroke="black" />
<text x="202.71" y="293.00" text-anchor="middle">20</text>
<text x="57.00" y="140.29" text-anchor="end">20</text>
<line x1="270.62" y1="272.00" x2="270.62" y2="276.00" stroke="black" />
<line x1="62.00" y1="67.38" x2="66.00" y2="67.38" stroke="black" />
<text x="270.62" y="293.00" text-anchor="middle">50</text>
<text x="57.00" y="72.38" text-anchor="end">50</text>
<line x1="322.00" y1="272.00" x2="322.00" y2="276.00" stroke="black" />
<line x1="62.00" y1="16.00" x2="66.00" y2="16.00" stroke="black" />
<text x="322.00" y="293.00" text-anchor="middle">100</text>
<text x="57.00" y="21.00" text-anchor="end">100</text>
<line x1="66.00" y1="272.00" x2="322.00" y2="16.00" stroke="black" />
<line x1="117.38" y1="272.00" x2="322.00" y2="67.38" stroke="black" stroke-dasharray="4 4" opacity="0.55" />
<line x1="185.29" y1="272.00" x2="322.00" y2="135.29" stroke="black" stroke-dasharray="4 4" opacity="0.55" />
<line x1="236.67" y1="272.00" x2="322.00" y2="186.67" stroke="black" stroke-dasharray="4 4" opacity="0.55" />
<text x="194.00" y="318.00" text-anchor="middle">OpenMX 4.0.1 (s)</text>
<text x="-144.00" y="16.00" text-anchor="middle" transform="rotate(-90)">Development (s)</text>
<line x1="147.29" y1="192.80" x2="366.00" y2="128.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="147.29" cy="192.80" r="3.5" />
<text x="373.00" y="133.00" text-anchor="start">C, diamond, 2×2×2 · N=16 · 1 × 8 · 1.028×</text>
<line x1="116.27" y1="222.60" x2="366.00" y2="160.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="116.27" cy="222.60" r="3.5" />
<text x="373.00" y="165.00" text-anchor="start">C, diamond, 2×2×2 · N=8 · 1 × 8 · 1.012×</text>
<text x="327.00" y="21.00" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">1×</text>
<text x="327.00" y="72.38" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">2×</text>
<text x="327.00" y="140.29" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">5×</text>
<text x="327.00" y="191.67" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">10×</text>
</svg>
{:/nomarkdown}

</div>

**size v2 · subset** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [56864d2](https://github.com/cohsh/OpenMX-GitHub/commit/56864d2f89de85e41fd21ff242bf51f1efda1446) · 2026-12-28 · [d8-k2](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-28-size-705444875cce.json) · [d16-k2](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-28-size-4c45c517687b.json)

<div tabindex="0" markdown="1">

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Diamond · 8 · 2×2×2 | 6.231 | 6.158 | 1.012× | 913.26 | 913.61 | 8 | 32 | 1 | 8 | 2×2×2 | 24×24×24 | 0 | 1e-12 | Pass |
| Diamond · 16 · 2×2×2 | 9.469 | 9.206 | 1.028× | 1015.14 | 1015.84 | 16 | 64 | 1 | 8 | 2×2×2 | 48×24×24 | 0 | 1e-12 | Pass |

</div>

### Intel(R) Xeon(R) Gold 6338 CPU @ 2.00GHz

2 sockets, 64 physical cores, 125.5 GiB · C and Fortran Intel LLVM 2023.1.0 · Intel MPI 2021.9.0 · OpenMP libiomp5 2023.1.0 · ScaLAPACK MKL 2023.1.0 · MKL 2023.1.0 · ELPA 2018.05.001 · [Environment](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/environments/b0293cf2bdee5f70811badda92accba92a4194e7bf39519b216d4d64bbf067da.json)

**Previous revision.** Current sources unmeasured for this study.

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
<line x1="308.26" y1="90.88" x2="366.00" y2="80.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="308.26" cy="90.88" r="3.5" />
<text x="373.00" y="85.00" text-anchor="start">Si, diamond, LNO · N=8 · 1 × 8 · 3.003×</text>
<line x1="181.62" y1="164.87" x2="366.00" y2="112.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="181.62" cy="164.87" r="3.5" />
<text x="373.00" y="117.00" text-anchor="start">C, diamond · N=2 · 1 × 4 · 1.165×</text>
<line x1="175.47" y1="175.19" x2="366.00" y2="144.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="175.47" cy="175.19" r="3.5" />
<text x="373.00" y="149.00" text-anchor="start">GaAs, zinc blende, SOC · N=2 · 1 × 4 · 1.256×</text>
<line x1="176.99" y1="177.68" x2="366.00" y2="176.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="176.99" cy="177.68" r="3.5" />
<text x="373.00" y="181.00" text-anchor="start">BCC Fe · N=1 · 1 × 4 · 1.350×</text>
<line x1="86.81" y1="251.32" x2="366.00" y2="208.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="86.81" cy="251.32" r="3.5" />
<text x="373.00" y="213.00" text-anchor="start">CH₄ · N=5 · 1 × 4 · 1.002×</text>
<text x="327.00" y="21.00" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">1×</text>
<text x="327.00" y="59.53" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">2×</text>
<text x="327.00" y="110.47" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">5×</text>
<text x="327.00" y="149.00" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">10×</text>
</svg>
{:/nomarkdown}

</div>

**standard v1** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [c869f0f](https://github.com/cohsh/OpenMX-GitHub/commit/c869f0fa05287d07d427de1c86b65f164c390028) · 2026-12-28 · [Record](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-28-standard-31b7461cc4cb.json)

<div tabindex="0" markdown="1">

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Methane | 4.598 | 4.587 | 1.002× | 489.93 | 490.12 | 5 | 8 | 1 | 4 | 1×1×1 | 64×64×64 | 1.9e-11 | 2e-12 | Pass, mixed timing |
| Cdia | 25.310 | 21.723 | 1.165× | 622.18 | 623.72 | 2 | 26 | 1 | 4 | 1×1×2 | 16×16×16 | 0 | 1e-12 | Pass |
| GaAs · SOC | 22.658 | 18.043 | 1.256× | 944.91 | 945.54 | 2 | 26 | 1 | 4 | 3×3×3 | 24×24×24 | 9.01e-12 | 3e-12 | Pass |
| BCC Fe | 23.288 | 17.254 | 1.350× | 896.27 | 897.67 | 1 | 22 | 1 | 4 | 5×5×5 | 27×27×27 | 5e-12 | 1e-12 | Pass |

</div>

2 sockets, 64 physical cores, 125.5 GiB · C and Fortran Intel LLVM 2023.1.0 · Intel MPI 2021.9.0 · OpenMP libiomp5 2023.1.0 · ScaLAPACK MKL 2023.1.0 · MKL 2023.1.0 · ELPA 2018.05.001 · [Environment](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/environments/b0293cf2bdee5f70811badda92accba92a4194e7bf39519b216d4d64bbf067da.json)

**Previous revision.** Current sources unmeasured for this study.

**large v1 · subset** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [c869f0f](https://github.com/cohsh/OpenMX-GitHub/commit/c869f0fa05287d07d427de1c86b65f164c390028) · 2026-12-28 · [Record](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-28-large-c53cd0c9779e.json)

<div tabindex="0" markdown="1">

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Si · DC-LNO | 246.965 | 82.228 | 3.003× | 1342.62 | 1334.38 | 8 | 104 | 1 | 8 | 1×1×1 | 56×56×56 | 4.62e-08 | 2.66e-09 | Pass |

</div>

2 sockets, 64 physical cores, 125.5 GiB · C and Fortran Intel LLVM 2023.1.0 · Intel MPI 2021.9.0 · OpenMP libiomp5 2023.1.0 · ScaLAPACK MKL 2023.1.0 · MKL 2023.1.0 · ELPA 2018.05.001 · [Environment](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/environments/b0293cf2bdee5f70811badda92accba92a4194e7bf39519b216d4d64bbf067da.json)

**Previous revision.** Current sources unmeasured for this study.

<div tabindex="0" markdown="1">

{::nomarkdown}
<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 702 332" role="img" aria-label="Upstream and development wall times in seconds, logarithmic axes">
<line x1="66.00" y1="16.00" x2="66.00" y2="272.00" stroke="black" />
<line x1="66.00" y1="272.00" x2="322.00" y2="272.00" stroke="black" />
<line x1="99.96" y1="272.00" x2="99.96" y2="276.00" stroke="black" />
<line x1="62.00" y1="238.04" x2="66.00" y2="238.04" stroke="black" />
<text x="99.96" y="293.00" text-anchor="middle">5</text>
<text x="57.00" y="243.04" text-anchor="end">5</text>
<line x1="151.33" y1="272.00" x2="151.33" y2="276.00" stroke="black" />
<line x1="62.00" y1="186.67" x2="66.00" y2="186.67" stroke="black" />
<text x="151.33" y="293.00" text-anchor="middle">10</text>
<text x="57.00" y="191.67" text-anchor="end">10</text>
<line x1="202.71" y1="272.00" x2="202.71" y2="276.00" stroke="black" />
<line x1="62.00" y1="135.29" x2="66.00" y2="135.29" stroke="black" />
<text x="202.71" y="293.00" text-anchor="middle">20</text>
<text x="57.00" y="140.29" text-anchor="end">20</text>
<line x1="270.62" y1="272.00" x2="270.62" y2="276.00" stroke="black" />
<line x1="62.00" y1="67.38" x2="66.00" y2="67.38" stroke="black" />
<text x="270.62" y="293.00" text-anchor="middle">50</text>
<text x="57.00" y="72.38" text-anchor="end">50</text>
<line x1="322.00" y1="272.00" x2="322.00" y2="276.00" stroke="black" />
<line x1="62.00" y1="16.00" x2="66.00" y2="16.00" stroke="black" />
<text x="322.00" y="293.00" text-anchor="middle">100</text>
<text x="57.00" y="21.00" text-anchor="end">100</text>
<line x1="66.00" y1="272.00" x2="322.00" y2="16.00" stroke="black" />
<line x1="117.38" y1="272.00" x2="322.00" y2="67.38" stroke="black" stroke-dasharray="4 4" opacity="0.55" />
<line x1="185.29" y1="272.00" x2="322.00" y2="135.29" stroke="black" stroke-dasharray="4 4" opacity="0.55" />
<line x1="236.67" y1="272.00" x2="322.00" y2="186.67" stroke="black" stroke-dasharray="4 4" opacity="0.55" />
<text x="194.00" y="318.00" text-anchor="middle">OpenMX 4.0.1 (s)</text>
<text x="-144.00" y="16.00" text-anchor="middle" transform="rotate(-90)">Development (s)</text>
<line x1="220.47" y1="128.46" x2="366.00" y2="96.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="220.47" cy="128.46" r="3.5" />
<text x="373.00" y="101.00" text-anchor="start">C, diamond · N=2 · 1 × 4 · 1.159×</text>
<line x1="212.80" y1="142.73" x2="366.00" y2="128.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="212.80" cy="142.73" r="3.5" />
<text x="373.00" y="133.00" text-anchor="start">GaAs, zinc blende, SOC · N=2 · 1 × 4 · 1.267×</text>
<line x1="213.98" y1="146.08" x2="366.00" y2="160.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="213.98" cy="146.08" r="3.5" />
<text x="373.00" y="165.00" text-anchor="start">BCC Fe · N=1 · 1 × 4 · 1.347×</text>
<line x1="94.57" y1="242.43" x2="366.00" y2="192.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="94.57" cy="242.43" r="3.5" />
<text x="373.00" y="197.00" text-anchor="start">CH₄ · N=5 · 1 × 4 · 0.987×</text>
<text x="327.00" y="21.00" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">1×</text>
<text x="327.00" y="72.38" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">2×</text>
<text x="327.00" y="140.29" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">5×</text>
<text x="327.00" y="191.67" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">10×</text>
</svg>
{:/nomarkdown}

</div>

**standard v1** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [c796eca](https://github.com/cohsh/OpenMX-GitHub/commit/c796ecad271244c0241baedb8b61c97c5b9e9819) · 2026-12-28 · [Record](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-28-standard-717a4ba17946.json)

<div tabindex="0" markdown="1">

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Methane | 4.649 | 4.712 | 0.987× | 489.60 | 490.27 | 5 | 8 | 1 | 4 | 1×1×1 | 64×64×64 | 4.6e-11 | 5e-12 | Pass, mixed timing |
| Cdia | 25.415 | 21.931 | 1.159× | 623.95 | 624.18 | 2 | 26 | 1 | 4 | 1×1×2 | 16×16×16 | 0 | 1e-12 | Pass |
| GaAs · SOC | 22.917 | 18.091 | 1.267× | 943.00 | 942.31 | 2 | 26 | 1 | 4 | 3×3×3 | 24×24×24 | 1.7e-11 | 4e-12 | Pass |
| BCC Fe | 23.286 | 17.291 | 1.347× | 894.72 | 894.10 | 1 | 22 | 1 | 4 | 5×5×5 | 27×27×27 | 9.95e-13 | 1e-12 | Pass |

</div>

2 sockets, 64 physical cores, 125.5 GiB · C and Fortran Intel LLVM 2023.1.0 · Intel MPI 2021.9.0 · OpenMP libiomp5 2023.1.0 · ScaLAPACK MKL 2023.1.0 · MKL 2023.1.0 · ELPA 2018.05.001 · [Environment](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/environments/b0293cf2bdee5f70811badda92accba92a4194e7bf39519b216d4d64bbf067da.json)

**Previous revision.** Current sources unmeasured for this study.

<div tabindex="0" markdown="1">

{::nomarkdown}
<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 702 332" role="img" aria-label="Upstream and development wall times in seconds, logarithmic axes">
<line x1="66.00" y1="16.00" x2="66.00" y2="272.00" stroke="black" />
<line x1="66.00" y1="272.00" x2="322.00" y2="272.00" stroke="black" />
<line x1="99.96" y1="272.00" x2="99.96" y2="276.00" stroke="black" />
<line x1="62.00" y1="238.04" x2="66.00" y2="238.04" stroke="black" />
<text x="99.96" y="293.00" text-anchor="middle">5</text>
<text x="57.00" y="243.04" text-anchor="end">5</text>
<line x1="151.33" y1="272.00" x2="151.33" y2="276.00" stroke="black" />
<line x1="62.00" y1="186.67" x2="66.00" y2="186.67" stroke="black" />
<text x="151.33" y="293.00" text-anchor="middle">10</text>
<text x="57.00" y="191.67" text-anchor="end">10</text>
<line x1="202.71" y1="272.00" x2="202.71" y2="276.00" stroke="black" />
<line x1="62.00" y1="135.29" x2="66.00" y2="135.29" stroke="black" />
<text x="202.71" y="293.00" text-anchor="middle">20</text>
<text x="57.00" y="140.29" text-anchor="end">20</text>
<line x1="270.62" y1="272.00" x2="270.62" y2="276.00" stroke="black" />
<line x1="62.00" y1="67.38" x2="66.00" y2="67.38" stroke="black" />
<text x="270.62" y="293.00" text-anchor="middle">50</text>
<text x="57.00" y="72.38" text-anchor="end">50</text>
<line x1="322.00" y1="272.00" x2="322.00" y2="276.00" stroke="black" />
<line x1="62.00" y1="16.00" x2="66.00" y2="16.00" stroke="black" />
<text x="322.00" y="293.00" text-anchor="middle">100</text>
<text x="57.00" y="21.00" text-anchor="end">100</text>
<line x1="66.00" y1="272.00" x2="322.00" y2="16.00" stroke="black" />
<line x1="117.38" y1="272.00" x2="322.00" y2="67.38" stroke="black" stroke-dasharray="4 4" opacity="0.55" />
<line x1="185.29" y1="272.00" x2="322.00" y2="135.29" stroke="black" stroke-dasharray="4 4" opacity="0.55" />
<line x1="236.67" y1="272.00" x2="322.00" y2="186.67" stroke="black" stroke-dasharray="4 4" opacity="0.55" />
<text x="194.00" y="318.00" text-anchor="middle">OpenMX 4.0.1 (s)</text>
<text x="-144.00" y="16.00" text-anchor="middle" transform="rotate(-90)">Development (s)</text>
<line x1="220.64" y1="128.60" x2="366.00" y2="96.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="220.64" cy="128.60" r="3.5" />
<text x="373.00" y="101.00" text-anchor="start">C, diamond · N=2 · 1 × 4 · 1.164×</text>
<line x1="212.03" y1="142.70" x2="366.00" y2="128.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="212.03" cy="142.70" r="3.5" />
<text x="373.00" y="133.00" text-anchor="start">GaAs, zinc blende, SOC · N=2 · 1 × 4 · 1.253×</text>
<line x1="214.08" y1="145.97" x2="366.00" y2="160.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="214.08" cy="145.97" r="3.5" />
<text x="373.00" y="165.00" text-anchor="start">BCC Fe · N=1 · 1 × 4 · 1.346×</text>
<line x1="94.67" y1="243.77" x2="366.00" y2="192.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="94.67" cy="243.77" r="3.5" />
<text x="373.00" y="197.00" text-anchor="start">CH₄ · N=5 · 1 × 4 · 1.006×</text>
<text x="327.00" y="21.00" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">1×</text>
<text x="327.00" y="72.38" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">2×</text>
<text x="327.00" y="140.29" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">5×</text>
<text x="327.00" y="191.67" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">10×</text>
</svg>
{:/nomarkdown}

</div>

**standard v1** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [56864d2](https://github.com/cohsh/OpenMX-GitHub/commit/56864d2f89de85e41fd21ff242bf51f1efda1446) · 2026-12-28 · [Record](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-28-standard-abe0a0b74912.json)

<div tabindex="0" markdown="1">

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Methane | 4.656 | 4.628 | 1.006× | 489.63 | 489.96 | 5 | 8 | 1 | 4 | 1×1×1 | 64×64×64 | 1e-11 | 1e-12 | Pass, mixed timing |
| Cdia | 25.474 | 21.889 | 1.164× | 621.49 | 622.96 | 2 | 26 | 1 | 4 | 1×1×2 | 16×16×16 | 0 | 1e-12 | Pass |
| GaAs · SOC | 22.681 | 18.097 | 1.253× | 943.31 | 949.38 | 2 | 26 | 1 | 4 | 3×3×3 | 24×24×24 | 1.1e-11 | 4e-12 | Pass |
| BCC Fe | 23.315 | 17.316 | 1.346× | 892.09 | 895.09 | 1 | 22 | 1 | 4 | 5×5×5 | 27×27×27 | 3.99e-12 | 1e-12 | Pass |

</div>

2 sockets, 64 physical cores, 125.5 GiB · C and Fortran Intel LLVM 2023.1.0 · Intel MPI 2021.9.0 · OpenMP libiomp5 2023.1.0 · ScaLAPACK MKL 2023.1.0 · MKL 2023.1.0 · ELPA 2018.05.001 · [Environment](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/environments/b0293cf2bdee5f70811badda92accba92a4194e7bf39519b216d4d64bbf067da.json)

**Previous revision.** Current sources unmeasured for this study.

<div tabindex="0" markdown="1">

{::nomarkdown}
<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 702 332" role="img" aria-label="Upstream and development wall times in seconds, logarithmic axes">
<line x1="66.00" y1="16.00" x2="66.00" y2="272.00" stroke="black" />
<line x1="66.00" y1="272.00" x2="322.00" y2="272.00" stroke="black" />
<line x1="99.96" y1="272.00" x2="99.96" y2="276.00" stroke="black" />
<line x1="62.00" y1="238.04" x2="66.00" y2="238.04" stroke="black" />
<text x="99.96" y="293.00" text-anchor="middle">5</text>
<text x="57.00" y="243.04" text-anchor="end">5</text>
<line x1="151.33" y1="272.00" x2="151.33" y2="276.00" stroke="black" />
<line x1="62.00" y1="186.67" x2="66.00" y2="186.67" stroke="black" />
<text x="151.33" y="293.00" text-anchor="middle">10</text>
<text x="57.00" y="191.67" text-anchor="end">10</text>
<line x1="202.71" y1="272.00" x2="202.71" y2="276.00" stroke="black" />
<line x1="62.00" y1="135.29" x2="66.00" y2="135.29" stroke="black" />
<text x="202.71" y="293.00" text-anchor="middle">20</text>
<text x="57.00" y="140.29" text-anchor="end">20</text>
<line x1="270.62" y1="272.00" x2="270.62" y2="276.00" stroke="black" />
<line x1="62.00" y1="67.38" x2="66.00" y2="67.38" stroke="black" />
<text x="270.62" y="293.00" text-anchor="middle">50</text>
<text x="57.00" y="72.38" text-anchor="end">50</text>
<line x1="322.00" y1="272.00" x2="322.00" y2="276.00" stroke="black" />
<line x1="62.00" y1="16.00" x2="66.00" y2="16.00" stroke="black" />
<text x="322.00" y="293.00" text-anchor="middle">100</text>
<text x="57.00" y="21.00" text-anchor="end">100</text>
<line x1="66.00" y1="272.00" x2="322.00" y2="16.00" stroke="black" />
<line x1="117.38" y1="272.00" x2="322.00" y2="67.38" stroke="black" stroke-dasharray="4 4" opacity="0.55" />
<line x1="185.29" y1="272.00" x2="322.00" y2="135.29" stroke="black" stroke-dasharray="4 4" opacity="0.55" />
<line x1="236.67" y1="272.00" x2="322.00" y2="186.67" stroke="black" stroke-dasharray="4 4" opacity="0.55" />
<text x="194.00" y="318.00" text-anchor="middle">OpenMX 4.0.1 (s)</text>
<text x="-144.00" y="16.00" text-anchor="middle" transform="rotate(-90)">Development (s)</text>
<line x1="283.33" y1="73.05" x2="366.00" y2="27.64" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="283.33" cy="73.05" r="3.5" />
<text x="373.00" y="32.64" text-anchor="start">C, diamond, 2×2×2 · N=64 · 1 × 8 · 1.282×</text>
<line x1="220.33" y1="128.89" x2="366.00" y2="50.91" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="220.33" cy="128.89" r="3.5" />
<text x="373.00" y="55.91" text-anchor="start">C, diamond · N=2 · 1 × 4 · 1.163×</text>
<line x1="216.78" y1="129.31" x2="366.00" y2="74.18" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="216.78" cy="129.31" r="3.5" />
<text x="373.00" y="79.18" text-anchor="start">C, diamond, 2×2×2 · N=32 · 1 × 8 · 1.115×</text>
<line x1="211.85" y1="142.84" x2="366.00" y2="97.45" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="211.85" cy="142.84" r="3.5" />
<text x="373.00" y="102.45" text-anchor="start">GaAs, zinc blende, SOC · N=2 · 1 × 4 · 1.253×</text>
<line x1="213.94" y1="146.01" x2="366.00" y2="120.73" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="213.94" cy="146.01" r="3.5" />
<text x="373.00" y="125.73" text-anchor="start">BCC Fe · N=1 · 1 × 4 · 1.345×</text>
<line x1="187.80" y1="152.31" x2="366.00" y2="144.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="187.80" cy="152.31" r="3.5" />
<text x="373.00" y="149.00" text-anchor="start">CH₄, EF · N=5 · 1 × 8 · 1.029×</text>
<line x1="196.62" y1="164.35" x2="366.00" y2="167.27" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="196.62" cy="164.35" r="3.5" />
<text x="373.00" y="172.27" text-anchor="start">C, diamond, 8×8×8 · N=8 · 1 × 8 · 1.363×</text>
<line x1="165.80" y1="177.90" x2="366.00" y2="190.55" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="165.80" cy="177.90" r="3.5" />
<text x="373.00" y="195.55" text-anchor="start">C, diamond, 2×2×2 · N=16 · 1 × 8 · 1.080×</text>
<line x1="137.52" y1="208.83" x2="366.00" y2="213.82" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="137.52" cy="208.83" r="3.5" />
<text x="373.00" y="218.82" text-anchor="start">C, diamond, 4×4×4 · N=8 · 1 × 8 · 1.119×</text>
<line x1="125.63" y1="217.04" x2="366.00" y2="237.09" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="125.63" cy="217.04" r="3.5" />
<text x="373.00" y="242.09" text-anchor="start">C, diamond, 2×2×2 · N=8 · 1 × 8 · 1.065×</text>
<line x1="94.09" y1="243.59" x2="366.00" y2="260.36" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="94.09" cy="243.59" r="3.5" />
<text x="373.00" y="265.36" text-anchor="start">CH₄ · N=5 · 1 × 4 · 0.996×</text>
<text x="327.00" y="21.00" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">1×</text>
<text x="327.00" y="72.38" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">2×</text>
<text x="327.00" y="140.29" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">5×</text>
<text x="327.00" y="191.67" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">10×</text>
</svg>
{:/nomarkdown}

</div>

**standard v1** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [fde0d90](https://github.com/cohsh/OpenMX-GitHub/commit/fde0d90f0f95459c5b2b7c4044380b7f5514dee0) · 2026-12-28 · [Record](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-28-standard-bfdef7199305.json)

<div tabindex="0" markdown="1">

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Methane | 4.620 | 4.639 | 0.996× | 488.04 | 488.35 | 5 | 8 | 1 | 4 | 1×1×1 | 64×64×64 | 4.79e-10 | 5.2e-11 | Pass, mixed timing |
| Cdia | 25.367 | 21.803 | 1.163× | 624.91 | 622.33 | 2 | 26 | 1 | 4 | 1×1×2 | 16×16×16 | 0 | 1e-12 | Pass |
| GaAs · SOC | 22.625 | 18.062 | 1.253× | 944.55 | 945.39 | 2 | 26 | 1 | 4 | 3×3×3 | 24×24×24 | 2.1e-11 | 7e-12 | Pass |
| BCC Fe | 23.272 | 17.308 | 1.345× | 894.73 | 897.47 | 1 | 22 | 1 | 4 | 5×5×5 | 27×27×27 | 3e-12 | 1e-12 | Pass |

</div>

2 sockets, 64 physical cores, 125.5 GiB · C and Fortran Intel LLVM 2023.1.0 · Intel MPI 2021.9.0 · OpenMP libiomp5 2023.1.0 · ScaLAPACK MKL 2023.1.0 · MKL 2023.1.0 · ELPA 2018.05.001 · [Environment](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/environments/b0293cf2bdee5f70811badda92accba92a4194e7bf39519b216d4d64bbf067da.json)

**Previous revision.** Current sources unmeasured for this study.

**large v1 · subset** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [fde0d90](https://github.com/cohsh/OpenMX-GitHub/commit/fde0d90f0f95459c5b2b7c4044380b7f5514dee0) · 2026-12-28 · [Record](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-28-large-260896b27698.json)

<div tabindex="0" markdown="1">

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Methane · EF | 16.356 | 15.897 | 1.029× | 1195.37 | 1217.11 | 5 | 16 | 1 | 8 | 1×1×1 | 70×63×70 | 4.14e-08 | 3.17e-08 | Pass, mixed timing |

</div>

2 sockets, 64 physical cores, 125.5 GiB · C and Fortran Intel LLVM 2023.1.0 · Intel MPI 2021.9.0 · OpenMP libiomp5 2023.1.0 · ScaLAPACK MKL 2023.1.0 · MKL 2023.1.0 · ELPA 2018.05.001 · [Environment](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/environments/b0293cf2bdee5f70811badda92accba92a4194e7bf39519b216d4d64bbf067da.json)

**Previous revision.** Current sources unmeasured for this study.

**kmesh v2 · subset** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [fde0d90](https://github.com/cohsh/OpenMX-GitHub/commit/fde0d90f0f95459c5b2b7c4044380b7f5514dee0) · 2026-12-28 · [d8-k4](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-28-kmesh-f43506aae0d8.json) · [d8-k8](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-28-kmesh-eaf85305e584.json)

<div tabindex="0" markdown="1">

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Diamond · 8 · 4×4×4 | 8.300 | 7.415 | 1.119× | 902.84 | 903.06 | 8 | 32 | 1 | 8 | 4×4×4 | 24×24×24 | 0 | 0 | Pass |
| Diamond · 8 · 8×8×8 | 18.423 | 13.514 | 1.363× | 902.01 | 911.46 | 8 | 32 | 1 | 8 | 8×8×8 | 24×24×24 | 0 | 0 | Pass |

</div>

2 sockets, 64 physical cores, 125.5 GiB · C and Fortran Intel LLVM 2023.1.0 · Intel MPI 2021.9.0 · OpenMP libiomp5 2023.1.0 · ScaLAPACK MKL 2023.1.0 · MKL 2023.1.0 · ELPA 2018.05.001 · [Environment](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/environments/b0293cf2bdee5f70811badda92accba92a4194e7bf39519b216d4d64bbf067da.json)

**Previous revision.** Current sources unmeasured for this study.

**size v2 · subset** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [fde0d90](https://github.com/cohsh/OpenMX-GitHub/commit/fde0d90f0f95459c5b2b7c4044380b7f5514dee0) · 2026-12-28 · [d8-k2](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-28-size-e3cab4a3b98c.json) · [d16-k2](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-28-size-a133e7f8b7a5.json) · [d32-k2](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-28-size-7a79b55f43ef.json) · [d64-k2](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-28-size-74804dcb141a.json)

<div tabindex="0" markdown="1">

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Diamond · 8 · 2×2×2 | 7.069 | 6.638 | 1.065× | 902.88 | 903.44 | 8 | 32 | 1 | 8 | 2×2×2 | 24×24×24 | 0 | 0 | Pass |
| Diamond · 16 · 2×2×2 | 12.155 | 11.256 | 1.080× | 1006.60 | 1005.29 | 16 | 64 | 1 | 8 | 2×2×2 | 48×24×24 | 0 | 1e-12 | Pass |
| Diamond · 32 · 2×2×2 | 24.183 | 21.681 | 1.115× | 1209.18 | 1208.18 | 32 | 128 | 1 | 8 | 2×2×2 | 48×48×24 | 0 | 1e-12 | Pass |
| Diamond · 64 · 2×2×2 | 59.353 | 46.315 | 1.282× | 1612.37 | 1614.15 | 64 | 256 | 1 | 8 | 2×2×2 | 48×48×48 | 1.02e-12 | 1e-12 | Pass |

</div>

2 sockets, 64 physical cores, 125.5 GiB · C and Fortran Intel LLVM 2023.1.0 · Intel MPI 2021.9.0 · OpenMP libiomp5 2023.1.0 · ScaLAPACK MKL 2023.1.0 · MKL 2023.1.0 · ELPA 2018.05.001 · [Environment](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/environments/b0293cf2bdee5f70811badda92accba92a4194e7bf39519b216d4d64bbf067da.json)

**Previous revision.** Current sources unmeasured for this study.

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
<line x1="303.56" y1="35.30" x2="366.00" y2="112.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="303.56" cy="35.30" r="3.5" />
<text x="373.00" y="117.00" text-anchor="start">Si, diamond, LNO · N=8 · 1 × 8 · 1.012×</text>
<line x1="188.41" y1="162.54" x2="366.00" y2="144.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="188.41" cy="162.54" r="3.5" />
<text x="373.00" y="149.00" text-anchor="start">GaAs, zinc blende, SOC · N=2 · 1 × 1 · 1.191×</text>
<line x1="126.90" y1="228.34" x2="366.00" y2="176.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="126.90" cy="228.34" r="3.5" />
<text x="373.00" y="181.00" text-anchor="start">GaAs, zinc blende, SOC · N=2 · 1 × 4 · 1.262×</text>
<text x="327.00" y="21.00" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">1×</text>
<text x="327.00" y="72.38" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">2×</text>
<text x="327.00" y="140.29" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">5×</text>
<text x="327.00" y="191.67" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">10×</text>
</svg>
{:/nomarkdown}

</div>

**large v1 · subset** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [86ac6e2](https://github.com/cohsh/OpenMX-GitHub/commit/86ac6e298c5ca9e35097dfeaf0d5cbf5b7ab33d2) · 2026-12-28 · [Record](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-28-large-1df5e6961eea.json)

<div tabindex="0" markdown="1">

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Si · DC-LNO | 246.568 | 243.742 | 1.012× | 1342.52 | 1341.03 | 8 | 104 | 1 | 8 | 1×1×1 | 56×56×56 | 2.44e-08 | 5.39e-09 | Pass |

</div>

2 sockets, 64 physical cores, 125.5 GiB · C and Fortran Intel LLVM 2023.1.0 · Intel MPI 2021.9.0 · OpenMP libiomp5 2023.1.0 · ScaLAPACK MKL 2023.1.0 · MKL 2023.1.0 · ELPA 2018.05.001 · [Environment](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/environments/b0293cf2bdee5f70811badda92accba92a4194e7bf39519b216d4d64bbf067da.json)

**Previous revision.** Current sources unmeasured for this study.

**scaling v1 · subset** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [86ac6e2](https://github.com/cohsh/OpenMX-GitHub/commit/86ac6e298c5ca9e35097dfeaf0d5cbf5b7ab33d2) · 2026-12-28 · [Record](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-28-scaling-42724252f8ed.json)

<div tabindex="0" markdown="1">

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks | Dev. efficiency |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- | ---: |
| GaAs · SOC | 52.147 | 43.786 | 1.191× | 429.94 | 427.88 | 2 | 26 | 1 | 1 | 3×3×3 | 24×24×24 | 0 | 0 | Pass | — |
| GaAs · SOC | 22.741 | 18.022 | 1.262× | 949.67 | 945.56 | 2 | 26 | 1 | 4 | 3×3×3 | 24×24×24 | 8.98e-12 | 5e-12 | Pass | 60.7% |

</div>

The axes use the same log scale. Points below the diagonal are faster. N counts atoms. Layouts are MPI ranks × threads. Times and peak process RSS are medians. ΔE and ΔF are the largest absolute differences.

Speedup compares builds at the same layout. Development efficiency compares the same build with one worker, divided by the worker count.

[Methods](https://github.com/cohsh/OpenMX-GitHub/blob/develop/docs/benchmarks.md) · [Full results and history](https://github.com/cohsh/OpenMX-GitHub/blob/develop/BENCHMARKS.md)

## Key changes from upstream

- **DC-LNO.** Solve eligible [local eigenproblems](https://github.com/cohsh/OpenMX-GitHub/blob/develop/docs/benchmarks.md#local-dc-lno-solves) directly with LAPACK and retain the spectral method for poorly conditioned overlaps. The [eight-atom silicon test](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-28-large-c53cd0c9779e.json) ran 3.00× faster than OpenMX 4.0.1 on one MPI rank with eight threads, using 18 SCF iterations versus 17 upstream.
- **Band calculations.** Reuse eigenvectors during occupation searches and cache eligible overlap transforms across SCF iterations within a [per-rank memory budget](https://github.com/cohsh/OpenMX-GitHub/blob/develop/openmx4.0/tests/README.md#band-reuse-and-mpi-layout).
- **Forces and stress.** Share projector exchange and parallelize independent orbital columns. The [force measurements](https://github.com/cohsh/OpenMX-GitHub/blob/develop/docs/force-performance.md) document the dependence on the input and parallel layout.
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
