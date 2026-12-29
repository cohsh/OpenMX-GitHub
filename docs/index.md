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

**standard v1** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [eef9e8d](https://github.com/cohsh/OpenMX-GitHub/commit/eef9e8d72e58f730045ddfaa880f45353d7fc39b) · 2026-12-29 · [Record](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-standard-c490b1432158.json)

<div tabindex="0" markdown="1">

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Methane | 4.734 | 3.283 | 1.442× | 489.81 | 201.37 | 5 | 8 | 1 | 4 | 1×1×1 | 64×64×64 | 1.7e-11 | 2e-12 | Pass |
| Cdia | 25.492 | 6.376 | 3.998× | 622.82 | 229.70 | 2 | 26 | 1 | 4 | 1×1×2 | 16×16×16 | 0 | 1e-12 | Pass |
| GaAs · SOC | 22.936 | 6.964 | 3.294× | 942.61 | 314.74 | 2 | 26 | 1 | 4 | 3×3×3 | 24×24×24 | 8.98e-12 | 4e-12 | Pass |
| BCC Fe | 23.785 | 7.905 | 3.009× | 894.59 | 389.98 | 1 | 22 | 1 | 4 | 5×5×5 | 27×27×27 | 3.99e-12 | 1e-12 | Pass |

</div>

2 sockets, 64 physical cores, 125.5 GiB · C and Fortran Intel LLVM 2023.1.0 · Intel MPI 2021.9.0 · OpenMP libiomp5 2023.1.0 · ScaLAPACK MKL 2023.1.0 · MKL 2023.1.0 · ELPA 2018.05.001 · [Environment](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/environments/b0293cf2bdee5f70811badda92accba92a4194e7bf39519b216d4d64bbf067da.json)

**large v1 · subset** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [eef9e8d](https://github.com/cohsh/OpenMX-GitHub/commit/eef9e8d72e58f730045ddfaa880f45353d7fc39b) · 2026-12-29 · [Record](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-large-154e0d445d31.json)

<div tabindex="0" markdown="1">

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Si · DC-LNO | 248.109 | 73.887 | 3.358× | 1321.42 | 1303.28 | 8 | 104 | 1 | 8 | 1×1×1 | 56×56×56 | 4.07e-08 | 2.74e-09 | Pass |

</div>

### Neoverse V2

1 socket, 72 physical cores, 212.9 GiB · C GCC 12.4.0 · Fortran GNU Fortran 12.4.0 · Open MPI 4.1.6 · OpenMP libgomp unknown · OpenBLAS 0.3.21 · FFTW unknown · ELPA 2018.05.001 · [Environment](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/environments/9d297d4cc727aa88da806e2ac574df2510e396721a428613801c0aea9f439f3b.json)

<div tabindex="0" markdown="1">

{::nomarkdown}
<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 702 332" role="img" aria-label="Upstream and development wall times in seconds, logarithmic axes">
<line x1="66.00" y1="16.00" x2="66.00" y2="272.00" stroke="black" />
<line x1="66.00" y1="272.00" x2="322.00" y2="272.00" stroke="black" />
<line x1="99.96" y1="272.00" x2="99.96" y2="276.00" stroke="black" />
<line x1="62.00" y1="238.04" x2="66.00" y2="238.04" stroke="black" />
<text x="99.96" y="293.00" text-anchor="middle">50</text>
<text x="57.00" y="243.04" text-anchor="end">50</text>
<line x1="151.33" y1="272.00" x2="151.33" y2="276.00" stroke="black" />
<line x1="62.00" y1="186.67" x2="66.00" y2="186.67" stroke="black" />
<text x="151.33" y="293.00" text-anchor="middle">100</text>
<text x="57.00" y="191.67" text-anchor="end">100</text>
<line x1="202.71" y1="272.00" x2="202.71" y2="276.00" stroke="black" />
<line x1="62.00" y1="135.29" x2="66.00" y2="135.29" stroke="black" />
<text x="202.71" y="293.00" text-anchor="middle">200</text>
<text x="57.00" y="140.29" text-anchor="end">200</text>
<line x1="270.62" y1="272.00" x2="270.62" y2="276.00" stroke="black" />
<line x1="62.00" y1="67.38" x2="66.00" y2="67.38" stroke="black" />
<text x="270.62" y="293.00" text-anchor="middle">500</text>
<text x="57.00" y="72.38" text-anchor="end">500</text>
<line x1="322.00" y1="272.00" x2="322.00" y2="276.00" stroke="black" />
<line x1="62.00" y1="16.00" x2="66.00" y2="16.00" stroke="black" />
<text x="322.00" y="293.00" text-anchor="middle">1000</text>
<text x="57.00" y="21.00" text-anchor="end">1000</text>
<line x1="66.00" y1="272.00" x2="322.00" y2="16.00" stroke="black" />
<line x1="117.38" y1="272.00" x2="322.00" y2="67.38" stroke="black" stroke-dasharray="4 4" opacity="0.55" />
<line x1="185.29" y1="272.00" x2="322.00" y2="135.29" stroke="black" stroke-dasharray="4 4" opacity="0.55" />
<line x1="236.67" y1="272.00" x2="322.00" y2="186.67" stroke="black" stroke-dasharray="4 4" opacity="0.55" />
<text x="194.00" y="318.00" text-anchor="middle">OpenMX 4.0.1 (s)</text>
<text x="-144.00" y="16.00" text-anchor="middle" transform="rotate(-90)">Development (s)</text>
<line x1="247.04" y1="188.41" x2="366.00" y2="144.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="247.04" cy="188.41" r="3.5" />
<text x="373.00" y="149.00" text-anchor="start">Si, diamond, LNO · N=8 · 1 × 8 · 3.724×</text>
<text x="327.00" y="21.00" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">1×</text>
<text x="327.00" y="72.38" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">2×</text>
<text x="327.00" y="140.29" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">5×</text>
<text x="327.00" y="191.67" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">10×</text>
</svg>
{:/nomarkdown}

</div>

**large v1 · subset** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [eef9e8d](https://github.com/cohsh/OpenMX-GitHub/commit/eef9e8d72e58f730045ddfaa880f45353d7fc39b) · 2026-12-29 · [Record](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-large-27f42f2dac3c.json)

<div tabindex="0" markdown="1">

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Si · DC-LNO | 363.719 | 97.675 | 3.724× | 1374.38 | 1331.38 | 8 | 104 | 1 | 8 | 1×1×1 | 56×56×56 | 4.09e-08 | 3.06e-09 | Pass |

</div>

### GPU · NVIDIA GH200

1 socket, 72 physical cores, 212.9 GiB · Host Neoverse V2, GPU count 1, VRAM 97871 MiB · C GCC 12.4.0 · Fortran GNU Fortran 12.4.0 · Open MPI 4.1.6 · OpenMP libgomp unknown · OpenBLAS 0.3.21 · FFTW unknown · ELPA 2018.05.001 · CUDA 12.6.77 · GPU driver NVIDIA 615.71.09 · cuBLAS 12.6.4 · cuSOLVER 11.7.1 · NVBLAS 12.6.4 · [Environment](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/environments/37d053c0c719fc7ed328769ab49702797cb79859ae486791af9380cfa3807f83.json)

Both builds link NVBLAS. The fork also uses cuSOLVER and CUDA grid kernels. GPU DGEMM calls through NVBLAS were 6714, 6730, 6724 upstream and 0, 0, 0 in the fork. The ratio includes all solver changes. Peak RSS covers host memory only.

<div tabindex="0" markdown="1">

{::nomarkdown}
<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 702 332" role="img" aria-label="Upstream and development wall times in seconds, logarithmic axes">
<line x1="66.00" y1="16.00" x2="66.00" y2="272.00" stroke="black" />
<line x1="66.00" y1="272.00" x2="322.00" y2="272.00" stroke="black" />
<line x1="86.37" y1="272.00" x2="86.37" y2="276.00" stroke="black" />
<line x1="62.00" y1="251.63" x2="66.00" y2="251.63" stroke="black" />
<text x="86.37" y="293.00" text-anchor="middle">5</text>
<text x="57.00" y="256.63" text-anchor="end">5</text>
<line x1="117.20" y1="272.00" x2="117.20" y2="276.00" stroke="black" />
<line x1="62.00" y1="220.80" x2="66.00" y2="220.80" stroke="black" />
<text x="117.20" y="293.00" text-anchor="middle">10</text>
<text x="57.00" y="225.80" text-anchor="end">10</text>
<line x1="148.03" y1="272.00" x2="148.03" y2="276.00" stroke="black" />
<line x1="62.00" y1="189.97" x2="66.00" y2="189.97" stroke="black" />
<text x="148.03" y="293.00" text-anchor="middle">20</text>
<text x="57.00" y="194.97" text-anchor="end">20</text>
<line x1="188.77" y1="272.00" x2="188.77" y2="276.00" stroke="black" />
<line x1="62.00" y1="149.23" x2="66.00" y2="149.23" stroke="black" />
<text x="188.77" y="293.00" text-anchor="middle">50</text>
<text x="57.00" y="154.23" text-anchor="end">50</text>
<line x1="219.60" y1="272.00" x2="219.60" y2="276.00" stroke="black" />
<line x1="62.00" y1="118.40" x2="66.00" y2="118.40" stroke="black" />
<text x="219.60" y="293.00" text-anchor="middle">100</text>
<text x="57.00" y="123.40" text-anchor="end">100</text>
<line x1="250.43" y1="272.00" x2="250.43" y2="276.00" stroke="black" />
<line x1="62.00" y1="87.57" x2="66.00" y2="87.57" stroke="black" />
<text x="250.43" y="293.00" text-anchor="middle">200</text>
<text x="57.00" y="92.57" text-anchor="end">200</text>
<line x1="291.17" y1="272.00" x2="291.17" y2="276.00" stroke="black" />
<line x1="62.00" y1="46.83" x2="66.00" y2="46.83" stroke="black" />
<text x="291.17" y="293.00" text-anchor="middle">500</text>
<text x="57.00" y="51.83" text-anchor="end">500</text>
<line x1="322.00" y1="272.00" x2="322.00" y2="276.00" stroke="black" />
<line x1="62.00" y1="16.00" x2="66.00" y2="16.00" stroke="black" />
<text x="322.00" y="293.00" text-anchor="middle">1000</text>
<text x="57.00" y="21.00" text-anchor="end">1000</text>
<line x1="66.00" y1="272.00" x2="322.00" y2="16.00" stroke="black" />
<line x1="96.83" y1="272.00" x2="322.00" y2="46.83" stroke="black" stroke-dasharray="4 4" opacity="0.55" />
<line x1="137.57" y1="272.00" x2="322.00" y2="87.57" stroke="black" stroke-dasharray="4 4" opacity="0.55" />
<line x1="168.40" y1="272.00" x2="322.00" y2="118.40" stroke="black" stroke-dasharray="4 4" opacity="0.55" />
<text x="194.00" y="318.00" text-anchor="middle">OpenMX 4.0.1 (s)</text>
<text x="-144.00" y="16.00" text-anchor="middle" transform="rotate(-90)">Development (s)</text>
<line x1="271.63" y1="225.86" x2="366.00" y2="144.00" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="271.63" cy="225.86" r="3.5" />
<text x="373.00" y="149.00" text-anchor="start">Si, diamond, LNO · N=8 · 1 × 8 · 36.099×</text>
<text x="327.00" y="21.00" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">1×</text>
<text x="327.00" y="51.83" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">2×</text>
<text x="327.00" y="92.57" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">5×</text>
<text x="327.00" y="123.40" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">10×</text>
</svg>
{:/nomarkdown}

</div>

**large v1 · subset** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [eef9e8d](https://github.com/cohsh/OpenMX-GitHub/commit/eef9e8d72e58f730045ddfaa880f45353d7fc39b) · 2026-12-29 · [Record](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-large-fe78cedaec92.json)

<div tabindex="0" markdown="1">

| System | Upstream + NVBLAS (s) | Dev. + CUDA (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Si · DC-LNO | 322.165 | 8.925 | 36.099× | 1771.06 | 1816.50 | 8 | 104 | 1 | 8 | 1×1×1 | 56×56×56 | 3.11e-08 | 3.5e-09 | Pass |

</div>

### AMD EPYC 7763 64-Core Processor

2 sockets, 128 physical cores, 251.2 GiB · C and Fortran Intel LLVM 2022.2.1 · Intel MPI 2021.12 · OpenMP libiomp5 2022.2.1 · ScaLAPACK MKL 2024.1 · MKL 2024.1 · ELPA 2018.05.001 · Environments [01ccb9d0](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/environments/01ccb9d062687767acecd4cb0e07cdb04c9ca8a041912d417e1b54525c5029fd.json) · [120ecf46](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/environments/120ecf46d5bed565c15dbe25379b62f9e035356137d75e0a8a2f22b0be80f12a.json) · [8e8d9e7d](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/environments/8e8d9e7d8e71c37fb2c88aeca379c67d56ab932db362bbd3e3ff0b71b91b5d17.json) · [92b64045](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/environments/92b64045038813dc826250e555800d0ad3ec57131e182a07ec8a161830878f4f.json) · [de2d4460](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/environments/de2d4460d943ef6774d9cc5f3afe5aec89729e675c4cf658e84a12a45493937e.json)

<div tabindex="0" markdown="1">

{::nomarkdown}
<svg xmlns="http://www.w3.org/2000/svg" style="min-width: 1013px" viewBox="0 0 1013 643" role="img" aria-label="Upstream and development wall times in seconds, logarithmic axes">
<line x1="66.00" y1="16.00" x2="66.00" y2="583.00" stroke="black" />
<line x1="66.00" y1="583.00" x2="633.00" y2="583.00" stroke="black" />
<line x1="66.00" y1="583.00" x2="66.00" y2="587.00" stroke="black" />
<line x1="62.00" y1="583.00" x2="66.00" y2="583.00" stroke="black" />
<text x="66.00" y="604.00" text-anchor="middle">1</text>
<text x="57.00" y="588.00" text-anchor="end">1</text>
<line x1="134.27" y1="583.00" x2="134.27" y2="587.00" stroke="black" />
<line x1="62.00" y1="514.73" x2="66.00" y2="514.73" stroke="black" />
<text x="134.27" y="604.00" text-anchor="middle">2</text>
<text x="57.00" y="519.73" text-anchor="end">2</text>
<line x1="224.53" y1="583.00" x2="224.53" y2="587.00" stroke="black" />
<line x1="62.00" y1="424.47" x2="66.00" y2="424.47" stroke="black" />
<text x="224.53" y="604.00" text-anchor="middle">5</text>
<text x="57.00" y="429.47" text-anchor="end">5</text>
<line x1="292.80" y1="583.00" x2="292.80" y2="587.00" stroke="black" />
<line x1="62.00" y1="356.20" x2="66.00" y2="356.20" stroke="black" />
<text x="292.80" y="604.00" text-anchor="middle">10</text>
<text x="57.00" y="361.20" text-anchor="end">10</text>
<line x1="361.07" y1="583.00" x2="361.07" y2="587.00" stroke="black" />
<line x1="62.00" y1="287.93" x2="66.00" y2="287.93" stroke="black" />
<text x="361.07" y="604.00" text-anchor="middle">20</text>
<text x="57.00" y="292.93" text-anchor="end">20</text>
<line x1="451.33" y1="583.00" x2="451.33" y2="587.00" stroke="black" />
<line x1="62.00" y1="197.67" x2="66.00" y2="197.67" stroke="black" />
<text x="451.33" y="604.00" text-anchor="middle">50</text>
<text x="57.00" y="202.67" text-anchor="end">50</text>
<line x1="519.60" y1="583.00" x2="519.60" y2="587.00" stroke="black" />
<line x1="62.00" y1="129.40" x2="66.00" y2="129.40" stroke="black" />
<text x="519.60" y="604.00" text-anchor="middle">100</text>
<text x="57.00" y="134.40" text-anchor="end">100</text>
<line x1="587.87" y1="583.00" x2="587.87" y2="587.00" stroke="black" />
<line x1="62.00" y1="61.13" x2="66.00" y2="61.13" stroke="black" />
<text x="587.87" y="604.00" text-anchor="middle">200</text>
<text x="57.00" y="66.13" text-anchor="end">200</text>
<line x1="66.00" y1="583.00" x2="633.00" y2="16.00" stroke="black" />
<line x1="134.27" y1="583.00" x2="633.00" y2="84.27" stroke="black" stroke-dasharray="4 4" opacity="0.55" />
<line x1="224.53" y1="583.00" x2="633.00" y2="174.53" stroke="black" stroke-dasharray="4 4" opacity="0.55" />
<line x1="292.80" y1="583.00" x2="633.00" y2="242.80" stroke="black" stroke-dasharray="4 4" opacity="0.55" />
<text x="349.50" y="629.00" text-anchor="middle">OpenMX 4.0.1 (s)</text>
<text x="-299.50" y="16.00" text-anchor="middle" transform="rotate(-90)">Development (s)</text>
<line x1="598.31" y1="147.23" x2="677.00" y2="26.50" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="598.31" cy="147.23" r="3.5" />
<text x="684.00" y="31.50" text-anchor="start">Ni · fcc · N=4 · 1 × 4 · 2.665×</text>
<line x1="579.40" y1="151.14" x2="677.00" y2="47.50" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="579.40" cy="151.14" r="3.5" />
<text x="684.00" y="52.50" text-anchor="start">Bi₂Se₃ · SOC · N=5 · 1 × 4 · 2.288×</text>
<line x1="513.47" y1="222.40" x2="677.00" y2="68.50" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="513.47" cy="222.40" r="3.5" />
<text x="684.00" y="73.50" text-anchor="start">SrVO₃ · N=5 · 1 × 4 · 2.416×</text>
<line x1="516.56" y1="223.92" x2="677.00" y2="89.50" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="516.56" cy="223.92" r="3.5" />
<text x="684.00" y="94.50" text-anchor="start">Co · hcp · N=2 · 1 × 4 · 2.531×</text>
<line x1="484.75" y1="229.67" x2="677.00" y2="110.50" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="484.75" cy="229.67" r="3.5" />
<text x="684.00" y="115.50" text-anchor="start">Pd(111) · N=5 · 1 × 4 · 1.943×</text>
<line x1="468.18" y1="236.80" x2="677.00" y2="131.50" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="468.18" cy="236.80" r="3.5" />
<text x="684.00" y="136.50" text-anchor="start">Ag(111) · N=5 · 1 × 4 · 1.765×</text>
<line x1="465.85" y1="244.05" x2="677.00" y2="152.50" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="465.85" cy="244.05" r="3.5" />
<text x="684.00" y="157.50" text-anchor="start">Al(111) · N=5 · 1 × 4 · 1.856×</text>
<line x1="461.79" y1="246.70" x2="677.00" y2="173.50" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="461.79" cy="246.70" r="3.5" />
<text x="684.00" y="178.50" text-anchor="start">Au(111) · N=5 · 1 × 4 · 1.829×</text>
<line x1="511.90" y1="254.58" x2="677.00" y2="194.50" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="511.90" cy="254.58" r="3.5" />
<text x="684.00" y="199.50" text-anchor="start">FePt · N=4 · 1 × 4 · 3.296×</text>
<line x1="503.86" y1="256.44" x2="677.00" y2="215.50" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="503.86" cy="256.44" r="3.5" />
<text x="684.00" y="220.50" text-anchor="start">FeO · U · N=4 · 1 × 4 · 3.096×</text>
<line x1="469.06" y1="267.40" x2="677.00" y2="236.50" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="469.06" cy="267.40" r="3.5" />
<text x="684.00" y="241.50" text-anchor="start">V₂O₅ · N=14 · 1 × 4 · 2.430×</text>
<line x1="477.12" y1="272.72" x2="677.00" y2="257.50" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="477.12" cy="272.72" r="3.5" />
<text x="684.00" y="262.50" text-anchor="start">Mn · fcc, spin off · N=1 · 1 × 4 · 2.784×</text>
<line x1="459.41" y1="294.48" x2="677.00" y2="278.50" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="459.41" cy="294.48" r="3.5" />
<text x="684.00" y="283.50" text-anchor="start">VO₂ · rutile · N=6 · 1 × 4 · 2.901×</text>
<line x1="464.91" y1="297.57" x2="677.00" y2="299.50" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="464.91" cy="297.57" r="3.5" />
<text x="684.00" y="304.50" text-anchor="start">CoO · U · N=4 · 1 × 4 · 3.165×</text>
<line x1="457.78" y1="298.32" x2="677.00" y2="320.50" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="457.78" cy="298.32" r="3.5" />
<text x="684.00" y="325.50" text-anchor="start">CaVO₃ · N=5 · 1 × 4 · 2.966×</text>
<line x1="428.45" y1="299.88" x2="677.00" y2="341.50" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="428.45" cy="299.88" r="3.5" />
<text x="684.00" y="346.50" text-anchor="start">Bi(111) · SOC · N=2 · 1 × 4 · 2.238×</text>
<line x1="435.58" y1="318.59" x2="677.00" y2="362.50" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="435.58" cy="318.59" r="3.5" />
<text x="684.00" y="367.50" text-anchor="start">ScN · N=2 · 1 × 4 · 2.909×</text>
<line x1="456.09" y1="324.14" x2="677.00" y2="383.50" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="456.09" cy="324.14" r="3.5" />
<text x="684.00" y="388.50" text-anchor="start">NiO · U · N=4 · 1 × 4 · 3.790×</text>
<line x1="402.91" y1="353.99" x2="677.00" y2="404.50" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="402.91" cy="353.99" r="3.5" />
<text x="684.00" y="409.50" text-anchor="start">Si₇C · N=8 · 1 × 4 · 2.991×</text>
<line x1="363.48" y1="365.52" x2="677.00" y2="425.50" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="363.48" cy="365.52" r="3.5" />
<text x="684.00" y="430.50" text-anchor="start">TiO₂ · N=6 · 1 × 4 · 2.253×</text>
<line x1="423.18" y1="376.13" x2="677.00" y2="446.50" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="423.18" cy="376.13" r="3.5" />
<text x="684.00" y="451.50" text-anchor="start">Cu · fcc · N=1 · 1 × 4 · 4.600×</text>
<line x1="375.89" y1="377.67" x2="677.00" y2="467.50" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="375.89" cy="377.67" r="3.5" />
<text x="684.00" y="472.50" text-anchor="start">Ca · fcc · N=1 · 1 × 4 · 2.891×</text>
<line x1="372.40" y1="387.10" x2="677.00" y2="488.50" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="372.40" cy="387.10" r="3.5" />
<text x="684.00" y="493.50" text-anchor="start">TiN · N=2 · 1 × 4 · 3.070×</text>
<line x1="337.18" y1="397.55" x2="677.00" y2="509.50" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="337.18" cy="397.55" r="3.5" />
<text x="684.00" y="514.50" text-anchor="start">MoS₂ · N=3 · 1 × 4 · 2.388×</text>
<line x1="345.34" y1="413.82" x2="677.00" y2="530.50" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="345.34" cy="413.82" r="3.5" />
<text x="684.00" y="535.50" text-anchor="start">VN · N=2 · 1 × 4 · 3.060×</text>
<line x1="299.04" y1="453.57" x2="677.00" y2="551.50" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="299.04" cy="453.57" r="3.5" />
<text x="684.00" y="556.50" text-anchor="start">NaCl · N=2 · 1 × 4 · 2.863×</text>
<line x1="211.45" y1="491.22" x2="677.00" y2="572.50" stroke="black" stroke-width="0.7" opacity="0.5" />
<circle cx="211.45" cy="491.22" r="3.5" />
<text x="684.00" y="577.50" text-anchor="start">Graphene · buckled · N=2 · 1 × 4 · 1.724×</text>
<text x="638.00" y="21.00" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">1×</text>
<text x="638.00" y="89.27" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">2×</text>
<text x="638.00" y="179.53" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">5×</text>
<text x="638.00" y="247.80" text-anchor="start" paint-order="stroke" stroke="white" stroke-width="3">10×</text>
</svg>
{:/nomarkdown}

</div>

**materials v3 · subset** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [eef9e8d](https://github.com/cohsh/OpenMX-GitHub/commit/eef9e8d72e58f730045ddfaa880f45353d7fc39b) · 2026-12-29

<div tabindex="0" markdown="1">

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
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
| [Al(111)](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-d713a99b2094.json) | 57.943 | 31.225 | 1.856× | 1456.33 | 1140.66 | 5 | 70 | 1 | 4 | 1×4×4 | 729×25×25 | 8e-12 | 5e-12 | Pass |
| [Ag(111)](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-2e0e8b1b1f76.json) | 59.330 | 33.610 | 1.765× | 1774.72 | 1281.81 | 5 | 70 | 1 | 4 | 1×4×4 | 735×27×27 | 9.21e-11 | 1.9e-11 | Pass |
| [Au(111)](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-54ee6522073a.json) | 55.603 | 30.396 | 1.829× | 1842.18 | 1297.07 | 5 | 70 | 1 | 4 | 1×4×4 | 735×27×27 | 3.96e-10 | 2e-12 | Pass |
| [Pd(111)](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-9bb37cbd5930.json) | 70.200 | 36.131 | 1.943× | 1525.03 | 1214.01 | 5 | 70 | 1 | 4 | 1×4×4 | 700×25×25 | 8.01e-12 | 1.3e-11 | Pass |
| [Si₇C](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-9ce70dcef8fe.json) | 30.585 | 10.227 | 2.991× | 937.32 | 583.48 | 8 | 104 | 1 | 4 | 3×3×3 | 42×42×42 | 0 | 2e-12 | Pass |
| [Graphene · buckled](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-72c6fafe7b1d.json) | 4.378 | 2.539 | 1.724× | 496.00 | 172.94 | 2 | 16 | 1 | 4 | 7×7×1 | 16×16×75 | 9e-11 | 4.45e-10 | Pass · [rejected run (mismatch)](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-29-materials-3a188bb6338e.json) |

</div>

The axes use the same log scale. Points below the diagonal are faster. N counts atoms. Layouts are MPI ranks × threads. Times and peak process RSS are medians. ΔE and ΔF are the largest absolute differences.

[Methods](https://github.com/cohsh/OpenMX-GitHub/blob/develop/docs/benchmarks.md) · [Details](https://github.com/cohsh/OpenMX-GitHub/blob/develop/BENCHMARKS.md) · [Measurement history](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/README.md)

## Key changes from upstream

- **Radial integrals.** Evaluate [spherical Bessel functions](https://github.com/cohsh/OpenMX-GitHub/blob/develop/openmx4.0/tests/README.md#numerical-checks) without per-point allocation. Reuse tabulated orbitals and nonlocal projectors across neighbor pairs, keeping spin-orbit channels distinct.
- **Atomic Hartree energy.** Integrate each distinct distance once per rank for a given ordered species pair and on-site flag. Reuse the result for energy, forces and stress while preserving [periodic image directions](https://github.com/cohsh/OpenMX-GitHub/blob/develop/openmx4.0/tests/README.md#atomic-hartree-checks).
- **DC-LNO.** Project Hamiltonian and overlap blocks in parallel by column. Solve eligible [local eigenproblems](https://github.com/cohsh/OpenMX-GitHub/blob/develop/docs/benchmarks.md#local-dc-lno-solves) with LAPACK or cuSOLVER. Both paths check overlap conditioning before accepting the eigenvectors.
- **Band calculations.** Distribute density matrix projections over central atoms and reuse the state sum for all periodic images of an ordered pair. Cache eligible overlap transforms across SCF iterations within a [per-rank memory budget](https://github.com/cohsh/OpenMX-GitHub/blob/develop/openmx4.0/tests/README.md#band-reuse-and-mpi-layout).
- **Real-space grids.** Build atom grids once per geometry and match periodic images in sorted order. Reuse local fields on one MPI rank and share vectorized orbital contractions across density, force and stress calculations. See [grid timings](https://github.com/cohsh/OpenMX-GitHub/blob/develop/docs/profiling.md#attribute-a-change).
- **Optional CUDA grids.** Reuse orbitals and overlap lists across SCF iterations for Hamiltonian integration and density contraction. The [device path](https://github.com/cohsh/OpenMX-GitHub/blob/develop/docs/benchmarks.md#optional-cuda-check) supports selected unpolarized calculations on one MPI rank.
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
