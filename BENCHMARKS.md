# Latest Benchmark Results

Measurements for this unofficial fork of [OpenMX](https://www.openmx-square.org/). Tables marked as subsets cover only the cases and layouts shown. Speedup divides the reference median by the candidate median for the same case. Peak RSS is per process, using the largest rank peak for MPI. A positive RSS change means more memory. A dash marks missing or inapplicable data.

## Direct comparisons with upstream 4.0.1

### Intel(R) Xeon(R) Gold 6338 CPU @ 2.00GHz

2 sockets, 64 physical cores, 125.5 GiB · C and Fortran Intel LLVM 2023.1.0 · Intel MPI 2021.9.0 · OpenMP libiomp5 2023.1.0 · ScaLAPACK MKL 2023.1.0 · MKL 2023.1.0 · ELPA 2018.05.001 · [Environment](benchmarks/environments/b0293cf2bdee5f70811badda92accba92a4194e7bf39519b216d4d64bbf067da.json)

**standard v1** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [eef9e8d](https://github.com/cohsh/OpenMX-GitHub/commit/eef9e8d72e58f730045ddfaa880f45353d7fc39b) · 2026-12-29 · [Record](benchmarks/history/2026-12-29-standard-c490b1432158.json)

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Methane | 4.734 | 3.283 | 1.442× | 489.81 | 201.37 | 5 | 8 | 1 | 4 | 1×1×1 | 64×64×64 | 1.7e-11 | 2e-12 | Pass |
| Cdia | 25.492 | 6.376 | 3.998× | 622.82 | 229.70 | 2 | 26 | 1 | 4 | 1×1×2 | 16×16×16 | 0 | 1e-12 | Pass |
| GaAs · SOC | 22.936 | 6.964 | 3.294× | 942.61 | 314.74 | 2 | 26 | 1 | 4 | 3×3×3 | 24×24×24 | 8.98e-12 | 4e-12 | Pass |
| BCC Fe | 23.785 | 7.905 | 3.009× | 894.59 | 389.98 | 1 | 22 | 1 | 4 | 5×5×5 | 27×27×27 | 3.99e-12 | 1e-12 | Pass |

1 warm-up and 3 measured pairs.

| System | MPI × OMP | SCF samples per pair | RSS change | Max Δσ (Ha/Bohr³) | Max ΔM (μB) | Max site ΔM (μB) | Timing |
| --- | ---: | --- | ---: | ---: | ---: | ---: | --- |
| Methane | 1 × 4 | 13/13, 13/13, 16/14 | -58.89% | — | 0 | 0 | faster |
| Cdia | 1 × 4 | 11/11, 11/11, 11/11 | -63.12% | 0 | 0 | 0 | faster |
| GaAs · SOC | 1 × 4 | 15/15, 15/15, 15/15 | -66.61% | — | 0 | 0 | faster |
| BCC Fe | 1 × 4 | 19/19, 19/19, 19/19 | -56.41% | — | 0 | 0 | faster |

Median seconds, reference → development. Stage maxima can overlap.

| System | MPI × OMP | DFT / SCF sample | DFT | Diagonalization | Hamiltonian | Density FFT | Poisson | Force | Stress |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Methane | 1 × 4 | 0.081 → 0.061 | 1.050 → 0.797 | 0.031 → 0.016 | 0.297 → 0.354 | 0.000 → 0.000 | 0.190 → 0.213 | 0.019 → 0.019 | — → — |
| Cdia | 1 × 4 | 2.114 → 0.437 | 23.255 → 4.803 | 0.094 → 0.035 | 0.210 → 0.099 | 0.015 → 0.016 | 0.001 → 0.001 | 9.289 → 1.590 | — → 0.432 |
| GaAs · SOC | 1 × 4 | 1.298 → 0.343 | 19.464 → 5.149 | 4.036 → 0.790 | 1.975 → 0.754 | 0.026 → 0.024 | 0.006 → 0.005 | 7.138 → 2.222 | — → — |
| BCC Fe | 1 × 4 | 1.109 → 0.312 | 21.068 → 5.932 | 7.393 → 1.088 | 5.603 → 2.276 | 0.033 → 0.031 | 0.011 → 0.011 | 2.301 → 0.550 | — → — |

2 sockets, 64 physical cores, 125.5 GiB · C and Fortran Intel LLVM 2023.1.0 · Intel MPI 2021.9.0 · OpenMP libiomp5 2023.1.0 · ScaLAPACK MKL 2023.1.0 · MKL 2023.1.0 · ELPA 2018.05.001 · [Environment](benchmarks/environments/b0293cf2bdee5f70811badda92accba92a4194e7bf39519b216d4d64bbf067da.json)

**large v1 · subset** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [eef9e8d](https://github.com/cohsh/OpenMX-GitHub/commit/eef9e8d72e58f730045ddfaa880f45353d7fc39b) · 2026-12-29 · [Record](benchmarks/history/2026-12-29-large-154e0d445d31.json)

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Si · DC-LNO | 248.109 | 73.887 | 3.358× | 1321.42 | 1303.28 | 8 | 104 | 1 | 8 | 1×1×1 | 56×56×56 | 4.07e-08 | 2.74e-09 | Pass |

1 warm-up and 3 measured pairs.

| System | MPI × OMP | SCF samples per pair | RSS change | Max Δσ (Ha/Bohr³) | Max ΔM (μB) | Max site ΔM (μB) | Timing |
| --- | ---: | --- | ---: | ---: | ---: | ---: | --- |
| Si · DC-LNO | 1 × 8 | 17/18, 17/18, 17/18 | -1.37% | — | 0 | 0 | faster |

Median seconds, reference → development. Stage maxima can overlap.

| System | MPI × OMP | DFT / SCF sample | DFT | Diagonalization | Hamiltonian | Density FFT | Poisson | Force |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Si · DC-LNO | 1 × 8 | 14.415 → 3.991 | 245.053 → 71.839 | 230.902 → 65.606 | 4.688 → 2.560 | 0.125 → 0.115 | 0.079 → 0.084 | 2.987 → 0.698 |

### Neoverse V2

1 socket, 72 physical cores, 212.9 GiB · C GCC 12.4.0 · Fortran GNU Fortran 12.4.0 · Open MPI 4.1.6 · OpenMP libgomp unknown · OpenBLAS 0.3.21 · FFTW unknown · ELPA 2018.05.001 · [Environment](benchmarks/environments/9d297d4cc727aa88da806e2ac574df2510e396721a428613801c0aea9f439f3b.json)

**large v1 · subset** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [eef9e8d](https://github.com/cohsh/OpenMX-GitHub/commit/eef9e8d72e58f730045ddfaa880f45353d7fc39b) · 2026-12-29 · [Record](benchmarks/history/2026-12-29-large-27f42f2dac3c.json)

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Si · DC-LNO | 363.719 | 97.675 | 3.724× | 1374.38 | 1331.38 | 8 | 104 | 1 | 8 | 1×1×1 | 56×56×56 | 4.09e-08 | 3.06e-09 | Pass |

1 warm-up and 3 measured pairs.

| System | MPI × OMP | SCF samples per pair | RSS change | Max Δσ (Ha/Bohr³) | Max ΔM (μB) | Max site ΔM (μB) | Timing |
| --- | ---: | --- | ---: | ---: | ---: | ---: | --- |
| Si · DC-LNO | 1 × 8 | 17/18, 17/18, 17/18 | -3.13% | — | 0 | 0 | faster |

Median seconds, reference → development. Stage maxima can overlap.

| System | MPI × OMP | DFT / SCF sample | DFT | Diagonalization | Hamiltonian | Density FFT | Poisson | Force |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Si · DC-LNO | 1 × 8 | 21.278 → 5.351 | 361.721 → 96.311 | 351.280 → 87.820 | 4.211 → 4.609 | 0.057 → 0.055 | 0.060 → 0.065 | 1.999 → 0.494 |

### GPU · NVIDIA GH200

1 socket, 72 physical cores, 212.9 GiB · Host Neoverse V2, GPU count 1, VRAM 97871 MiB · C GCC 12.4.0 · Fortran GNU Fortran 12.4.0 · Open MPI 4.1.6 · OpenMP libgomp unknown · OpenBLAS 0.3.21 · FFTW unknown · ELPA 2018.05.001 · CUDA 12.6.77 · GPU driver NVIDIA 615.71.09 · cuBLAS 12.6.4 · cuSOLVER 11.7.1 · NVBLAS 12.6.4 · [Environment](benchmarks/environments/37d053c0c719fc7ed328769ab49702797cb79859ae486791af9380cfa3807f83.json)

Both builds link NVBLAS. The fork also uses cuSOLVER and CUDA grid kernels. GPU DGEMM calls through NVBLAS were 6714, 6730, 6724 upstream and 0, 0, 0 in the fork. The ratio includes all solver changes. Peak RSS covers host memory only.

**large v1 · subset** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [eef9e8d](https://github.com/cohsh/OpenMX-GitHub/commit/eef9e8d72e58f730045ddfaa880f45353d7fc39b) · 2026-12-29 · [Record](benchmarks/history/2026-12-29-large-fe78cedaec92.json)

| System | Upstream + NVBLAS (s) | Dev. + CUDA (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Si · DC-LNO | 322.165 | 8.925 | 36.099× | 1771.06 | 1816.50 | 8 | 104 | 1 | 8 | 1×1×1 | 56×56×56 | 3.11e-08 | 3.5e-09 | Pass |

1 warm-up and 3 measured pairs.

| System | MPI × OMP | SCF samples per pair | RSS change | Max Δσ (Ha/Bohr³) | Max ΔM (μB) | Max site ΔM (μB) | Timing |
| --- | ---: | --- | ---: | ---: | ---: | ---: | --- |
| Si · DC-LNO | 1 × 8 | 17/18, 17/18, 17/18 | +2.57% | — | 0 | 0 | faster |

Median seconds, reference → development. Stage maxima can overlap.

| System | MPI × OMP | DFT / SCF sample | DFT | Diagonalization | Hamiltonian | Density FFT | Poisson | Force |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Si · DC-LNO | 1 × 8 | 18.831 → 0.425 | 320.123 → 7.651 | 309.708 → 5.835 | 4.213 → 0.501 | 0.058 → 0.055 | 0.060 → 0.065 | 1.992 → 0.494 |

### AMD EPYC 7763 64-Core Processor

2 sockets, 128 physical cores, 251.2 GiB · C and Fortran Intel LLVM 2022.2.1 · Intel MPI 2021.12 · OpenMP libiomp5 2022.2.1 · ScaLAPACK MKL 2024.1 · MKL 2024.1 · ELPA 2018.05.001 · [Environment](benchmarks/environments/01ccb9d062687767acecd4cb0e07cdb04c9ca8a041912d417e1b54525c5029fd.json)

**materials v3 · subset** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [eef9e8d](https://github.com/cohsh/OpenMX-GitHub/commit/eef9e8d72e58f730045ddfaa880f45353d7fc39b) · 2026-12-29 · [bi](benchmarks/history/2026-12-29-materials-17ddd094c289.json) · [nio](benchmarks/history/2026-12-29-materials-6967803ec564.json) · [tio2](benchmarks/history/2026-12-29-materials-9aaccc557de7.json) · [cavo3](benchmarks/history/2026-12-29-materials-0d9db52d6b59.json) · [srvo3](benchmarks/history/2026-12-29-materials-77d02242f215.json) · [pd](benchmarks/history/2026-12-29-materials-9bb37cbd5930.json) · [si7c](benchmarks/history/2026-12-29-materials-9ce70dcef8fe.json)

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Bi(111) · SOC | — | — | — | — | — | 2 | 44 | 1 | 4 | 5×5×1 | — | — | — | mismatch |
| NiO · U | 52.479 | 13.847 | 3.790× | 923.59 | 444.15 | 4 | 76 | 1 | 4 | 3×3×3 | 18×18×18 | 1.02e-12 | 9e-12 | Pass |
| TiO₂ | 20.494 | 9.097 | 2.253× | 1034.65 | 649.78 | 6 | 46 | 1 | 4 | 3×3×3 | 50×50×32 | 5.7e-11 | 4.25e-10 | Pass |
| CaVO₃ | 53.387 | 17.997 | 2.966× | 1454.90 | 883.77 | 5 | 77 | 1 | 4 | 3×3×3 | 36×36×36 | 1.99e-12 | 1.1e-11 | Pass |
| SrVO₃ | — | — | — | — | — | 5 | 70 | 1 | 4 | 3×3×3 | — | — | — | mismatch |
| Pd(111) | 70.200 | 36.131 | 1.943× | 1525.03 | 1214.01 | 5 | 70 | 1 | 4 | 1×4×4 | 700×25×25 | 8.01e-12 | 1.3e-11 | Pass |
| Si₇C | 30.585 | 10.227 | 2.991× | 937.32 | 583.48 | 8 | 104 | 1 | 4 | 3×3×3 | 42×42×42 | 0 | 2e-12 | Pass |

Planned sampling of 1 warm-up and 3 measured pairs.

| System | MPI × OMP | SCF samples per pair | RSS change | Max Δσ (Ha/Bohr³) | Max ΔM (μB) | Max site ΔM (μB) | Timing |
| --- | ---: | --- | ---: | ---: | ---: | ---: | --- |
| Bi(111) · SOC | 1 × 4 | — | — | — | — | — | mismatch |
| NiO · U | 1 × 4 | 45/45, 45/45, 45/45 | -51.91% | — | 0 | 0 | faster |
| TiO₂ | 1 × 4 | 23/23, 23/23, 23/28 | -37.20% | — | 0 | 0 | faster |
| CaVO₃ | 1 × 4 | 19/19, 19/19, 19/19 | -39.26% | — | 0 | 0 | faster |
| SrVO₃ | 1 × 4 | — | — | — | — | — | mismatch |
| Pd(111) | 1 × 4 | 59/59, 59/59, 59/59 | -20.39% | — | 0 | 0 | faster |
| Si₇C | 1 × 4 | 25/25, 25/25, 25/25 | -37.75% | — | 0 | 0 | faster |

Median seconds, reference → development. Stage maxima can overlap.

| System | MPI × OMP | DFT / SCF sample | DFT | Diagonalization | Hamiltonian | Density FFT | Poisson | Force |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Bi(111) · SOC | 1 × 4 | — → — | — → — | — → — | — → — | — → — | — → — | — → — |
| NiO · U | 1 × 4 | 1.119 → 0.263 | 50.350 → 11.828 | 27.999 → 4.001 | 2.409 → 1.109 | 0.000 → 0.000 | 0.030 → 0.030 | 8.732 → 2.360 |
| TiO₂ | 1 × 4 | 0.753 → 0.299 | 17.308 → 7.119 | 1.880 → 0.396 | 4.049 → 2.419 | 0.051 → 0.048 | 0.044 → 0.044 | 3.043 → 0.963 |
| CaVO₃ | 1 × 4 | 2.575 → 0.823 | 48.925 → 15.631 | 6.714 → 1.100 | 7.586 → 4.198 | 0.035 → 0.034 | 0.022 → 0.022 | 16.201 → 3.692 |
| SrVO₃ | 1 × 4 | — → — | — → — | — → — | — → — | — → — | — → — | — → — |
| Pd(111) | 1 × 4 | 1.125 → 0.542 | 66.371 → 31.995 | 10.152 → 2.239 | 22.746 → 14.541 | 0.507 → 0.462 | 0.637 → 0.649 | 6.956 → 1.807 |
| Si₇C | 1 × 4 | 1.111 → 0.331 | 27.785 → 8.281 | 10.277 → 1.740 | 4.085 → 2.243 | 0.052 → 0.048 | 0.044 → 0.044 | 4.094 → 1.084 |

2 sockets, 128 physical cores, 251.2 GiB · C and Fortran Intel LLVM 2022.2.1 · Intel MPI 2021.12 · OpenMP libiomp5 2022.2.1 · ScaLAPACK MKL 2024.1 · MKL 2024.1 · ELPA 2018.05.001 · [Environment](benchmarks/environments/120ecf46d5bed565c15dbe25379b62f9e035356137d75e0a8a2f22b0be80f12a.json)

**materials v3 · subset** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [eef9e8d](https://github.com/cohsh/OpenMX-GitHub/commit/eef9e8d72e58f730045ddfaa880f45353d7fc39b) · 2026-12-29 · [ca](benchmarks/history/2026-12-29-materials-fa6d9de90c25.json) · [cu](benchmarks/history/2026-12-29-materials-8c196dfe5700.json) · [co](benchmarks/history/2026-12-29-materials-34d93a55ad20.json) · [ni](benchmarks/history/2026-12-29-materials-df9585e26adc.json) · [mn](benchmarks/history/2026-12-29-materials-2aa48f99a895.json) · [scn](benchmarks/history/2026-12-29-materials-bbae49ac9586.json) · [tin](benchmarks/history/2026-12-29-materials-271f035454af.json) · [vn](benchmarks/history/2026-12-29-materials-2b61ec677498.json) · [nacl](benchmarks/history/2026-12-29-materials-580a6cf631db.json) · [feo](benchmarks/history/2026-12-29-materials-a316aac71e14.json) · [mos2](benchmarks/history/2026-12-29-materials-61e3900e9e06.json) · [graphene](benchmarks/history/2026-12-29-materials-3a188bb6338e.json)

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Ca · fcc | 23.247 | 8.042 | 2.891× | 1151.99 | 693.02 | 1 | 23 | 1 | 4 | 6×6×6 | 36×36×36 | 0 | 0 | Pass |
| Cu · fcc | 37.574 | 8.168 | 4.600× | 1016.46 | 382.11 | 1 | 34 | 1 | 4 | 6×6×6 | 20×20×20 | 3.01e-12 | 0 | Pass |
| Co · hcp | 96.959 | 38.304 | 2.531× | 1108.14 | 749.22 | 2 | 36 | 1 | 4 | 5×5×3 | 32×32×60 | 1.09e-10 | 6.9e-11 | Pass |
| Ni · fcc | 222.348 | 83.439 | 2.665× | 1596.78 | 1259.91 | 4 | 72 | 1 | 4 | 4×4×4 | 54×54×54 | 1.61e-10 | 4.7e-11 | Pass |
| Mn · fcc, spin off | 64.970 | 23.339 | 2.784× | 1602.64 | 1122.54 | 1 | 34 | 1 | 4 | 6×6×6 | 36×36×36 | 3e-12 | 1e-12 | Pass |
| ScN | 42.613 | 14.650 | 2.909× | 1079.08 | 704.27 | 2 | 27 | 1 | 4 | 4×4×4 | 28×28×28 | 9.95e-13 | 2e-12 | Pass |
| TiN | 22.437 | 7.307 | 3.070× | 855.06 | 465.84 | 2 | 27 | 1 | 4 | 4×4×4 | 27×27×27 | 3.91e-10 | 3e-12 | Pass |
| VN | 17.048 | 5.571 | 3.060× | 715.61 | 360.02 | 2 | 27 | 1 | 4 | 4×4×4 | 25×25×25 | 5.77e-10 | 1e-12 | Pass |
| NaCl | 10.654 | 3.721 | 2.863× | 942.71 | 301.72 | 2 | 21 | 1 | 4 | 4×4×4 | 24×24×24 | 0 | 0 | Pass |
| FeO · U | 85.235 | 27.533 | 3.096× | 1423.43 | 765.18 | 4 | 76 | 1 | 4 | 3×3×3 | 28×28×28 | 6.99e-12 | 9e-12 | Pass |
| MoS₂ | 15.692 | 6.572 | 2.388× | 771.94 | 422.85 | 3 | 31 | 1 | 4 | 5×5×1 | 24×24×840 | 9.95e-13 | 0 | Pass |
| Graphene · buckled | — | — | — | — | — | 2 | 16 | 1 | 4 | 7×7×1 | — | — | — | mismatch |

Planned sampling of 1 warm-up and 3 measured pairs.

| System | MPI × OMP | SCF samples per pair | RSS change | Max Δσ (Ha/Bohr³) | Max ΔM (μB) | Max site ΔM (μB) | Timing |
| --- | ---: | --- | ---: | ---: | ---: | ---: | --- |
| Ca · fcc | 1 × 4 | 12/12, 12/12, 12/12 | -39.84% | — | 0 | 0 | faster |
| Cu · fcc | 1 × 4 | 15/15, 15/15, 15/15 | -62.41% | — | 0 | 0 | faster |
| Co · hcp | 1 × 4 | 54/54, 57/54, 58/59 | -32.39% | — | 0 | 2.5e-08 | faster |
| Ni · fcc | 1 × 4 | 49/49, 53/55, 55/51 | -21.10% | — | 0 | 5.2e-08 | faster |
| Mn · fcc, spin off | 1 × 4 | 16/16, 16/16, 16/16 | -29.96% | — | 0 | 0 | faster |
| ScN | 1 × 4 | 23/23, 23/23, 23/23 | -34.73% | — | 0 | 0 | faster |
| TiN | 1 × 4 | 22/22, 22/22, 22/22 | -45.52% | — | 0 | 0 | faster |
| VN | 1 × 4 | 24/24, 24/24, 24/24 | -49.69% | — | 0 | 0 | faster |
| NaCl | 1 × 4 | 20/20, 20/20, 20/20 | -67.99% | — | 0 | 0 | faster |
| FeO · U | 1 × 4 | 64/64, 64/64, 64/66 | -46.24% | — | 0 | 0 | faster |
| MoS₂ | 1 × 4 | 68/39, 69/39, 63/41 | -45.22% | — | 0 | 0 | faster |
| Graphene · buckled | 1 × 4 | — | — | — | — | — | mismatch |

Median seconds, reference → development. Stage maxima can overlap.

| System | MPI × OMP | DFT / SCF sample | DFT | Diagonalization | Hamiltonian | Density FFT | Poisson | Force |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Ca · fcc | 1 × 4 | 1.741 → 0.528 | 20.887 → 6.340 | 3.864 → 0.941 | 4.877 → 2.525 | 0.029 → 0.028 | 0.014 → 0.014 | 5.566 → 0.881 |
| Cu · fcc | 1 × 4 | 2.389 → 0.429 | 35.836 → 6.438 | 13.330 → 2.656 | 1.615 → 0.776 | 0.020 → 0.019 | 0.003 → 0.003 | 11.255 → 1.476 |
| Co · hcp | 1 × 4 | 1.640 → 0.671 | 94.248 → 36.238 | 24.144 → 5.293 | 31.822 → 16.767 | 0.000 → 0.000 | 0.187 → 0.182 | 6.877 → 1.196 |
| Ni · fcc | 1 × 4 | 4.118 → 1.582 | 218.202 → 80.510 | 67.279 → 10.160 | 66.813 → 37.251 | 0.000 → 0.000 | 0.343 → 0.323 | 14.667 → 2.631 |
| Mn · fcc, spin off | 1 × 4 | 3.872 → 1.331 | 61.949 → 21.302 | 21.055 → 4.079 | 15.189 → 7.827 | 0.032 → 0.031 | 0.018 → 0.018 | 9.586 → 2.158 |
| ScN | 1 × 4 | 1.694 → 0.542 | 38.956 → 12.472 | 4.203 → 1.034 | 7.435 → 4.143 | 0.027 → 0.026 | 0.012 → 0.012 | 11.639 → 2.427 |
| TiN | 1 × 4 | 0.904 → 0.253 | 19.883 → 5.573 | 3.025 → 0.681 | 2.931 → 1.565 | 0.027 → 0.026 | 0.011 → 0.012 | 5.994 → 1.162 |
| VN | 1 × 4 | 0.618 → 0.164 | 14.842 → 3.938 | 3.210 → 0.666 | 1.859 → 0.969 | 0.025 → 0.024 | 0.009 → 0.009 | 4.041 → 0.752 |
| NaCl | 1 × 4 | 0.420 → 0.108 | 8.397 → 2.153 | 1.285 → 0.329 | 0.820 → 0.436 | 0.023 → 0.022 | 0.007 → 0.007 | 1.986 → 0.412 |
| FeO · U | 1 × 4 | 1.294 → 0.400 | 82.794 → 25.666 | 38.467 → 5.939 | 10.401 → 5.031 | 0.000 → 0.000 | 0.078 → 0.075 | 9.632 → 2.446 |
| MoS₂ | 1 × 4 | 0.189 → 0.103 | 12.595 → 4.051 | 1.869 → 0.283 | 3.160 → 1.171 | 0.000 → 0.000 | 1.494 → 0.878 | 0.988 → 0.275 |
| Graphene · buckled | 1 × 4 | — → — | — → — | — → — | — → — | — → — | — → — | — → — |

2 sockets, 128 physical cores, 251.2 GiB · C and Fortran Intel LLVM 2022.2.1 · Intel MPI 2021.12 · OpenMP libiomp5 2022.2.1 · ScaLAPACK MKL 2024.1 · MKL 2024.1 · ELPA 2018.05.001 · [Environment](benchmarks/environments/92b64045038813dc826250e555800d0ad3ec57131e182a07ec8a161830878f4f.json)

**materials v3 · subset** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [eef9e8d](https://github.com/cohsh/OpenMX-GitHub/commit/eef9e8d72e58f730045ddfaa880f45353d7fc39b) · 2026-12-29 · [fept](benchmarks/history/2026-12-29-materials-72e2f59432c6.json) · [ag](benchmarks/history/2026-12-29-materials-2e0e8b1b1f76.json) · [au](benchmarks/history/2026-12-29-materials-54ee6522073a.json)

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| FePt | 92.478 | 28.059 | 3.296× | 1354.50 | 801.66 | 4 | 64 | 1 | 4 | 4×4×4 | 32×32×32 | 1.27e-10 | 1.5e-11 | Pass |
| Ag(111) | 59.330 | 33.610 | 1.765× | 1774.72 | 1281.81 | 5 | 70 | 1 | 4 | 1×4×4 | 735×27×27 | 9.21e-11 | 1.9e-11 | Pass |
| Au(111) | 55.603 | 30.396 | 1.829× | 1842.18 | 1297.07 | 5 | 70 | 1 | 4 | 1×4×4 | 735×27×27 | 3.96e-10 | 2e-12 | Pass |

1 warm-up and 3 measured pairs.

| System | MPI × OMP | SCF samples per pair | RSS change | Max Δσ (Ha/Bohr³) | Max ΔM (μB) | Max site ΔM (μB) | Timing |
| --- | ---: | --- | ---: | ---: | ---: | ---: | --- |
| FePt | 1 × 4 | 25/25, 26/25, 24/24 | -40.81% | — | 0 | 1e-09 | faster |
| Ag(111) | 1 × 4 | 55/55, 55/55, 55/55 | -27.77% | — | 0 | 0 | faster |
| Au(111) | 1 × 4 | 51/51, 51/51, 51/51 | -29.59% | — | 0 | 0 | faster |

Median seconds, reference → development. Stage maxima can overlap.

| System | MPI × OMP | DFT / SCF sample | DFT | Diagonalization | Hamiltonian | Density FFT | Poisson | Force |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| FePt | 1 × 4 | 3.519 → 0.991 | 87.967 → 24.669 | 35.164 → 4.839 | 16.243 → 8.442 | 0.045 → 0.041 | 0.021 → 0.022 | 13.982 → 3.252 |
| Ag(111) | 1 × 4 | 0.987 → 0.529 | 54.264 → 29.073 | 7.110 → 1.924 | 19.833 → 12.980 | 0.648 → 0.610 | 0.750 → 0.769 | 4.119 → 1.063 |
| Au(111) | 1 × 4 | 0.992 → 0.512 | 50.587 → 26.090 | 7.835 → 1.509 | 16.408 → 11.342 | 0.606 → 0.567 | 0.703 → 0.708 | 4.223 → 1.101 |

2 sockets, 128 physical cores, 251.2 GiB · C and Fortran Intel LLVM 2022.2.1 · Intel MPI 2021.12 · OpenMP libiomp5 2022.2.1 · ScaLAPACK MKL 2024.1 · MKL 2024.1 · ELPA 2018.05.001 · [Environment](benchmarks/environments/8e8d9e7d8e71c37fb2c88aeca379c67d56ab932db362bbd3e3ff0b71b91b5d17.json)

**materials v3 · subset** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [eef9e8d](https://github.com/cohsh/OpenMX-GitHub/commit/eef9e8d72e58f730045ddfaa880f45353d7fc39b) · 2026-12-29 · [bi](benchmarks/history/2026-12-29-materials-bb29fe969a38.json) · [srvo3](benchmarks/history/2026-12-29-materials-73b0faab932c.json) · [graphene](benchmarks/history/2026-12-29-materials-72c6fafe7b1d.json)

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Bi(111) · SOC | 39.639 | 17.714 | 2.238× | 1509.77 | 1009.08 | 2 | 44 | 1 | 4 | 5×5×1 | 40×40×210 | 9.95e-13 | 6e-12 | Pass |
| SrVO₃ | 93.969 | 38.901 | 2.416× | 1594.66 | 1062.27 | 5 | 70 | 1 | 4 | 3×3×3 | 40×40×40 | 1.48e-10 | 1.5e-11 | Pass |
| Graphene · buckled | 4.378 | 2.539 | 1.724× | 496.00 | 172.94 | 2 | 16 | 1 | 4 | 7×7×1 | 16×16×75 | 9e-11 | 4.45e-10 | Pass |

1 warm-up and 3 measured pairs.

| System | MPI × OMP | SCF samples per pair | RSS change | Max Δσ (Ha/Bohr³) | Max ΔM (μB) | Max site ΔM (μB) | Timing |
| --- | ---: | --- | ---: | ---: | ---: | ---: | --- |
| Bi(111) · SOC | 1 × 4 | 21/21, 21/21, 21/21 | -33.16% | — | 0 | 0 | faster |
| SrVO₃ | 1 × 4 | 50/51, 51/52, 52/51 | -33.39% | — | 0 | 0 | faster |
| Graphene · buckled | 1 × 4 | 17/17, 17/17, 17/17 | -65.13% | — | 0 | 0 | faster |

Median seconds, reference → development. Stage maxima can overlap.

| System | MPI × OMP | DFT / SCF sample | DFT | Diagonalization | Hamiltonian | Density FFT | Poisson | Force |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Bi(111) · SOC | 1 × 4 | 1.719 → 0.692 | 36.093 → 14.530 | 6.271 → 2.550 | 13.052 → 5.532 | 0.406 → 0.361 | 0.167 → 0.175 | 4.502 → 0.993 |
| SrVO₃ | 1 × 4 | 1.733 → 0.710 | 88.403 → 36.188 | 14.650 → 2.751 | 30.389 → 15.979 | 0.074 → 0.068 | 0.073 → 0.076 | 12.786 → 3.442 |
| Graphene · buckled | 1 × 4 | 0.163 → 0.063 | 2.769 → 1.067 | 1.299 → 0.562 | 0.255 → 0.166 | 0.035 → 0.033 | 0.008 → 0.008 | 0.179 → 0.041 |

2 sockets, 128 physical cores, 251.2 GiB · C and Fortran Intel LLVM 2022.2.1 · Intel MPI 2021.12 · OpenMP libiomp5 2022.2.1 · ScaLAPACK MKL 2024.1 · MKL 2024.1 · ELPA 2018.05.001 · [Environment](benchmarks/environments/de2d4460d943ef6774d9cc5f3afe5aec89729e675c4cf658e84a12a45493937e.json)

**materials v3 · subset** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [eef9e8d](https://github.com/cohsh/OpenMX-GitHub/commit/eef9e8d72e58f730045ddfaa880f45353d7fc39b) · 2026-12-29 · [coo](benchmarks/history/2026-12-29-materials-943ff1d3a3e4.json) · [mno](benchmarks/history/2026-12-29-materials-9a87c09a09fe.json) · [al](benchmarks/history/2026-12-29-materials-d713a99b2094.json)

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| CoO · U | 57.394 | 18.135 | 3.165× | 1217.77 | 769.55 | 4 | 76 | 1 | 4 | 3×3×3 | 28×28×28 | 5.39e-09 | 3.2e-11 | Pass |
| MnO | — | — | — | — | — | 4 | 28 | 1 | 4 | 3×3×3 | — | — | — | mismatch |
| Al(111) | 57.943 | 31.225 | 1.856× | 1456.33 | 1140.66 | 5 | 70 | 1 | 4 | 1×4×4 | 729×25×25 | 8e-12 | 5e-12 | Pass |

Planned sampling of 1 warm-up and 3 measured pairs.

| System | MPI × OMP | SCF samples per pair | RSS change | Max Δσ (Ha/Bohr³) | Max ΔM (μB) | Max site ΔM (μB) | Timing |
| --- | ---: | --- | ---: | ---: | ---: | ---: | --- |
| CoO · U | 1 × 4 | 39/39, 39/43, 39/42 | -36.81% | — | 0 | 1e-09 | faster |
| MnO | 1 × 4 | — | — | — | — | — | mismatch |
| Al(111) | 1 × 4 | 64/64, 64/64, 64/64 | -21.68% | — | 0 | 0 | faster |

Median seconds, reference → development. Stage maxima can overlap.

| System | MPI × OMP | DFT / SCF sample | DFT | Diagonalization | Hamiltonian | Density FFT | Poisson | Force |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| CoO · U | 1 × 4 | 1.407 → 0.386 | 54.855 → 16.217 | 23.568 → 3.866 | 7.013 → 3.520 | 0.000 → 0.000 | 0.054 → 0.055 | 9.469 → 2.385 |
| MnO | 1 × 4 | — → — | — → — | — → — | — → — | — → — | — → — | — → — |
| Al(111) | 1 × 4 | 0.852 → 0.444 | 54.516 → 28.433 | 8.502 → 1.895 | 18.840 → 12.167 | 0.615 → 0.560 | 0.723 → 0.737 | 3.893 → 0.986 |

## Reproduction and scope

Use the [fixed suite protocol](docs/benchmarks.md), the [v1](benchmarks/v1.json), [v2](benchmarks/v2.json) and [v3](benchmarks/v3.json) catalogs and the [numerical checks](openmx4.0/tests/README.md). SCF convergence, parameter convergence and physical accuracy are distinct. Agreement of two builds alone cannot establish the latter two.

[Measurement history](benchmarks/history/README.md)
