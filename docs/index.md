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
table { border-collapse: collapse; font-variant-numeric: tabular-nums; }
th, td { border: 1px solid #aaa; padding: 0.3em 0.4em; text-align: left; }
td { white-space: nowrap; }
</style></head><body>
{:/nomarkdown}

## Benchmark results

### Intel(R) Xeon(R) Gold 6338 CPU @ 2.00GHz

2 sockets, 64 physical cores, 125.5 GiB · C and Fortran Intel LLVM 2023.1.0 · Intel MPI 2021.9.0 · OpenMP libiomp5 2023.1.0 · ScaLAPACK MKL 2023.1.0 · MKL 2023.1.0 · ELPA 2018.05.001 · [Environment](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/environments/b0293cf2bdee5f70811badda92accba92a4194e7bf39519b216d4d64bbf067da.json)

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

**large v1 · subset** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [fde0d90](https://github.com/cohsh/OpenMX-GitHub/commit/fde0d90f0f95459c5b2b7c4044380b7f5514dee0) · 2026-12-28 · [Record](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-28-large-260896b27698.json)

<div tabindex="0" markdown="1">

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Methane · EF | 16.356 | 15.897 | 1.029× | 1195.37 | 1217.11 | 5 | 16 | 1 | 8 | 1×1×1 | 70×63×70 | 4.14e-08 | 3.17e-08 | Pass, mixed timing |

</div>

2 sockets, 64 physical cores, 125.5 GiB · C and Fortran Intel LLVM 2023.1.0 · Intel MPI 2021.9.0 · OpenMP libiomp5 2023.1.0 · ScaLAPACK MKL 2023.1.0 · MKL 2023.1.0 · ELPA 2018.05.001 · [Environment](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/environments/b0293cf2bdee5f70811badda92accba92a4194e7bf39519b216d4d64bbf067da.json)

**Previous revision.** Current sources unmeasured for this study.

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

2 sockets, 64 physical cores, 125.5 GiB · C and Fortran Intel LLVM 2023.1.0 · Intel MPI 2021.9.0 · OpenMP libiomp5 2023.1.0 · ScaLAPACK MKL 2023.1.0 · MKL 2023.1.0 · ELPA 2018.05.001 · [Environment](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/environments/b0293cf2bdee5f70811badda92accba92a4194e7bf39519b216d4d64bbf067da.json)

**kmesh v2 · subset** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [fde0d90](https://github.com/cohsh/OpenMX-GitHub/commit/fde0d90f0f95459c5b2b7c4044380b7f5514dee0) · 2026-12-28 · [Record](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-28-kmesh-f43506aae0d8.json)

<div tabindex="0" markdown="1">

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Diamond · 8 · 4×4×4 | 8.300 | 7.415 | 1.119× | 902.84 | 903.06 | 8 | 32 | 1 | 8 | 4×4×4 | 24×24×24 | 0 | 0 | Pass |

</div>

2 sockets, 64 physical cores, 125.5 GiB · C and Fortran Intel LLVM 2023.1.0 · Intel MPI 2021.9.0 · OpenMP libiomp5 2023.1.0 · ScaLAPACK MKL 2023.1.0 · MKL 2023.1.0 · ELPA 2018.05.001 · [Environment](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/environments/b0293cf2bdee5f70811badda92accba92a4194e7bf39519b216d4d64bbf067da.json)

**size v2 · subset** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [fde0d90](https://github.com/cohsh/OpenMX-GitHub/commit/fde0d90f0f95459c5b2b7c4044380b7f5514dee0) · 2026-12-28 · [d8-k2](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-28-size-e3cab4a3b98c.json) · [d16-k2](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-28-size-a133e7f8b7a5.json) · [d32-k2](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-28-size-7a79b55f43ef.json)

<div tabindex="0" markdown="1">

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Diamond · 8 · 2×2×2 | 7.069 | 6.638 | 1.065× | 902.88 | 903.44 | 8 | 32 | 1 | 8 | 2×2×2 | 24×24×24 | 0 | 0 | Pass |
| Diamond · 16 · 2×2×2 | 12.155 | 11.256 | 1.080× | 1006.60 | 1005.29 | 16 | 64 | 1 | 8 | 2×2×2 | 48×24×24 | 0 | 1e-12 | Pass |
| Diamond · 32 · 2×2×2 | 24.183 | 21.681 | 1.115× | 1209.18 | 1208.18 | 32 | 128 | 1 | 8 | 2×2×2 | 48×48×24 | 0 | 1e-12 | Pass |

</div>

### AMD EPYC 7763 64-Core Processor

2 sockets, 128 physical cores, 251.2 GiB · C and Fortran Intel LLVM 2022.2.1 · Intel MPI 2021.12 · OpenMP libiomp5 2022.2.1 · ScaLAPACK MKL 2024.1 · MKL 2024.1 · ELPA 2018.05.001 · [Environment](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/environments/8e8d9e7d8e71c37fb2c88aeca379c67d56ab932db362bbd3e3ff0b71b91b5d17.json)

**Previous revision.** Current sources unmeasured for this study.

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

**size v2 · subset** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [56864d2](https://github.com/cohsh/OpenMX-GitHub/commit/56864d2f89de85e41fd21ff242bf51f1efda1446) · 2026-12-28 · [d8-k2](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-28-size-705444875cce.json) · [d16-k2](https://github.com/cohsh/OpenMX-GitHub/blob/develop/benchmarks/history/2026-12-28-size-4c45c517687b.json)

<div tabindex="0" markdown="1">

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Diamond · 8 · 2×2×2 | 6.231 | 6.158 | 1.012× | 913.26 | 913.61 | 8 | 32 | 1 | 8 | 2×2×2 | 24×24×24 | 0 | 1e-12 | Pass |
| Diamond · 16 · 2×2×2 | 9.469 | 9.206 | 1.028× | 1015.14 | 1015.84 | 16 | 64 | 1 | 8 | 2×2×2 | 48×24×24 | 0 | 1e-12 | Pass |

</div>

Medians of wall time and peak process RSS. ΔE and ΔF are the largest absolute differences.

Speedup compares builds at the same layout. Development efficiency compares the same build with one worker, divided by the worker count.

[Methods](https://github.com/cohsh/OpenMX-GitHub/blob/develop/docs/benchmarks.md) · [Full results and history](https://github.com/cohsh/OpenMX-GitHub/blob/develop/BENCHMARKS.md)

## Key changes from upstream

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
