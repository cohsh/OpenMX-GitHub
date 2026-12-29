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

**standard v1** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Fork [c74e398](https://github.com/cohsh/OpenMX-GitHub/commit/c74e398767a9b2c52d72cda3fbf4380ec130bd0d) · 2026-12-29 · [Record](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-standard-da0b2db32f2b.json)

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

<div tabindex="0" markdown="1">

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Methane | 3.234 | 2.332 | 1.387× | 499.59 | 193.02 | 5 | 8 | 1 | 4 | 1×1×1 | 64×64×64 | 1.76e-10 | 2e-11 | Pass |
| Cdia | 11.408 | 4.275 | 2.668× | 625.59 | 233.09 | 2 | 26 | 1 | 4 | 1×1×2 | 16×16×16 | 0 | 1e-12 | Pass |
| GaAs · SOC | 14.792 | 5.911 | 2.502× | 955.54 | 315.43 | 2 | 26 | 1 | 4 | 3×3×3 | 24×24×24 | 7.99e-12 | 8e-12 | Pass |
| BCC Fe | 19.622 | 7.221 | 2.717× | 904.54 | 384.47 | 1 | 22 | 1 | 4 | 5×5×5 | 27×27×27 | 3e-12 | 1e-12 | Pass |

</div>

2 sockets, 128 physical cores, 251.2 GiB · C and Fortran Intel LLVM 2022.2.1 · Intel MPI 2021.12 · OpenMP libiomp5 2022.2.1 · ScaLAPACK MKL 2024.1 · MKL 2024.1 · ELPA 2018.05.001 · Environments [120ecf46](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/environments/120ecf46d5bed565c15dbe25379b62f9e035356137d75e0a8a2f22b0be80f12a.json) · [92b64045](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/environments/92b64045038813dc826250e555800d0ad3ec57131e182a07ec8a161830878f4f.json)

**materials v3 · subset** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Fork [c74e398](https://github.com/cohsh/OpenMX-GitHub/commit/c74e398767a9b2c52d72cda3fbf4380ec130bd0d) · 2026-12-29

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

<div tabindex="0" markdown="1">

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| [Al(111)](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-b6d13a96903c.json) | 57.819 | 28.401 | 2.036× | 1456.30 | 1154.58 | 5 | 70 | 1 | 4 | 1×4×4 | 729×25×25 | 6e-12 | 4e-12 | Pass |
| [Ag(111)](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-8e04e5c20457.json) | 57.554 | 28.092 | 2.049× | 1774.84 | 1281.82 | 5 | 70 | 1 | 4 | 1×4×4 | 735×27×27 | 5.49e-11 | 1.9e-11 | Pass |
| [Au(111)](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-ab7aa6b8cf59.json) | 52.657 | 24.752 | 2.127× | 1842.27 | 1297.02 | 5 | 70 | 1 | 4 | 1×4×4 | 735×27×27 | 3.96e-10 | 2e-12 | Pass |
| [Pd(111)](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-5a0ddd972873.json) | 68.045 | 30.027 | 2.266× | 1525.06 | 1227.75 | 5 | 70 | 1 | 4 | 1×4×4 | 700×25×25 | 3.7e-11 | 2.8e-11 | Pass |

</div>

2 sockets, 128 physical cores, 251.2 GiB · C and Fortran Intel LLVM 2022.2.1 · Intel MPI 2021.12 · OpenMP libiomp5 2022.2.1 · ScaLAPACK MKL 2024.1 · MKL 2024.1 · ELPA 2018.05.001 · Environments [01ccb9d0](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/environments/01ccb9d062687767acecd4cb0e07cdb04c9ca8a041912d417e1b54525c5029fd.json) · [120ecf46](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/environments/120ecf46d5bed565c15dbe25379b62f9e035356137d75e0a8a2f22b0be80f12a.json) · [8e8d9e7d](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/environments/8e8d9e7d8e71c37fb2c88aeca379c67d56ab932db362bbd3e3ff0b71b91b5d17.json) · [92b64045](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/environments/92b64045038813dc826250e555800d0ad3ec57131e182a07ec8a161830878f4f.json) · [de2d4460](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/environments/de2d4460d943ef6774d9cc5f3afe5aec89729e675c4cf658e84a12a45493937e.json)

**materials v3 · subset · Previous build (current version unmeasured)** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Fork [eef9e8d](https://github.com/cohsh/OpenMX-GitHub/commit/eef9e8d72e58f730045ddfaa880f45353d7fc39b) · 2026-12-29

<div tabindex="0" markdown="1">

{::nomarkdown}
<svg xmlns="http://www.w3.org/2000/svg" style="min-width: 971px" viewBox="0 0 971 601" role="img" aria-label="Upstream and development wall times in seconds, logarithmic axes">
<line x1="66.00" y1="16.00" x2="66.00" y2="541.00" stroke="black" />
<line x1="66.00" y1="541.00" x2="591.00" y2="541.00" stroke="black" />
<line x1="66.00" y1="541.00" x2="66.00" y2="545.00" stroke="black" />
<line x1="62.00" y1="541.00" x2="66.00" y2="541.00" stroke="black" />
<text x="66.00" y="562.00" text-anchor="middle">1</text>
<text x="57.00" y="546.00" text-anchor="end">1</text>
<line x1="129.22" y1="541.00" x2="129.22" y2="545.00" stroke="black" />
<line x1="62.00" y1="477.78" x2="66.00" y2="477.78" stroke="black" />
<text x="129.22" y="562.00" text-anchor="middle">2</text>
<text x="57.00" y="482.78" text-anchor="end">2</text>
<line x1="212.78" y1="541.00" x2="212.78" y2="545.00" stroke="black" />
<line x1="62.00" y1="394.22" x2="66.00" y2="394.22" stroke="black" />
<text x="212.78" y="562.00" text-anchor="middle">5</text>
<text x="57.00" y="399.22" text-anchor="end">5</text>
<line x1="276.00" y1="541.00" x2="276.00" y2="545.00" stroke="black" />
<line x1="62.00" y1="331.00" x2="66.00" y2="331.00" stroke="black" />
<text x="276.00" y="562.00" text-anchor="middle">10</text>
<text x="57.00" y="336.00" text-anchor="end">10</text>
<line x1="339.22" y1="541.00" x2="339.22" y2="545.00" stroke="black" />
<line x1="62.00" y1="267.78" x2="66.00" y2="267.78" stroke="black" />
<text x="339.22" y="562.00" text-anchor="middle">20</text>
<text x="57.00" y="272.78" text-anchor="end">20</text>
<line x1="422.78" y1="541.00" x2="422.78" y2="545.00" stroke="black" />
<line x1="62.00" y1="184.22" x2="66.00" y2="184.22" stroke="black" />
<text x="422.78" y="562.00" text-anchor="middle">50</text>
<text x="57.00" y="189.22" text-anchor="end">50</text>
<line x1="486.00" y1="541.00" x2="486.00" y2="545.00" stroke="black" />
<line x1="62.00" y1="121.00" x2="66.00" y2="121.00" stroke="black" />
<text x="486.00" y="562.00" text-anchor="middle">100</text>
<text x="57.00" y="126.00" text-anchor="end">100</text>
<line x1="549.22" y1="541.00" x2="549.22" y2="545.00" stroke="black" />
<line x1="62.00" y1="57.78" x2="66.00" y2="57.78" stroke="black" />
<text x="549.22" y="562.00" text-anchor="middle">200</text>
<text x="57.00" y="62.78" text-anchor="end">200</text>
<line x1="66.00" y1="541.00" x2="591.00" y2="16.00" stroke="black" />
<line x1="129.22" y1="541.00" x2="591.00" y2="79.22" stroke="black" stroke-dasharray="4 4" opacity="0.55" />
<line x1="212.78" y1="541.00" x2="591.00" y2="162.78" stroke="black" stroke-dasharray="4 4" opacity="0.55" />
<line x1="276.00" y1="541.00" x2="591.00" y2="226.00" stroke="black" stroke-dasharray="4 4" opacity="0.55" />
<text x="328.50" y="587.00" text-anchor="middle">OpenMX 4.0.1 (s)</text>
<text x="-278.50" y="16.00" text-anchor="middle" transform="rotate(-90)">Development (s)</text>
<line x1="558.88" y1="137.51" x2="635.00" y2="26.50" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="558.88" cy="137.51" r="3.5" />
<text x="642.00" y="31.50" text-anchor="start">Ni · fcc · N=4 · 1 × 4 · 2.665×</text>
<line x1="541.37" y1="141.13" x2="635.00" y2="47.50" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="541.37" cy="141.13" r="3.5" />
<text x="642.00" y="52.50" text-anchor="start">Bi₂Se₃ · SOC · N=5 · 1 × 4 · 2.288×</text>
<line x1="480.33" y1="207.11" x2="635.00" y2="68.50" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="480.33" cy="207.11" r="3.5" />
<text x="642.00" y="73.50" text-anchor="start">SrVO₃ · N=5 · 1 × 4 · 2.416×</text>
<line x1="483.18" y1="208.52" x2="635.00" y2="89.50" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="483.18" cy="208.52" r="3.5" />
<text x="642.00" y="94.50" text-anchor="start">Co · hcp · N=2 · 1 × 4 · 2.531×</text>
<line x1="443.68" y1="212.26" x2="635.00" y2="110.50" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="443.68" cy="212.26" r="3.5" />
<text x="642.00" y="115.50" text-anchor="start">V(C₆H₆) chain · N=13 · 1 × 4 · 1.710×</text>
<line x1="478.87" y1="236.90" x2="635.00" y2="131.50" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="478.87" cy="236.90" r="3.5" />
<text x="642.00" y="136.50" text-anchor="start">FePt · N=4 · 1 × 4 · 3.296×</text>
<line x1="471.43" y1="238.63" x2="635.00" y2="152.50" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="471.43" cy="238.63" r="3.5" />
<text x="642.00" y="157.50" text-anchor="start">FeO · U · N=4 · 1 × 4 · 3.096×</text>
<line x1="439.20" y1="248.78" x2="635.00" y2="173.50" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="439.20" cy="248.78" r="3.5" />
<text x="642.00" y="178.50" text-anchor="start">V₂O₅ · N=14 · 1 × 4 · 2.430×</text>
<line x1="446.67" y1="253.70" x2="635.00" y2="194.50" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="446.67" cy="253.70" r="3.5" />
<text x="642.00" y="199.50" text-anchor="start">Mn · fcc, spin off · N=1 · 1 × 4 · 2.784×</text>
<line x1="430.27" y1="273.86" x2="635.00" y2="215.50" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="430.27" cy="273.86" r="3.5" />
<text x="642.00" y="220.50" text-anchor="start">VO₂ · rutile · N=6 · 1 × 4 · 2.901×</text>
<line x1="435.36" y1="276.71" x2="635.00" y2="236.50" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="435.36" cy="276.71" r="3.5" />
<text x="642.00" y="241.50" text-anchor="start">CoO · U · N=4 · 1 × 4 · 3.165×</text>
<line x1="428.76" y1="277.41" x2="635.00" y2="257.50" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="428.76" cy="277.41" r="3.5" />
<text x="642.00" y="262.50" text-anchor="start">CaVO₃ · N=5 · 1 × 4 · 2.966×</text>
<line x1="401.61" y1="278.86" x2="635.00" y2="278.50" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="401.61" cy="278.86" r="3.5" />
<text x="642.00" y="283.50" text-anchor="start">Bi(111) · SOC · N=2 · 1 × 4 · 2.238×</text>
<line x1="408.20" y1="296.17" x2="635.00" y2="299.50" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="408.20" cy="296.17" r="3.5" />
<text x="642.00" y="304.50" text-anchor="start">ScN · N=2 · 1 × 4 · 2.909×</text>
<line x1="427.20" y1="301.31" x2="635.00" y2="320.50" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="427.20" cy="301.31" r="3.5" />
<text x="642.00" y="325.50" text-anchor="start">NiO · U · N=4 · 1 × 4 · 3.790×</text>
<line x1="365.86" y1="324.79" x2="635.00" y2="341.50" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="365.86" cy="324.79" r="3.5" />
<text x="642.00" y="346.50" text-anchor="start">Al on Si(111) · N=10 · 1 × 4 · 2.502×</text>
<line x1="377.96" y1="328.96" x2="635.00" y2="362.50" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="377.96" cy="328.96" r="3.5" />
<text x="642.00" y="367.50" text-anchor="start">Si₇C · N=8 · 1 × 4 · 2.991×</text>
<line x1="341.44" y1="339.63" x2="635.00" y2="383.50" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="341.44" cy="339.63" r="3.5" />
<text x="642.00" y="388.50" text-anchor="start">TiO₂ · N=6 · 1 × 4 · 2.253×</text>
<line x1="396.73" y1="349.45" x2="635.00" y2="404.50" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="396.73" cy="349.45" r="3.5" />
<text x="642.00" y="409.50" text-anchor="start">Cu · fcc · N=1 · 1 × 4 · 4.600×</text>
<line x1="352.94" y1="350.88" x2="635.00" y2="425.50" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="352.94" cy="350.88" r="3.5" />
<text x="642.00" y="430.50" text-anchor="start">Ca · fcc · N=1 · 1 × 4 · 2.891×</text>
<line x1="349.70" y1="359.61" x2="635.00" y2="446.50" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="349.70" cy="359.61" r="3.5" />
<text x="642.00" y="451.50" text-anchor="start">TiN · N=2 · 1 × 4 · 3.070×</text>
<line x1="317.09" y1="369.28" x2="635.00" y2="467.50" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="317.09" cy="369.28" r="3.5" />
<text x="642.00" y="472.50" text-anchor="start">MoS₂ · N=3 · 1 × 4 · 2.388×</text>
<line x1="324.65" y1="384.35" x2="635.00" y2="488.50" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="324.65" cy="384.35" r="3.5" />
<text x="642.00" y="493.50" text-anchor="start">VN · N=2 · 1 × 4 · 3.060×</text>
<line x1="281.78" y1="421.16" x2="635.00" y2="509.50" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="281.78" cy="421.16" r="3.5" />
<text x="642.00" y="514.50" text-anchor="start">NaCl · N=2 · 1 × 4 · 2.863×</text>
<line x1="200.68" y1="456.02" x2="635.00" y2="530.50" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="200.68" cy="456.02" r="3.5" />
<text x="642.00" y="535.50" text-anchor="start">Graphene · buckled · N=2 · 1 × 4 · 1.724×</text>
<text x="596.00" y="21.00" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">1×</text>
<text x="596.00" y="84.22" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">2×</text>
<text x="596.00" y="167.78" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">5×</text>
<text x="596.00" y="231.00" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">10×</text>
</svg>
{:/nomarkdown}

</div>

<div tabindex="0" markdown="1">

| System | Upstream (s) | Earlier build (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| [Ca · fcc](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-fa6d9de90c25.json) | 23.247 | 8.042 | 2.891× | 1151.99 | 693.02 | 1 | 23 | 1 | 4 | 6×6×6 | 36×36×36 | 0 | 0 | Pass |
| [Cu · fcc](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-8c196dfe5700.json) | 37.574 | 8.168 | 4.600× | 1016.46 | 382.11 | 1 | 34 | 1 | 4 | 6×6×6 | 20×20×20 | 3.01e-12 | 0 | Pass |
| [Co · hcp](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-34d93a55ad20.json) | 96.959 | 38.304 | 2.531× | 1108.14 | 749.22 | 2 | 36 | 1 | 4 | 5×5×3 | 32×32×60 | 1.09e-10 | 6.9e-11 | Pass |
| [Ni · fcc](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-df9585e26adc.json) | 222.348 | 83.439 | 2.665× | 1596.78 | 1259.91 | 4 | 72 | 1 | 4 | 4×4×4 | 54×54×54 | 1.61e-10 | 4.7e-11 | Pass |
| [Mn · fcc, spin off](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-2aa48f99a895.json) | 64.970 | 23.339 | 2.784× | 1602.64 | 1122.54 | 1 | 34 | 1 | 4 | 6×6×6 | 36×36×36 | 3e-12 | 1e-12 | Pass |
| [FePt](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-72e2f59432c6.json) | 92.478 | 28.059 | 3.296× | 1354.50 | 801.66 | 4 | 64 | 1 | 4 | 4×4×4 | 32×32×32 | 1.27e-10 | 1.5e-11 | Pass |
| [ScN](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-bbae49ac9586.json) | 42.613 | 14.650 | 2.909× | 1079.08 | 704.27 | 2 | 27 | 1 | 4 | 4×4×4 | 28×28×28 | 9.95e-13 | 2e-12 | Pass |
| [TiN](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-271f035454af.json) | 22.437 | 7.307 | 3.070× | 855.06 | 465.84 | 2 | 27 | 1 | 4 | 4×4×4 | 27×27×27 | 3.91e-10 | 3e-12 | Pass |
| [VN](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-2b61ec677498.json) | 17.048 | 5.571 | 3.060× | 715.61 | 360.02 | 2 | 27 | 1 | 4 | 4×4×4 | 25×25×25 | 5.77e-10 | 1e-12 | Pass |
| [NaCl](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-580a6cf631db.json) | 10.654 | 3.721 | 2.863× | 942.71 | 301.72 | 2 | 21 | 1 | 4 | 4×4×4 | 24×24×24 | 0 | 0 | Pass |
| [Bi(111) · SOC](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-bb29fe969a38.json) | 39.639 | 17.714 | 2.238× | 1509.77 | 1009.08 | 2 | 44 | 1 | 4 | 5×5×1 | 40×40×210 | 9.95e-13 | 6e-12 | Pass · [rejected run (mismatch)](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-17ddd094c289.json) |
| [Bi₂Se₃ · SOC](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-b3a26c872d34.json) | 183.511 | 80.193 | 2.288× | 2108.39 | 1478.57 | 5 | 109 | 1 | 4 | 3×3×3 | 48×48×48 | 4e-11 | 5.44e-10 | Pass |
| [CuGaS₂ · SOC](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-3fdc93340a3d.json) | — | — | — | — | — | 8 | 188 | 1 | 4 | 2×2×2 | — | — | — | incomplete |
| [CoO · U](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-943ff1d3a3e4.json) | 57.394 | 18.135 | 3.165× | 1217.77 | 769.55 | 4 | 76 | 1 | 4 | 3×3×3 | 28×28×28 | 5.39e-09 | 3.2e-11 | Pass |
| [FeO · U](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-a316aac71e14.json) | 85.235 | 27.533 | 3.096× | 1423.43 | 765.18 | 4 | 76 | 1 | 4 | 3×3×3 | 28×28×28 | 6.99e-12 | 9e-12 | Pass |
| [MnO](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-9a87c09a09fe.json) | — | — | — | — | — | 4 | 28 | 1 | 4 | 3×3×3 | — | — | — | mismatch |
| [NiO · U](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-6967803ec564.json) | 52.479 | 13.847 | 3.790× | 923.59 | 444.15 | 4 | 76 | 1 | 4 | 3×3×3 | 18×18×18 | 1.02e-12 | 9e-12 | Pass |
| [MoS₂](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-61e3900e9e06.json) | 15.692 | 6.572 | 2.388× | 771.94 | 422.85 | 3 | 31 | 1 | 4 | 5×5×1 | 24×24×840 | 9.95e-13 | 0 | Pass |
| [TiO₂](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-9aaccc557de7.json) | 20.494 | 9.097 | 2.253× | 1034.65 | 649.78 | 6 | 46 | 1 | 4 | 3×3×3 | 50×50×32 | 5.7e-11 | 4.25e-10 | Pass |
| [V₂O₅](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-d11fa84fda37.json) | 59.862 | 24.634 | 2.430× | 1441.40 | 1146.12 | 14 | 182 | 1 | 4 | 2×4×2 | 128×40×50 | 5.64e-10 | 1.91e-10 | Pass |
| [VO₂ · rutile](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-5504b4e2eac0.json) | 54.278 | 18.712 | 2.901× | 1230.34 | 754.95 | 6 | 104 | 1 | 4 | 3×3×3 | 48×48×30 | 9.95e-13 | 0 | Pass |
| [CaVO₃](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-0d9db52d6b59.json) | 53.387 | 17.997 | 2.966× | 1454.90 | 883.77 | 5 | 77 | 1 | 4 | 3×3×3 | 36×36×36 | 1.99e-12 | 1.1e-11 | Pass |
| [SrVO₃](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-73b0faab932c.json) | 93.969 | 38.901 | 2.416× | 1594.66 | 1062.27 | 5 | 70 | 1 | 4 | 3×3×3 | 40×40×40 | 1.48e-10 | 1.5e-11 | Pass · [rejected run (mismatch)](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-77d02242f215.json) |
| [Si₇C](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-9ce70dcef8fe.json) | 30.585 | 10.227 | 2.991× | 937.32 | 583.48 | 8 | 104 | 1 | 4 | 3×3×3 | 42×42×42 | 0 | 2e-12 | Pass |
| [Al on Si(111)](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-acf69c47c807.json) | 26.786 | 10.705 | 2.502× | 859.53 | 615.54 | 10 | 130 | 1 | 4 | 1×3×3 | 256×25×25 | 3.43e-10 | 1.9e-11 | Pass |
| [Graphene · buckled](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-72c6fafe7b1d.json) | 4.378 | 2.539 | 1.724× | 496.00 | 172.94 | 2 | 16 | 1 | 4 | 7×7×1 | 16×16×75 | 9e-11 | 4.45e-10 | Pass · [rejected run (mismatch)](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-3a188bb6338e.json) |
| [V(C₆H₆) chain](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-6c81d917e033.json) | 62.877 | 36.766 | 1.710× | 2794.77 | 2406.11 | 13 | 151 | 1 | 4 | 1×1×7 | 162×162×32 | 9e-12 | 2e-12 | Pass |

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

### GPU · NVIDIA GH200

1 socket, 72 physical cores, 212.9 GiB · Host Neoverse V2, GPU count 1, VRAM 97871 MiB · C GCC 12.4.0 · Fortran GNU Fortran 12.4.0 · Open MPI 4.1.6 · OpenMP libgomp unknown · OpenBLAS 0.3.21 · FFTW unknown · ELPA 2018.05.001 · CUDA 12.6.77 · GPU driver NVIDIA 615.71.09 · cuBLAS 12.6.4 · cuSOLVER 11.7.1 · NVBLAS 12.6.4 · [Environment](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/environments/37d053c0c719fc7ed328769ab49702797cb79859ae486791af9380cfa3807f83.json)

Both builds link NVBLAS. The fork also uses cuSOLVER and CUDA grid kernels. GPU DGEMM calls through NVBLAS were 6714, 6730, 6724 upstream and 0, 0, 0 in the fork. The ratio includes all solver changes. Peak RSS covers host memory only.

**large v1 · subset · Previous build (current version unmeasured)** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Fork [eef9e8d](https://github.com/cohsh/OpenMX-GitHub/commit/eef9e8d72e58f730045ddfaa880f45353d7fc39b) · 2026-12-29 · [Record](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-large-fe78cedaec92.json)

<div tabindex="0" markdown="1">

| System | Upstream + NVBLAS (s) | Earlier build + CUDA (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Si · DC-LNO | 322.165 | 8.925 | 36.099× | 1771.06 | 1816.50 | 8 | 104 | 1 | 8 | 1×1×1 | 56×56×56 | 3.11e-08 | 3.5e-09 | Pass |

</div>

The axes use the same log scale. Points below the diagonal are faster. N counts atoms. Layouts are MPI ranks × threads. Times and peak process RSS are medians. ΔE and ΔF are the largest absolute differences.

[Size, k-point and parallel series](https://github.com/cohsh/OpenMX-GitHub/blob/develop/BENCHMARKS.md#controlled-series)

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
