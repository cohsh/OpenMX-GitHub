# Latest Benchmark Results

CPU measurements for this unofficial fork of [OpenMX](https://www.openmx-square.org/). Tables marked as subsets cover only the cases and layouts shown. Speedup divides the reference median by the candidate median for the same case. Peak RSS is per process, using the largest rank peak for MPI. A positive RSS change means more memory. A dash marks missing or inapplicable data.

## Direct comparisons with upstream 4.0.1

### AMD EPYC 7763 64-Core Processor

2 sockets, 128 physical cores, 251.2 GiB · C and Fortran Intel LLVM 2022.2.1 · Intel MPI 2021.12 · OpenMP libiomp5 2022.2.1 · ScaLAPACK MKL 2024.1 · MKL 2024.1 · ELPA 2018.05.001 · [Environment](benchmarks/environments/8e8d9e7d8e71c37fb2c88aeca379c67d56ab932db362bbd3e3ff0b71b91b5d17.json)

**Previous revision.** Current sources unmeasured for this study.

**standard v1** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [b12529e](https://github.com/cohsh/OpenMX-GitHub/commit/b12529e44b8251cf01d4e17c06a7a52456c40248) · 2026-12-28 · [Record](benchmarks/history/2026-12-28-standard-06bf97dc9b28.json)

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Methane | 3.309 | 3.323 | 0.996× | 499.75 | 499.98 | 5 | 8 | 1 | 4 | 1×1×1 | 64×64×64 | 3.4e-11 | 4e-12 | Pass |
| Cdia | 11.445 | 10.722 | 1.067× | 625.62 | 625.64 | 2 | 26 | 1 | 4 | 1×1×2 | 16×16×16 | 0 | 1e-12 | Pass |
| GaAs · SOC | 14.650 | 12.889 | 1.137× | 955.20 | 955.44 | 2 | 26 | 1 | 4 | 3×3×3 | 24×24×24 | 7.99e-12 | 5e-12 | Pass |
| BCC Fe | 20.063 | 21.290 | 0.942× | 904.68 | 905.23 | 1 | 22 | 1 | 4 | 5×5×5 | 27×27×27 | 6e-12 | 0 | Pass |

1 warm-up and 3 measured pairs.

| System | MPI × OMP | SCF samples per pair | RSS change | Max Δσ (Ha/Bohr³) | Max ΔM (μB) | Max site ΔM (μB) | Timing |
| --- | ---: | --- | ---: | ---: | ---: | ---: | --- |
| Methane | 1 × 4 | 13/14, 13/13, 13/14 | +0.04% | — | 0 | 0 | slower |
| Cdia | 1 × 4 | 11/11, 11/11, 11/11 | +0.00% | 0 | 0 | 0 | faster |
| GaAs · SOC | 1 × 4 | 15/15, 15/15, 15/15 | +0.02% | — | 0 | 0 | faster |
| BCC Fe | 1 × 4 | 19/19, 19/19, 19/19 | +0.06% | — | 0 | 0 | slower |

Median seconds, reference → development. Stage maxima can overlap.

| System | MPI × OMP | DFT / SCF sample | DFT | Diagonalization | Hamiltonian | Density FFT | Poisson | Force | Stress |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Methane | 1 × 4 | 0.076 → 0.073 | 0.984 → 1.018 | 0.018 → 0.020 | 0.290 → 0.304 | 0.000 → 0.000 | 0.205 → 0.215 | 0.016 → 0.015 | — → — |
| Cdia | 1 × 4 | 0.893 → 0.829 | 9.827 → 9.117 | 0.084 → 0.060 | 0.175 → 0.138 | 0.017 → 0.018 | 0.001 → 0.001 | 2.514 → 1.955 | — → 2.003 |
| GaAs · SOC | 1 × 4 | 0.835 → 0.716 | 12.530 → 10.744 | 3.714 → 1.841 | 1.506 → 1.132 | 0.028 → 0.028 | 0.005 → 0.005 | 2.937 → 2.049 | — → — |
| BCC Fe | 1 × 4 | 0.938 → 1.010 | 17.819 → 19.183 | 6.717 → 4.289 | 4.545 → 3.830 | 0.033 → 0.031 | 0.010 → 0.010 | 1.930 → 0.634 | — → — |

2 sockets, 128 physical cores, 251.2 GiB · C and Fortran Intel LLVM 2022.2.1 · Intel MPI 2021.12 · OpenMP libiomp5 2022.2.1 · ScaLAPACK MKL 2024.1 · MKL 2024.1 · ELPA 2018.05.001 · [Environment](benchmarks/environments/8e8d9e7d8e71c37fb2c88aeca379c67d56ab932db362bbd3e3ff0b71b91b5d17.json)

**Previous revision.** Current sources unmeasured for this study.

**standard v1** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [2f22374](https://github.com/cohsh/OpenMX-GitHub/commit/2f22374d1d81a8611abf572032107134e5bd3626) · 2026-12-28 · [Record](benchmarks/history/2026-12-28-standard-7624db2485dc.json)

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Methane | 3.261 | 3.369 | 0.968× | 499.72 | 499.66 | 5 | 8 | 1 | 4 | 1×1×1 | 64×64×64 | 1.6e-11 | 2e-12 | Pass, mixed timing |
| Cdia | 11.464 | 10.765 | 1.065× | 625.64 | 625.46 | 2 | 26 | 1 | 4 | 1×1×2 | 16×16×16 | 1.1e-11 | 9.7e-11 | Pass |
| GaAs · SOC | 14.683 | 12.954 | 1.133× | 955.40 | 955.62 | 2 | 26 | 1 | 4 | 3×3×3 | 24×24×24 | 1.3e-11 | 5e-12 | Pass |
| BCC Fe | 20.056 | 21.358 | 0.939× | 904.70 | 905.34 | 1 | 22 | 1 | 4 | 5×5×5 | 27×27×27 | 2e-12 | 1e-12 | Pass |

1 warm-up and 3 measured pairs.

| System | MPI × OMP | SCF samples per pair | RSS change | Max Δσ (Ha/Bohr³) | Max ΔM (μB) | Max site ΔM (μB) | Timing |
| --- | ---: | --- | ---: | ---: | ---: | ---: | --- |
| Methane | 1 × 4 | 13/14, 13/14, 13/13 | -0.01% | — | 0 | 0 | mixed order |
| Cdia | 1 × 4 | 11/11, 11/14, 11/11 | -0.03% | 0 | 0 | 0 | faster |
| GaAs · SOC | 1 × 4 | 15/15, 15/15, 15/15 | +0.02% | — | 0 | 0 | faster |
| BCC Fe | 1 × 4 | 19/19, 19/19, 19/19 | +0.07% | — | 0 | 0 | slower |

Median seconds, reference → development. Stage maxima can overlap.

| System | MPI × OMP | DFT / SCF sample | DFT | Diagonalization | Hamiltonian | Density FFT | Poisson | Force | Stress |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Methane | 1 × 4 | 0.076 → 0.072 | 0.987 → 1.005 | 0.019 → 0.019 | 0.291 → 0.294 | 0.000 → 0.000 | 0.208 → 0.216 | 0.016 → 0.015 | — → — |
| Cdia | 1 × 4 | 0.895 → 0.828 | 9.843 → 9.121 | 0.086 → 0.063 | 0.173 → 0.138 | 0.018 → 0.017 | 0.001 → 0.001 | 2.513 → 1.956 | — → 2.001 |
| GaAs · SOC | 1 × 4 | 0.835 → 0.716 | 12.527 → 10.743 | 3.707 → 1.843 | 1.513 → 1.134 | 0.028 → 0.028 | 0.005 → 0.005 | 2.933 → 2.050 | — → — |
| BCC Fe | 1 × 4 | 0.937 → 1.009 | 17.800 → 19.178 | 6.688 → 4.260 | 4.551 → 3.852 | 0.032 → 0.032 | 0.010 → 0.010 | 1.934 → 0.636 | — → — |

2 sockets, 128 physical cores, 251.2 GiB · C and Fortran Intel LLVM 2022.2.1 · Intel MPI 2021.12 · OpenMP libiomp5 2022.2.1 · ScaLAPACK MKL 2024.1 · MKL 2024.1 · ELPA 2018.05.001 · [Environment](benchmarks/environments/92b64045038813dc826250e555800d0ad3ec57131e182a07ec8a161830878f4f.json)

**Previous revision.** Current sources unmeasured for this study.

**size v2 · subset** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [56864d2](https://github.com/cohsh/OpenMX-GitHub/commit/56864d2f89de85e41fd21ff242bf51f1efda1446) · 2026-12-28 · [d8-k2](benchmarks/history/2026-12-28-size-705444875cce.json) · [d16-k2](benchmarks/history/2026-12-28-size-4c45c517687b.json)

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Diamond · 8 · 2×2×2 | 6.231 | 6.158 | 1.012× | 913.26 | 913.61 | 8 | 32 | 1 | 8 | 2×2×2 | 24×24×24 | 0 | 1e-12 | Pass |
| Diamond · 16 · 2×2×2 | 9.469 | 9.206 | 1.028× | 1015.14 | 1015.84 | 16 | 64 | 1 | 8 | 2×2×2 | 48×24×24 | 0 | 1e-12 | Pass |

1 warm-up and 3 measured pairs.

| System | MPI × OMP | SCF samples per pair | RSS change | Max Δσ (Ha/Bohr³) | Max ΔM (μB) | Max site ΔM (μB) | Timing |
| --- | ---: | --- | ---: | ---: | ---: | ---: | --- |
| Diamond · 8 · 2×2×2 | 1 × 8 | 20/20, 20/20, 20/20 | +0.04% | — | 0 | 0 | faster |
| Diamond · 16 · 2×2×2 | 1 × 8 | 20/20, 20/20, 20/20 | +0.07% | — | 0 | 0 | faster |

Median seconds, reference → development. Stage maxima can overlap.

| System | MPI × OMP | DFT / SCF sample | DFT | Diagonalization | Hamiltonian | Density FFT | Poisson | Force |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Diamond · 8 · 2×2×2 | 1 × 8 | 0.165 → 0.161 | 3.291 → 3.223 | 0.352 → 0.231 | 0.128 → 0.092 | 0.024 → 0.023 | 0.007 → 0.007 | 0.345 → 0.377 |
| Diamond · 16 · 2×2×2 | 1 × 8 | 0.318 → 0.306 | 6.356 → 6.115 | 1.072 → 0.732 | 0.250 → 0.192 | 0.028 → 0.027 | 0.013 → 0.015 | 0.678 → 0.743 |

### Intel(R) Xeon(R) Gold 6338 CPU @ 2.00GHz

2 sockets, 64 physical cores, 125.5 GiB · C and Fortran Intel LLVM 2023.1.0 · Intel MPI 2021.9.0 · OpenMP libiomp5 2023.1.0 · ScaLAPACK MKL 2023.1.0 · MKL 2023.1.0 · ELPA 2018.05.001 · [Environment](benchmarks/environments/b0293cf2bdee5f70811badda92accba92a4194e7bf39519b216d4d64bbf067da.json)

**Previous revision.** Current sources unmeasured for this study.

**standard v1** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [c869f0f](https://github.com/cohsh/OpenMX-GitHub/commit/c869f0fa05287d07d427de1c86b65f164c390028) · 2026-12-28 · [Record](benchmarks/history/2026-12-28-standard-31b7461cc4cb.json)

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Methane | 4.598 | 4.587 | 1.002× | 489.93 | 490.12 | 5 | 8 | 1 | 4 | 1×1×1 | 64×64×64 | 1.9e-11 | 2e-12 | Pass, mixed timing |
| Cdia | 25.310 | 21.723 | 1.165× | 622.18 | 623.72 | 2 | 26 | 1 | 4 | 1×1×2 | 16×16×16 | 0 | 1e-12 | Pass |
| GaAs · SOC | 22.658 | 18.043 | 1.256× | 944.91 | 945.54 | 2 | 26 | 1 | 4 | 3×3×3 | 24×24×24 | 9.01e-12 | 3e-12 | Pass |
| BCC Fe | 23.288 | 17.254 | 1.350× | 896.27 | 897.67 | 1 | 22 | 1 | 4 | 5×5×5 | 27×27×27 | 5e-12 | 1e-12 | Pass |

1 warm-up and 3 measured pairs.

| System | MPI × OMP | SCF samples per pair | RSS change | Max Δσ (Ha/Bohr³) | Max ΔM (μB) | Max site ΔM (μB) | Timing |
| --- | ---: | --- | ---: | ---: | ---: | ---: | --- |
| Methane | 1 × 4 | 13/14, 13/13, 13/13 | +0.04% | — | 0 | 0 | mixed order |
| Cdia | 1 × 4 | 11/11, 11/11, 11/11 | +0.25% | 0 | 0 | 0 | faster |
| GaAs · SOC | 1 × 4 | 15/15, 15/15, 15/15 | +0.07% | — | 0 | 0 | faster |
| BCC Fe | 1 × 4 | 19/19, 19/19, 19/19 | +0.16% | — | 0 | 0 | faster |

Median seconds, reference → development. Stage maxima can overlap.

| System | MPI × OMP | DFT / SCF sample | DFT | Diagonalization | Hamiltonian | Density FFT | Poisson | Force | Stress |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Methane | 1 × 4 | 0.072 → 0.072 | 0.940 → 0.930 | 0.031 → 0.025 | 0.269 → 0.281 | 0.000 → 0.000 | 0.178 → 0.172 | 0.018 → 0.018 | — → — |
| Cdia | 1 × 4 | 2.103 → 1.776 | 23.130 → 19.539 | 0.108 → 0.065 | 0.210 → 0.163 | 0.016 → 0.016 | 0.001 → 0.001 | 9.282 → 7.001 | — → 4.896 |
| GaAs · SOC | 1 × 4 | 1.283 → 0.974 | 19.247 → 14.608 | 4.039 → 2.171 | 1.965 → 1.306 | 0.025 → 0.024 | 0.005 → 0.005 | 7.118 → 5.184 | — → — |
| BCC Fe | 1 × 4 | 1.084 → 0.766 | 20.601 → 14.545 | 7.349 → 4.880 | 5.559 → 3.887 | 0.033 → 0.031 | 0.011 → 0.011 | 2.096 → 0.672 | — → — |

2 sockets, 64 physical cores, 125.5 GiB · C and Fortran Intel LLVM 2023.1.0 · Intel MPI 2021.9.0 · OpenMP libiomp5 2023.1.0 · ScaLAPACK MKL 2023.1.0 · MKL 2023.1.0 · ELPA 2018.05.001 · [Environment](benchmarks/environments/b0293cf2bdee5f70811badda92accba92a4194e7bf39519b216d4d64bbf067da.json)

**Previous revision.** Current sources unmeasured for this study.

**large v1 · subset** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [c869f0f](https://github.com/cohsh/OpenMX-GitHub/commit/c869f0fa05287d07d427de1c86b65f164c390028) · 2026-12-28 · [Record](benchmarks/history/2026-12-28-large-c53cd0c9779e.json)

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Si · DC-LNO | 246.965 | 82.228 | 3.003× | 1342.62 | 1334.38 | 8 | 104 | 1 | 8 | 1×1×1 | 56×56×56 | 4.62e-08 | 2.66e-09 | Pass |

1 warm-up and 3 measured pairs.

| System | MPI × OMP | SCF samples per pair | RSS change | Max Δσ (Ha/Bohr³) | Max ΔM (μB) | Max site ΔM (μB) | Timing |
| --- | ---: | --- | ---: | ---: | ---: | ---: | --- |
| Si · DC-LNO | 1 × 8 | 17/18, 17/18, 17/18 | -0.61% | — | 0 | 0 | faster |

Median seconds, reference → development. Stage maxima can overlap.

| System | MPI × OMP | DFT / SCF sample | DFT | Diagonalization | Hamiltonian | Density FFT | Poisson | Force |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Si · DC-LNO | 1 × 8 | 14.347 → 4.391 | 243.905 → 79.034 | 229.992 → 67.745 | 4.619 → 4.060 | 0.120 → 0.113 | 0.078 → 0.081 | 2.933 → 0.729 |

2 sockets, 64 physical cores, 125.5 GiB · C and Fortran Intel LLVM 2023.1.0 · Intel MPI 2021.9.0 · OpenMP libiomp5 2023.1.0 · ScaLAPACK MKL 2023.1.0 · MKL 2023.1.0 · ELPA 2018.05.001 · [Environment](benchmarks/environments/b0293cf2bdee5f70811badda92accba92a4194e7bf39519b216d4d64bbf067da.json)

**Previous revision.** Current sources unmeasured for this study.

**standard v1** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [c796eca](https://github.com/cohsh/OpenMX-GitHub/commit/c796ecad271244c0241baedb8b61c97c5b9e9819) · 2026-12-28 · [Record](benchmarks/history/2026-12-28-standard-717a4ba17946.json)

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Methane | 4.649 | 4.712 | 0.987× | 489.60 | 490.27 | 5 | 8 | 1 | 4 | 1×1×1 | 64×64×64 | 4.6e-11 | 5e-12 | Pass, mixed timing |
| Cdia | 25.415 | 21.931 | 1.159× | 623.95 | 624.18 | 2 | 26 | 1 | 4 | 1×1×2 | 16×16×16 | 0 | 1e-12 | Pass |
| GaAs · SOC | 22.917 | 18.091 | 1.267× | 943.00 | 942.31 | 2 | 26 | 1 | 4 | 3×3×3 | 24×24×24 | 1.7e-11 | 4e-12 | Pass |
| BCC Fe | 23.286 | 17.291 | 1.347× | 894.72 | 894.10 | 1 | 22 | 1 | 4 | 5×5×5 | 27×27×27 | 9.95e-13 | 1e-12 | Pass |

1 warm-up and 3 measured pairs.

| System | MPI × OMP | SCF samples per pair | RSS change | Max Δσ (Ha/Bohr³) | Max ΔM (μB) | Max site ΔM (μB) | Timing |
| --- | ---: | --- | ---: | ---: | ---: | ---: | --- |
| Methane | 1 × 4 | 13/14, 14/13, 14/13 | +0.14% | — | 0 | 0 | mixed order |
| Cdia | 1 × 4 | 11/11, 11/11, 11/11 | +0.04% | 0 | 0 | 0 | faster |
| GaAs · SOC | 1 × 4 | 15/15, 15/15, 15/15 | -0.07% | — | 0 | 0 | faster |
| BCC Fe | 1 × 4 | 19/19, 19/19, 19/19 | -0.07% | — | 0 | 0 | faster |

Median seconds, reference → development. Stage maxima can overlap.

| System | MPI × OMP | DFT / SCF sample | DFT | Diagonalization | Hamiltonian | Density FFT | Poisson | Force | Stress |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Methane | 1 × 4 | 0.070 → 0.072 | 0.976 → 1.009 | 0.029 → 0.064 | 0.292 → 0.277 | 0.000 → 0.000 | 0.189 → 0.169 | 0.018 → 0.018 | — → — |
| Cdia | 1 × 4 | 2.108 → 1.792 | 23.184 → 19.713 | 0.129 → 0.067 | 0.209 → 0.157 | 0.016 → 0.016 | 0.001 → 0.001 | 9.287 → 7.000 | — → 4.897 |
| GaAs · SOC | 1 × 4 | 1.278 → 0.976 | 19.166 → 14.640 | 4.065 → 2.196 | 1.972 → 1.306 | 0.025 → 0.024 | 0.005 → 0.005 | 7.003 → 5.172 | — → — |
| BCC Fe | 1 × 4 | 1.084 → 0.768 | 20.594 → 14.593 | 7.318 → 4.837 | 5.571 → 3.901 | 0.032 → 0.030 | 0.011 → 0.011 | 2.100 → 0.666 | — → — |

2 sockets, 64 physical cores, 125.5 GiB · C and Fortran Intel LLVM 2023.1.0 · Intel MPI 2021.9.0 · OpenMP libiomp5 2023.1.0 · ScaLAPACK MKL 2023.1.0 · MKL 2023.1.0 · ELPA 2018.05.001 · [Environment](benchmarks/environments/b0293cf2bdee5f70811badda92accba92a4194e7bf39519b216d4d64bbf067da.json)

**Previous revision.** Current sources unmeasured for this study.

**standard v1** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [56864d2](https://github.com/cohsh/OpenMX-GitHub/commit/56864d2f89de85e41fd21ff242bf51f1efda1446) · 2026-12-28 · [Record](benchmarks/history/2026-12-28-standard-abe0a0b74912.json)

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Methane | 4.656 | 4.628 | 1.006× | 489.63 | 489.96 | 5 | 8 | 1 | 4 | 1×1×1 | 64×64×64 | 1e-11 | 1e-12 | Pass, mixed timing |
| Cdia | 25.474 | 21.889 | 1.164× | 621.49 | 622.96 | 2 | 26 | 1 | 4 | 1×1×2 | 16×16×16 | 0 | 1e-12 | Pass |
| GaAs · SOC | 22.681 | 18.097 | 1.253× | 943.31 | 949.38 | 2 | 26 | 1 | 4 | 3×3×3 | 24×24×24 | 1.1e-11 | 4e-12 | Pass |
| BCC Fe | 23.315 | 17.316 | 1.346× | 892.09 | 895.09 | 1 | 22 | 1 | 4 | 5×5×5 | 27×27×27 | 3.99e-12 | 1e-12 | Pass |

1 warm-up and 3 measured pairs.

| System | MPI × OMP | SCF samples per pair | RSS change | Max Δσ (Ha/Bohr³) | Max ΔM (μB) | Max site ΔM (μB) | Timing |
| --- | ---: | --- | ---: | ---: | ---: | ---: | --- |
| Methane | 1 × 4 | 13/13, 13/13, 15/13 | +0.07% | — | 0 | 0 | mixed order |
| Cdia | 1 × 4 | 11/11, 11/11, 11/11 | +0.24% | 0 | 0 | 0 | faster |
| GaAs · SOC | 1 × 4 | 15/15, 15/15, 15/15 | +0.64% | — | 0 | 0 | faster |
| BCC Fe | 1 × 4 | 19/19, 19/19, 19/19 | +0.34% | — | 0 | 0 | faster |

Median seconds, reference → development. Stage maxima can overlap.

| System | MPI × OMP | DFT / SCF sample | DFT | Diagonalization | Hamiltonian | Density FFT | Poisson | Force | Stress |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Methane | 1 × 4 | 0.072 → 0.073 | 0.959 → 0.953 | 0.016 → 0.042 | 0.275 → 0.279 | 0.000 → 0.000 | 0.188 → 0.172 | 0.018 → 0.018 | — → — |
| Cdia | 1 × 4 | 2.108 → 1.784 | 23.187 → 19.628 | 0.136 → 0.074 | 0.209 → 0.156 | 0.016 → 0.016 | 0.001 → 0.001 | 9.287 → 7.000 | — → 4.925 |
| GaAs · SOC | 1 × 4 | 1.279 → 0.975 | 19.185 → 14.621 | 4.048 → 2.188 | 1.964 → 1.301 | 0.025 → 0.024 | 0.006 → 0.005 | 7.025 → 5.186 | — → — |
| BCC Fe | 1 × 4 | 1.084 → 0.768 | 20.599 → 14.588 | 7.311 → 4.887 | 5.566 → 3.906 | 0.032 → 0.031 | 0.011 → 0.011 | 2.098 → 0.670 | — → — |

2 sockets, 64 physical cores, 125.5 GiB · C and Fortran Intel LLVM 2023.1.0 · Intel MPI 2021.9.0 · OpenMP libiomp5 2023.1.0 · ScaLAPACK MKL 2023.1.0 · MKL 2023.1.0 · ELPA 2018.05.001 · [Environment](benchmarks/environments/b0293cf2bdee5f70811badda92accba92a4194e7bf39519b216d4d64bbf067da.json)

**Previous revision.** Current sources unmeasured for this study.

**standard v1** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [fde0d90](https://github.com/cohsh/OpenMX-GitHub/commit/fde0d90f0f95459c5b2b7c4044380b7f5514dee0) · 2026-12-28 · [Record](benchmarks/history/2026-12-28-standard-bfdef7199305.json)

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Methane | 4.620 | 4.639 | 0.996× | 488.04 | 488.35 | 5 | 8 | 1 | 4 | 1×1×1 | 64×64×64 | 4.79e-10 | 5.2e-11 | Pass, mixed timing |
| Cdia | 25.367 | 21.803 | 1.163× | 624.91 | 622.33 | 2 | 26 | 1 | 4 | 1×1×2 | 16×16×16 | 0 | 1e-12 | Pass |
| GaAs · SOC | 22.625 | 18.062 | 1.253× | 944.55 | 945.39 | 2 | 26 | 1 | 4 | 3×3×3 | 24×24×24 | 2.1e-11 | 7e-12 | Pass |
| BCC Fe | 23.272 | 17.308 | 1.345× | 894.73 | 897.47 | 1 | 22 | 1 | 4 | 5×5×5 | 27×27×27 | 3e-12 | 1e-12 | Pass |

1 warm-up and 3 measured pairs.

| System | MPI × OMP | SCF samples per pair | RSS change | Max Δσ (Ha/Bohr³) | Max ΔM (μB) | Max site ΔM (μB) | Timing |
| --- | ---: | --- | ---: | ---: | ---: | ---: | --- |
| Methane | 1 × 4 | 13/14, 14/13, 13/14 | +0.06% | — | 0 | 0 | mixed order |
| Cdia | 1 × 4 | 11/11, 11/11, 11/11 | -0.41% | 0 | 0 | 0 | faster |
| GaAs · SOC | 1 × 4 | 15/15, 15/15, 15/15 | +0.09% | — | 0 | 0 | faster |
| BCC Fe | 1 × 4 | 19/19, 19/19, 19/19 | +0.31% | — | 0 | 0 | faster |

Median seconds, reference → development. Stage maxima can overlap.

| System | MPI × OMP | DFT / SCF sample | DFT | Diagonalization | Hamiltonian | Density FFT | Poisson | Force | Stress |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Methane | 1 × 4 | 0.071 → 0.070 | 0.943 → 0.971 | 0.026 → 0.030 | 0.276 → 0.302 | 0.000 → 0.000 | 0.179 → 0.184 | 0.018 → 0.018 | — → — |
| Cdia | 1 × 4 | 2.105 → 1.779 | 23.150 → 19.574 | 0.117 → 0.069 | 0.209 → 0.156 | 0.017 → 0.016 | 0.001 → 0.001 | 9.289 → 7.005 | — → 4.911 |
| GaAs · SOC | 1 × 4 | 1.277 → 0.974 | 19.155 → 14.607 | 4.051 → 2.151 | 1.971 → 1.300 | 0.025 → 0.024 | 0.005 → 0.005 | 7.002 → 5.173 | — → — |
| BCC Fe | 1 × 4 | 1.083 → 0.767 | 20.572 → 14.574 | 7.305 → 4.879 | 5.579 → 3.898 | 0.032 → 0.031 | 0.011 → 0.011 | 2.099 → 0.670 | — → — |

2 sockets, 64 physical cores, 125.5 GiB · C and Fortran Intel LLVM 2023.1.0 · Intel MPI 2021.9.0 · OpenMP libiomp5 2023.1.0 · ScaLAPACK MKL 2023.1.0 · MKL 2023.1.0 · ELPA 2018.05.001 · [Environment](benchmarks/environments/b0293cf2bdee5f70811badda92accba92a4194e7bf39519b216d4d64bbf067da.json)

**Previous revision.** Current sources unmeasured for this study.

**large v1 · subset** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [fde0d90](https://github.com/cohsh/OpenMX-GitHub/commit/fde0d90f0f95459c5b2b7c4044380b7f5514dee0) · 2026-12-28 · [Record](benchmarks/history/2026-12-28-large-260896b27698.json)

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Methane · EF | 16.356 | 15.897 | 1.029× | 1195.37 | 1217.11 | 5 | 16 | 1 | 8 | 1×1×1 | 70×63×70 | 4.14e-08 | 3.17e-08 | Pass, mixed timing |

1 warm-up and 3 measured pairs.

| System | MPI × OMP | SCF samples per pair | RSS change | Max Δσ (Ha/Bohr³) | Max ΔM (μB) | Max site ΔM (μB) | Timing |
| --- | ---: | --- | ---: | ---: | ---: | ---: | --- |
| Methane · EF | 1 × 8 | 138/138, 138/138, 138/138 | +1.82% | — | 0 | 0 | mixed order |

Median seconds, reference → development. Stage maxima can overlap.

| System | MPI × OMP | DFT / SCF sample | DFT | Diagonalization | Hamiltonian | Density FFT | Poisson | Force |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Methane · EF | 1 × 8 | 0.095 → 0.092 | 13.123 → 12.711 | 0.469 → 0.198 | 4.801 → 4.786 | 0.000 → 0.000 | 2.144 → 2.092 | 0.427 → 0.305 |

2 sockets, 64 physical cores, 125.5 GiB · C and Fortran Intel LLVM 2023.1.0 · Intel MPI 2021.9.0 · OpenMP libiomp5 2023.1.0 · ScaLAPACK MKL 2023.1.0 · MKL 2023.1.0 · ELPA 2018.05.001 · [Environment](benchmarks/environments/b0293cf2bdee5f70811badda92accba92a4194e7bf39519b216d4d64bbf067da.json)

**Previous revision.** Current sources unmeasured for this study.

**kmesh v2 · subset** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [fde0d90](https://github.com/cohsh/OpenMX-GitHub/commit/fde0d90f0f95459c5b2b7c4044380b7f5514dee0) · 2026-12-28 · [d8-k4](benchmarks/history/2026-12-28-kmesh-f43506aae0d8.json) · [d8-k8](benchmarks/history/2026-12-28-kmesh-eaf85305e584.json)

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Diamond · 8 · 4×4×4 | 8.300 | 7.415 | 1.119× | 902.84 | 903.06 | 8 | 32 | 1 | 8 | 4×4×4 | 24×24×24 | 0 | 0 | Pass |
| Diamond · 8 · 8×8×8 | 18.423 | 13.514 | 1.363× | 902.01 | 911.46 | 8 | 32 | 1 | 8 | 8×8×8 | 24×24×24 | 0 | 0 | Pass |

1 warm-up and 3 measured pairs.

| System | MPI × OMP | SCF samples per pair | RSS change | Max Δσ (Ha/Bohr³) | Max ΔM (μB) | Max site ΔM (μB) | Timing |
| --- | ---: | --- | ---: | ---: | ---: | ---: | --- |
| Diamond · 8 · 4×4×4 | 1 × 8 | 20/20, 20/20, 20/20 | +0.02% | — | 0 | 0 | faster |
| Diamond · 8 · 8×8×8 | 1 × 8 | 20/20, 20/20, 20/20 | +1.05% | — | 0 | 0 | faster |

Median seconds, reference → development. Stage maxima can overlap.

| System | MPI × OMP | DFT / SCF sample | DFT | Diagonalization | Hamiltonian | Density FFT | Poisson | Force |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Diamond · 8 · 4×4×4 | 1 × 8 | 0.317 → 0.273 | 6.339 → 5.451 | 1.662 → 1.030 | 0.114 → 0.106 | 0.020 → 0.020 | 0.007 → 0.007 | 1.246 → 0.939 |
| Diamond · 8 · 8×8×8 | 1 × 8 | 0.822 → 0.575 | 16.437 → 11.504 | 11.714 → 7.081 | 0.118 → 0.107 | 0.020 → 0.020 | 0.007 → 0.008 | 1.247 → 0.941 |

2 sockets, 64 physical cores, 125.5 GiB · C and Fortran Intel LLVM 2023.1.0 · Intel MPI 2021.9.0 · OpenMP libiomp5 2023.1.0 · ScaLAPACK MKL 2023.1.0 · MKL 2023.1.0 · ELPA 2018.05.001 · [Environment](benchmarks/environments/b0293cf2bdee5f70811badda92accba92a4194e7bf39519b216d4d64bbf067da.json)

**Previous revision.** Current sources unmeasured for this study.

**size v2 · subset** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [fde0d90](https://github.com/cohsh/OpenMX-GitHub/commit/fde0d90f0f95459c5b2b7c4044380b7f5514dee0) · 2026-12-28 · [d8-k2](benchmarks/history/2026-12-28-size-e3cab4a3b98c.json) · [d16-k2](benchmarks/history/2026-12-28-size-a133e7f8b7a5.json) · [d32-k2](benchmarks/history/2026-12-28-size-7a79b55f43ef.json) · [d64-k2](benchmarks/history/2026-12-28-size-74804dcb141a.json)

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Diamond · 8 · 2×2×2 | 7.069 | 6.638 | 1.065× | 902.88 | 903.44 | 8 | 32 | 1 | 8 | 2×2×2 | 24×24×24 | 0 | 0 | Pass |
| Diamond · 16 · 2×2×2 | 12.155 | 11.256 | 1.080× | 1006.60 | 1005.29 | 16 | 64 | 1 | 8 | 2×2×2 | 48×24×24 | 0 | 1e-12 | Pass |
| Diamond · 32 · 2×2×2 | 24.183 | 21.681 | 1.115× | 1209.18 | 1208.18 | 32 | 128 | 1 | 8 | 2×2×2 | 48×48×24 | 0 | 1e-12 | Pass |
| Diamond · 64 · 2×2×2 | 59.353 | 46.315 | 1.282× | 1612.37 | 1614.15 | 64 | 256 | 1 | 8 | 2×2×2 | 48×48×48 | 1.02e-12 | 1e-12 | Pass |

1 warm-up and 3 measured pairs.

| System | MPI × OMP | SCF samples per pair | RSS change | Max Δσ (Ha/Bohr³) | Max ΔM (μB) | Max site ΔM (μB) | Timing |
| --- | ---: | --- | ---: | ---: | ---: | ---: | --- |
| Diamond · 8 · 2×2×2 | 1 × 8 | 20/20, 20/20, 20/20 | +0.06% | — | 0 | 0 | faster |
| Diamond · 16 · 2×2×2 | 1 × 8 | 20/20, 20/20, 20/20 | -0.13% | — | 0 | 0 | faster |
| Diamond · 32 · 2×2×2 | 1 × 8 | 20/20, 20/20, 20/20 | -0.08% | — | 0 | 0 | faster |
| Diamond · 64 · 2×2×2 | 1 × 8 | 20/20, 20/20, 20/20 | +0.11% | — | 0 | 0 | faster |

Median seconds, reference → development. Stage maxima can overlap.

| System | MPI × OMP | DFT / SCF sample | DFT | Diagonalization | Hamiltonian | Density FFT | Poisson | Force |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Diamond · 8 · 2×2×2 | 1 × 8 | 0.255 → 0.233 | 5.104 → 4.652 | 0.414 → 0.256 | 0.113 → 0.105 | 0.020 → 0.019 | 0.007 → 0.007 | 1.241 → 0.939 |
| Diamond · 16 · 2×2×2 | 1 × 8 | 0.501 → 0.455 | 10.020 → 9.106 | 1.218 → 0.798 | 0.227 → 0.201 | 0.025 → 0.024 | 0.013 → 0.013 | 2.312 → 1.781 |
| Diamond · 32 · 2×2×2 | 1 × 8 | 1.085 → 0.959 | 21.699 → 19.170 | 4.602 → 3.067 | 0.429 → 0.371 | 0.038 → 0.034 | 0.027 → 0.027 | 4.582 → 3.525 |
| Diamond · 64 · 2×2×2 | 1 × 8 | 2.807 → 2.146 | 56.145 → 42.929 | 22.018 → 10.980 | 0.901 → 0.801 | 0.079 → 0.072 | 0.056 → 0.055 | 9.058 → 7.016 |

2 sockets, 64 physical cores, 125.5 GiB · C and Fortran Intel LLVM 2023.1.0 · Intel MPI 2021.9.0 · OpenMP libiomp5 2023.1.0 · ScaLAPACK MKL 2023.1.0 · MKL 2023.1.0 · ELPA 2018.05.001 · [Environment](benchmarks/environments/b0293cf2bdee5f70811badda92accba92a4194e7bf39519b216d4d64bbf067da.json)

**Previous revision.** Current sources unmeasured for this study.

**large v1 · subset** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [86ac6e2](https://github.com/cohsh/OpenMX-GitHub/commit/86ac6e298c5ca9e35097dfeaf0d5cbf5b7ab33d2) · 2026-12-28 · [Record](benchmarks/history/2026-12-28-large-1df5e6961eea.json)

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Si · DC-LNO | 246.568 | 243.742 | 1.012× | 1342.52 | 1341.03 | 8 | 104 | 1 | 8 | 1×1×1 | 56×56×56 | 2.44e-08 | 5.39e-09 | Pass |

1 warm-up and 3 measured pairs.

| System | MPI × OMP | SCF samples per pair | RSS change | Max Δσ (Ha/Bohr³) | Max ΔM (μB) | Max site ΔM (μB) | Timing |
| --- | ---: | --- | ---: | ---: | ---: | ---: | --- |
| Si · DC-LNO | 1 × 8 | 17/17, 17/17, 17/17 | -0.11% | — | 0 | 0 | faster |

Median seconds, reference → development. Stage maxima can overlap.

| System | MPI × OMP | DFT / SCF sample | DFT | Diagonalization | Hamiltonian | Density FFT | Poisson | Force |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Si · DC-LNO | 1 × 8 | 14.329 → 14.163 | 243.600 → 240.764 | 229.696 → 229.927 | 4.612 → 3.838 | 0.122 → 0.112 | 0.078 → 0.080 | 2.931 → 0.723 |

2 sockets, 64 physical cores, 125.5 GiB · C and Fortran Intel LLVM 2023.1.0 · Intel MPI 2021.9.0 · OpenMP libiomp5 2023.1.0 · ScaLAPACK MKL 2023.1.0 · MKL 2023.1.0 · ELPA 2018.05.001 · [Environment](benchmarks/environments/b0293cf2bdee5f70811badda92accba92a4194e7bf39519b216d4d64bbf067da.json)

**Previous revision.** Current sources unmeasured for this study.

**scaling v1 · subset** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [86ac6e2](https://github.com/cohsh/OpenMX-GitHub/commit/86ac6e298c5ca9e35097dfeaf0d5cbf5b7ab33d2) · 2026-12-28 · [Record](benchmarks/history/2026-12-28-scaling-42724252f8ed.json)

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks | Dev. efficiency |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- | ---: |
| GaAs · SOC | 52.147 | 43.786 | 1.191× | 429.94 | 427.88 | 2 | 26 | 1 | 1 | 3×3×3 | 24×24×24 | 0 | 0 | Pass | — |
| GaAs · SOC | 22.741 | 18.022 | 1.262× | 949.67 | 945.56 | 2 | 26 | 1 | 4 | 3×3×3 | 24×24×24 | 8.98e-12 | 5e-12 | Pass | 60.7% |

1 warm-up and 3 measured pairs.

| System | MPI × OMP | SCF samples per pair | RSS change | Max Δσ (Ha/Bohr³) | Max ΔM (μB) | Max site ΔM (μB) | Timing |
| --- | ---: | --- | ---: | ---: | ---: | ---: | --- |
| GaAs · SOC | 1 × 1 | 15/15, 15/15, 15/15 | -0.48% | — | 0 | 0 | faster |
| GaAs · SOC | 1 × 4 | 15/15, 15/15, 15/15 | -0.43% | — | 0 | 0 | faster |

Median seconds, reference → development. Stage maxima can overlap.

| System | MPI × OMP | DFT / SCF sample | DFT | Diagonalization | Hamiltonian | Density FFT | Poisson | Force |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| GaAs · SOC | 1 × 1 | 2.920 → 2.363 | 43.800 → 35.441 | 4.041 → 2.166 | 6.652 → 4.173 | 0.024 → 0.024 | 0.005 → 0.005 | 15.904 → 12.442 |
| GaAs · SOC | 1 × 4 | 1.286 → 0.972 | 19.297 → 14.585 | 4.065 → 2.166 | 1.977 → 1.299 | 0.025 → 0.024 | 0.005 → 0.005 | 7.117 → 5.172 |

## Supplementary comparisons

### Standard · Previous stable · 86ac6e2

**Intel(R) Xeon(R) Gold 6338 CPU @ 2.00GHz**

2 sockets, 64 physical cores, 125.5 GiB · C and Fortran Intel LLVM 2023.1.0 · Intel MPI 2021.9.0 · OpenMP libiomp5 2023.1.0 · ScaLAPACK MKL 2023.1.0 · MKL 2023.1.0 · ELPA 2018.05.001 · [Environment](benchmarks/environments/b0293cf2bdee5f70811badda92accba92a4194e7bf39519b216d4d64bbf067da.json)

**standard v1** · Previous stable [e2fe630](https://github.com/cohsh/OpenMX-GitHub/commit/e2fe630d391a089c9780bfdce93aac4aa6cb0646) → Development [86ac6e2](https://github.com/cohsh/OpenMX-GitHub/commit/86ac6e298c5ca9e35097dfeaf0d5cbf5b7ab33d2) · 2026-12-28 · [Record](benchmarks/history/2026-12-28-standard-686f70079a4c.json)

| System | Reference (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Methane | 4.620 | 4.614 | 1.001× | 497.41 | 489.94 | 5 | 8 | 1 | 4 | 1×1×1 | 64×64×64 | 0 | 1e-12 | Pass, mixed timing |
| Cdia | 25.381 | 21.741 | 1.167× | 621.95 | 626.00 | 2 | 26 | 1 | 4 | 1×1×2 | 16×16×16 | 0 | 1e-12 | Pass |
| GaAs · SOC | 22.479 | 18.045 | 1.246× | 947.31 | 951.89 | 2 | 26 | 1 | 4 | 3×3×3 | 24×24×24 | 1.2e-11 | 7e-12 | Pass |
| BCC Fe | 22.931 | 17.249 | 1.329× | 896.20 | 895.32 | 1 | 22 | 1 | 4 | 5×5×5 | 27×27×27 | 3e-12 | 0 | Pass |

1 warm-up and 3 measured pairs.

| System | MPI × OMP | SCF samples per pair | RSS change | Max Δσ (Ha/Bohr³) | Max ΔM (μB) | Max site ΔM (μB) | Timing |
| --- | ---: | --- | ---: | ---: | ---: | ---: | --- |
| Methane | 1 × 4 | 14/13, 14/13, 13/13 | -1.50% | — | 0 | 0 | mixed order |
| Cdia | 1 × 4 | 11/11, 11/11, 11/11 | +0.65% | 0 | 0 | 0 | faster |
| GaAs · SOC | 1 × 4 | 15/15, 15/15, 15/15 | +0.48% | — | 0 | 0 | faster |
| BCC Fe | 1 × 4 | 19/19, 19/19, 19/19 | -0.10% | — | 0 | 0 | faster |

Median seconds, reference → development. Stage maxima can overlap.

| System | MPI × OMP | DFT / SCF sample | DFT | Diagonalization | Hamiltonian | Density FFT | Poisson | Force | Stress |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Methane | 1 × 4 | 0.070 → 0.073 | 0.958 → 0.952 | 0.034 → 0.036 | 0.295 → 0.278 | 0.000 → 0.000 | 0.182 → 0.171 | 0.018 → 0.018 | — → — |
| Cdia | 1 × 4 | 2.106 → 1.776 | 23.168 → 19.533 | 0.106 → 0.077 | 0.283 → 0.156 | 0.016 → 0.015 | 0.001 → 0.001 | 9.288 → 7.003 | — → 4.892 |
| GaAs · SOC | 1 × 4 | 1.269 → 0.972 | 19.040 → 14.576 | 4.043 → 2.175 | 2.062 → 1.300 | 0.024 → 0.024 | 0.005 → 0.005 | 6.978 → 5.173 | — → — |
| BCC Fe | 1 × 4 | 1.064 → 0.766 | 20.214 → 14.555 | 7.376 → 4.815 | 5.607 → 3.905 | 0.031 → 0.031 | 0.011 → 0.011 | 2.101 → 0.668 | — → — |

### Standard · Previous stable · fde0d90

**Intel(R) Xeon(R) Gold 6338 CPU @ 2.00GHz**

2 sockets, 64 physical cores, 125.5 GiB · C and Fortran Intel LLVM 2023.1.0 · Intel MPI 2021.9.0 · OpenMP libiomp5 2023.1.0 · ScaLAPACK MKL 2023.1.0 · MKL 2023.1.0 · ELPA 2018.05.001 · [Environment](benchmarks/environments/b0293cf2bdee5f70811badda92accba92a4194e7bf39519b216d4d64bbf067da.json)

**standard v1** · Previous stable [e2fe630](https://github.com/cohsh/OpenMX-GitHub/commit/e2fe630d391a089c9780bfdce93aac4aa6cb0646) → Development [fde0d90](https://github.com/cohsh/OpenMX-GitHub/commit/fde0d90f0f95459c5b2b7c4044380b7f5514dee0) · 2026-12-28 · [Record](benchmarks/history/2026-12-28-standard-8fa03390abee.json)

| System | Reference (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Methane | 4.727 | 4.647 | 1.017× | 488.20 | 488.43 | 5 | 8 | 1 | 4 | 1×1×1 | 64×64×64 | 0 | 0 | Pass |
| Cdia | 25.372 | 21.745 | 1.167× | 623.93 | 623.70 | 2 | 26 | 1 | 4 | 1×1×2 | 16×16×16 | 0 | 1e-12 | Pass |
| GaAs · SOC | 22.458 | 18.037 | 1.245× | 947.11 | 947.36 | 2 | 26 | 1 | 4 | 3×3×3 | 24×24×24 | 3.01e-12 | 4e-12 | Pass |
| BCC Fe | 23.091 | 17.386 | 1.328× | 896.70 | 895.62 | 1 | 22 | 1 | 4 | 5×5×5 | 27×27×27 | 2e-12 | 0 | Pass |

1 warm-up and 3 measured pairs.

| System | MPI × OMP | SCF samples per pair | RSS change | Max Δσ (Ha/Bohr³) | Max ΔM (μB) | Max site ΔM (μB) | Timing |
| --- | ---: | --- | ---: | ---: | ---: | ---: | --- |
| Methane | 1 × 4 | 13/14, 13/14, 14/13 | +0.05% | — | 0 | 0 | faster |
| Cdia | 1 × 4 | 11/11, 11/11, 11/11 | -0.04% | 0 | 0 | 0 | faster |
| GaAs · SOC | 1 × 4 | 15/15, 15/15, 15/15 | +0.03% | — | 0 | 0 | faster |
| BCC Fe | 1 × 4 | 19/19, 19/19, 19/19 | -0.12% | — | 0 | 0 | faster |

Median seconds, reference → development. Stage maxima can overlap.

| System | MPI × OMP | DFT / SCF sample | DFT | Diagonalization | Hamiltonian | Density FFT | Poisson | Force | Stress |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Methane | 1 × 4 | 0.078 → 0.072 | 1.008 → 0.978 | 0.095 → 0.023 | 0.275 → 0.298 | 0.000 → 0.000 | 0.171 → 0.184 | 0.018 → 0.018 | — → — |
| Cdia | 1 × 4 | 2.106 → 1.776 | 23.165 → 19.531 | 0.095 → 0.076 | 0.294 → 0.156 | 0.016 → 0.016 | 0.001 → 0.001 | 9.290 → 7.003 | — → 4.894 |
| GaAs · SOC | 1 × 4 | 1.268 → 0.972 | 19.016 → 14.581 | 4.031 → 2.137 | 2.063 → 1.301 | 0.024 → 0.024 | 0.005 → 0.005 | 6.977 → 5.184 | — → — |
| BCC Fe | 1 × 4 | 1.068 → 0.770 | 20.290 → 14.636 | 7.373 → 4.908 | 5.611 → 3.898 | 0.031 → 0.031 | 0.011 → 0.011 | 2.097 → 0.668 | — → — |

### Standard · Before change · b12529e

**AMD EPYC 7763 64-Core Processor**

2 sockets, 128 physical cores, 251.2 GiB · C and Fortran Intel LLVM 2022.2.1 · Intel MPI 2021.12 · OpenMP libiomp5 2022.2.1 · ScaLAPACK MKL 2024.1 · MKL 2024.1 · ELPA 2018.05.001 · [Environment](benchmarks/environments/120ecf46d5bed565c15dbe25379b62f9e035356137d75e0a8a2f22b0be80f12a.json)

**standard v1** · Before change [f9e1aff](https://github.com/cohsh/OpenMX-GitHub/commit/f9e1aff96b162e930a0ddf3b2d6866a927ee0835) → Development [b12529e](https://github.com/cohsh/OpenMX-GitHub/commit/b12529e44b8251cf01d4e17c06a7a52456c40248) · 2026-12-28 · [Record](benchmarks/history/2026-12-28-standard-9bf183cda847.json)

| System | Reference (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Methane | 4.520 | 4.540 | 0.996× | 499.56 | 499.61 | 5 | 8 | 1 | 4 | 1×1×1 | 64×64×64 | 0 | 1e-12 | Pass |
| Cdia | 11.980 | 12.015 | 0.997× | 625.90 | 625.64 | 2 | 26 | 1 | 4 | 1×1×2 | 16×16×16 | 0 | 1e-12 | Pass |
| GaAs · SOC | 14.717 | 14.211 | 1.036× | 955.63 | 955.57 | 2 | 26 | 1 | 4 | 3×3×3 | 24×24×24 | 8.98e-12 | 4e-12 | Pass |
| BCC Fe | 22.763 | 22.698 | 1.003× | 905.23 | 905.11 | 1 | 22 | 1 | 4 | 5×5×5 | 27×27×27 | 3e-12 | 0 | Pass, mixed timing |

1 warm-up and 3 measured pairs.

| System | MPI × OMP | SCF samples per pair | RSS change | Max Δσ (Ha/Bohr³) | Max ΔM (μB) | Max site ΔM (μB) | Timing |
| --- | ---: | --- | ---: | ---: | ---: | ---: | --- |
| Methane | 1 × 4 | 14/14, 13/14, 14/13 | +0.01% | — | 0 | 0 | slower |
| Cdia | 1 × 4 | 11/11, 11/11, 11/11 | -0.04% | 0 | 0 | 0 | slower |
| GaAs · SOC | 1 × 4 | 15/15, 15/15, 15/15 | -0.01% | — | 0 | 0 | faster |
| BCC Fe | 1 × 4 | 19/19, 19/19, 19/19 | -0.01% | — | 0 | 0 | mixed order |

Median seconds, reference → development. Stage maxima can overlap.

| System | MPI × OMP | DFT / SCF sample | DFT | Diagonalization | Hamiltonian | Density FFT | Poisson | Force | Stress |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Methane | 1 × 4 | 0.074 → 0.073 | 1.028 → 1.025 | 0.018 → 0.018 | 0.314 → 0.307 | 0.000 → 0.000 | 0.215 → 0.215 | 0.015 → 0.015 | — → — |
| Cdia | 1 × 4 | 0.824 → 0.830 | 9.065 → 9.131 | 0.060 → 0.060 | 0.140 → 0.138 | 0.017 → 0.017 | 0.001 → 0.001 | 1.929 → 1.955 | 1.967 → 2.002 |
| GaAs · SOC | 1 × 4 | 0.742 → 0.717 | 11.123 → 10.761 | 1.849 → 1.845 | 1.182 → 1.149 | 0.028 → 0.027 | 0.005 → 0.005 | 2.350 → 2.048 | — → — |
| BCC Fe | 1 × 4 | 1.018 → 1.009 | 19.337 → 19.175 | 4.432 → 4.262 | 3.881 → 3.865 | 0.031 → 0.031 | 0.010 → 0.010 | 0.619 → 0.635 | — → — |

### Projectors · Before change · b12529e

**AMD EPYC 7702**

2 sockets, 128 physical cores, memory unknown · C and Fortran Intel LLVM unknown · Intel MPI unknown · OpenMP libiomp5 unknown · ScaLAPACK MKL unknown · MKL unknown · ELPA 2018.05.001 · [Environment](benchmarks/environments/0cea82a01369a07dd686dc8a1aa30093fd3b5385fbce229dbc69506369941c92.json)

**Pre-suite study** · Before change [f7f259b](https://github.com/cohsh/OpenMX-GitHub/commit/f7f259bf074c698583fe8c181007013fdcc5bd6f) → Development [b12529e](https://github.com/cohsh/OpenMX-GitHub/commit/b12529e44b8251cf01d4e17c06a7a52456c40248) · 2026-12-27 · [Record](benchmarks/history/2026-12-27-projectors-f40d517e61f5.json)

| System | Reference (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Methane | 4.096 | 4.088 | 1.002× | 514.09 | 514.12 | 5 | 8 | 1 | 4 | 1×1×1 | 64×64×64 | 0 | 0 | Pass, mixed timing |
| Cdia | 12.760 | 11.499 | 1.110× | 637.27 | 637.22 | 2 | 26 | 1 | 4 | 1×1×2 | 15×15×15 | 0 | 1e-12 | Pass |
| GaAs · SOC | 15.126 | 14.173 | 1.067× | 969.73 | 971.72 | 2 | 26 | 1 | 4 | 3×3×3 | 24×24×24 | 9.01e-12 | 7e-12 | Pass |

0 warm-up and 3 measured pairs.

| System | MPI × OMP | SCF samples per pair | RSS change | Max Δσ (Ha/Bohr³) | Max ΔM (μB) | Max site ΔM (μB) | Timing |
| --- | ---: | --- | ---: | ---: | ---: | ---: | --- |
| Methane | 1 × 4 | 13/14, 13/14, 13/13 | +0.01% | — | 0 | 0 | mixed order |
| Cdia | 1 × 4 | 11/11, 11/11, 11/11 | -0.01% | 0 | 0 | 0 | faster |
| GaAs · SOC | 1 × 4 | 15/15, 15/15, 15/15 | +0.21% | — | 0 | 0 | faster |

This study used a 15³ diamond grid and no discarded warm-up. See [force measurements](docs/force-performance.md) for the oneAPI 2025.2 build, slower kernels, eight-rank replay, finite differences and an out-of-tolerance GaAs run. The fixed standard suite uses a different diamond grid.

## Parallel performance

Strong scaling requires the same executable, workload and hardware. Efficiency divides the development version's wall-time speedup by the increase in MPI ranks times OpenMP threads. Separate the [eight-rank force checks](docs/force-performance.md#eight-rank-force-replay) from whole-run scaling.

**Intel(R) Xeon(R) Gold 6338 CPU @ 2.00GHz** · v1 · Candidate [86ac6e2](https://github.com/cohsh/OpenMX-GitHub/commit/86ac6e298c5ca9e35097dfeaf0d5cbf5b7ab33d2) · 2026-12-28 · [Record](benchmarks/history/2026-12-28-scaling-42724252f8ed.json)

| Case | MPI × threads | Wall (s) | Speedup | Efficiency |
| --- | --- | ---: | ---: | ---: |
| GaAs · SOC | 1 × 1 → 1 × 4 | 43.786 → 18.022 | 2.430× | 60.7% |

## Reproduction and scope

Use the [fixed suite protocol](docs/benchmarks.md), the [v1](benchmarks/v1.json) and [v2](benchmarks/v2.json) catalogs and the [numerical checks](openmx4.0/tests/README.md). SCF convergence, parameter convergence and physical accuracy are distinct. Agreement of two builds alone cannot establish the latter two.

## Measurement history

The [earlier comparison with unmodified 4.0.1](docs/cpu-comparison.md) and [band measurements](docs/band-performance.md) predate the fixed suites.

- [2026-12-28 · standard · v1 · diagnostic counters · f9e1aff → b12529e](benchmarks/history/2026-12-28-standard-f86404051be2.json)
- [2026-12-28 · standard · v1 · ordinary timing · a4a8d49 → fde0d90](benchmarks/history/2026-12-28-standard-bfdef7199305.json)
- [2026-12-28 · standard · v1 · ordinary timing · a4a8d49 → 56864d2](benchmarks/history/2026-12-28-standard-abe0a0b74912.json)
- [2026-12-28 · standard · v1 · ordinary timing · f9e1aff → b12529e](benchmarks/history/2026-12-28-standard-9bf183cda847.json)
- [2026-12-28 · standard · v1 · ordinary timing · e2fe630 → fde0d90](benchmarks/history/2026-12-28-standard-8fa03390abee.json)
- [2026-12-28 · standard · v1 · ordinary timing · a4a8d49 → 2f22374](benchmarks/history/2026-12-28-standard-7624db2485dc.json)
- [2026-12-28 · standard · v1 · ordinary timing · a4a8d49 → c796eca](benchmarks/history/2026-12-28-standard-717a4ba17946.json)
- [2026-12-28 · standard · v1 · ordinary timing · e2fe630 → 86ac6e2](benchmarks/history/2026-12-28-standard-686f70079a4c.json)
- [2026-12-28 · standard · v1 · ordinary timing · a4a8d49 → c869f0f](benchmarks/history/2026-12-28-standard-31b7461cc4cb.json)
- [2026-12-28 · standard · v1 · ordinary timing · a4a8d49 → b12529e](benchmarks/history/2026-12-28-standard-06bf97dc9b28.json)
- [2026-12-28 · size · v2 · ordinary timing · subset · a4a8d49 → fde0d90](benchmarks/history/2026-12-28-size-e3cab4a3b98c.json)
- [2026-12-28 · size · v2 · ordinary timing · subset · a4a8d49 → fde0d90](benchmarks/history/2026-12-28-size-a133e7f8b7a5.json)
- [2026-12-28 · size · v2 · ordinary timing · subset · a4a8d49 → fde0d90](benchmarks/history/2026-12-28-size-7a79b55f43ef.json)
- [2026-12-28 · size · v2 · ordinary timing · subset · a4a8d49 → fde0d90](benchmarks/history/2026-12-28-size-74804dcb141a.json)
- [2026-12-28 · size · v2 · ordinary timing · subset · a4a8d49 → 56864d2](benchmarks/history/2026-12-28-size-705444875cce.json)
- [2026-12-28 · size · v2 · ordinary timing · subset · a4a8d49 → 56864d2](benchmarks/history/2026-12-28-size-4c45c517687b.json)
- [2026-12-28 · scaling · v1 · ordinary timing · subset · a4a8d49 → 86ac6e2](benchmarks/history/2026-12-28-scaling-42724252f8ed.json)
- [2026-12-28 · large · v1 · ordinary timing · subset · a4a8d49 → c869f0f](benchmarks/history/2026-12-28-large-c53cd0c9779e.json)
- [2026-12-28 · large · v1 · ordinary timing · subset · a4a8d49 → fde0d90](benchmarks/history/2026-12-28-large-260896b27698.json)
- [2026-12-28 · large · v1 · ordinary timing · subset · a4a8d49 → 86ac6e2](benchmarks/history/2026-12-28-large-1df5e6961eea.json)
- [2026-12-28 · kmesh · v2 · ordinary timing · subset · a4a8d49 → fde0d90](benchmarks/history/2026-12-28-kmesh-f43506aae0d8.json)
- [2026-12-28 · kmesh · v2 · ordinary timing · subset · a4a8d49 → fde0d90](benchmarks/history/2026-12-28-kmesh-eaf85305e584.json)
- [2026-12-27 · projectors · pilot · ordinary timing · f7f259b → b12529e](benchmarks/history/2026-12-27-projectors-f40d517e61f5.json)
- [2026-12-27 · projectors · pilot · diagnostic counters · f7f259b → b12529e](benchmarks/history/2026-12-27-projectors-c544f9aa0f7c.json)

Regenerate these tables with `python3 tools/openmx_report.py`.
