# Latest Benchmark Results

CPU measurements for this unofficial fork of [OpenMX](https://www.openmx-square.org/). Tables marked as subsets cover only the cases and layouts shown. Speedup divides the reference median by the candidate median for the same case. Peak RSS is per process, using the largest rank peak for MPI. A positive RSS change means more memory. A dash marks missing or inapplicable data.

## Direct comparisons with upstream 4.0.1

### Intel(R) Xeon(R) Gold 6338 CPU @ 2.00GHz

2 sockets, 64 physical cores, 125.5 GiB · C and Fortran Intel LLVM 2023.1.0 · Intel MPI 2021.9.0 · OpenMP libiomp5 2023.1.0 · ScaLAPACK MKL 2023.1.0 · MKL 2023.1.0 · ELPA 2018.05.001 · [Environment](benchmarks/environments/b0293cf2bdee5f70811badda92accba92a4194e7bf39519b216d4d64bbf067da.json)

**standard v1** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [3b4937c](https://github.com/cohsh/OpenMX-GitHub/commit/3b4937c8e749381acf6da7a27ba8ab3a9217d64c) · 2026-12-28 · [Record](benchmarks/history/2026-12-28-standard-72dd6781fb3e.json)

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Methane | 4.991 | 3.427 | 1.457× | 491.79 | 487.24 | 5 | 8 | 1 | 4 | 1×1×1 | 64×64×64 | 1.8e-11 | 2e-12 | Pass |
| Cdia | 25.354 | 7.439 | 3.408× | 621.58 | 616.64 | 2 | 26 | 1 | 4 | 1×1×2 | 16×16×16 | 0 | 1e-12 | Pass |
| GaAs · SOC | 22.544 | 8.541 | 2.639× | 944.65 | 945.20 | 2 | 26 | 1 | 4 | 3×3×3 | 24×24×24 | 1.4e-11 | 6e-12 | Pass |
| BCC Fe | 23.290 | 8.821 | 2.640× | 892.91 | 896.47 | 1 | 22 | 1 | 4 | 5×5×5 | 27×27×27 | 5e-12 | 1e-12 | Pass |

1 warm-up and 3 measured pairs.

| System | MPI × OMP | SCF samples per pair | RSS change | Max Δσ (Ha/Bohr³) | Max ΔM (μB) | Max site ΔM (μB) | Timing |
| --- | ---: | --- | ---: | ---: | ---: | ---: | --- |
| Methane | 1 × 4 | 13/13, 13/14, 13/14 | -0.93% | — | 0 | 0 | faster |
| Cdia | 1 × 4 | 11/11, 11/11, 11/11 | -0.79% | 0 | 0 | 0 | faster |
| GaAs · SOC | 1 × 4 | 15/15, 15/15, 15/15 | +0.06% | — | 0 | 0 | faster |
| BCC Fe | 1 × 4 | 19/19, 19/19, 19/19 | +0.40% | — | 0 | 0 | faster |

Median seconds, reference → development. Stage maxima can overlap.

| System | MPI × OMP | DFT / SCF sample | DFT | Diagonalization | Hamiltonian | Density FFT | Poisson | Force | Stress |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Methane | 1 × 4 | 0.103 → 0.068 | 1.336 → 0.940 | 0.428 → 0.036 | 0.276 → 0.364 | 0.000 → 0.000 | 0.178 → 0.204 | 0.018 → 0.018 | — → — |
| Cdia | 1 × 4 | 2.105 → 0.529 | 23.150 → 5.818 | 0.106 → 0.036 | 0.209 → 0.099 | 0.016 → 0.016 | 0.001 → 0.001 | 9.288 → 1.590 | — → 0.437 |
| GaAs · SOC | 1 × 4 | 1.275 → 0.445 | 19.118 → 6.678 | 4.057 → 0.822 | 1.974 → 0.783 | 0.025 → 0.024 | 0.006 → 0.005 | 6.957 → 2.285 | — → — |
| BCC Fe | 1 × 4 | 1.084 → 0.351 | 20.600 → 6.676 | 7.310 → 1.062 | 5.579 → 2.283 | 0.032 → 0.032 | 0.011 → 0.011 | 2.097 → 0.678 | — → — |

2 sockets, 64 physical cores, 125.5 GiB · C and Fortran Intel LLVM 2023.1.0 · Intel MPI 2021.9.0 · OpenMP libiomp5 2023.1.0 · ScaLAPACK MKL 2023.1.0 · MKL 2023.1.0 · ELPA 2018.05.001 · [Environment](benchmarks/environments/b0293cf2bdee5f70811badda92accba92a4194e7bf39519b216d4d64bbf067da.json)

**large v1 · subset** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [3b4937c](https://github.com/cohsh/OpenMX-GitHub/commit/3b4937c8e749381acf6da7a27ba8ab3a9217d64c) · 2026-12-28 · [Record](benchmarks/history/2026-12-28-large-400a1e89c56a.json)

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Si · DC-LNO | 247.555 | 78.547 | 3.152× | 1342.04 | 1362.59 | 8 | 104 | 1 | 8 | 1×1×1 | 56×56×56 | 2.01e-08 | 3.26e-09 | Pass |

1 warm-up and 3 measured pairs.

| System | MPI × OMP | SCF samples per pair | RSS change | Max Δσ (Ha/Bohr³) | Max ΔM (μB) | Max site ΔM (μB) | Timing |
| --- | ---: | --- | ---: | ---: | ---: | ---: | --- |
| Si · DC-LNO | 1 × 8 | 17/18, 17/18, 17/18 | +1.53% | — | 0 | 0 | faster |

Median seconds, reference → development. Stage maxima can overlap.

| System | MPI × OMP | DFT / SCF sample | DFT | Diagonalization | Hamiltonian | Density FFT | Poisson | Force |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Si · DC-LNO | 1 × 8 | 14.388 → 4.217 | 244.595 → 75.914 | 230.644 → 67.987 | 4.624 → 3.078 | 0.124 → 0.113 | 0.079 → 0.082 | 2.942 → 0.734 |

2 sockets, 64 physical cores, 125.5 GiB · C and Fortran Intel LLVM 2023.1.0 · Intel MPI 2021.9.0 · OpenMP libiomp5 2023.1.0 · ScaLAPACK MKL 2023.1.0 · MKL 2023.1.0 · ELPA 2018.05.001 · [Environment](benchmarks/environments/b0293cf2bdee5f70811badda92accba92a4194e7bf39519b216d4d64bbf067da.json)

**large v1 · subset** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [3b4937c](https://github.com/cohsh/OpenMX-GitHub/commit/3b4937c8e749381acf6da7a27ba8ab3a9217d64c) · 2026-12-28 · [Record](benchmarks/history/2026-12-28-large-c667d7ba94ac.json)

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Methane · EF | 16.152 | 14.227 | 1.135× | 1195.55 | 1287.49 | 5 | 16 | 1 | 8 | 1×1×1 | 70×63×70 | 3.76e-08 | 5.43e-08 | Pass, RSS regression (+7.69%) |

1 warm-up and 3 measured pairs.

| System | MPI × OMP | SCF samples per pair | RSS change | Max Δσ (Ha/Bohr³) | Max ΔM (μB) | Max site ΔM (μB) | Timing |
| --- | ---: | --- | ---: | ---: | ---: | ---: | --- |
| Methane · EF | 1 × 8 | 138/138, 138/138, 138/138 | +7.69% | — | 0 | 0 | faster · regression |

Median seconds, reference → development. Stage maxima can overlap.

| System | MPI × OMP | DFT / SCF sample | DFT | Diagonalization | Hamiltonian | Density FFT | Poisson | Force |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Methane · EF | 1 × 8 | 0.094 → 0.085 | 12.963 → 11.737 | 0.204 → 0.218 | 4.831 → 4.867 | 0.000 → 0.000 | 2.160 → 2.100 | 0.432 → 0.316 |

2 sockets, 64 physical cores, 125.5 GiB · C and Fortran Intel LLVM 2023.1.0 · Intel MPI 2021.9.0 · OpenMP libiomp5 2023.1.0 · ScaLAPACK MKL 2023.1.0 · MKL 2023.1.0 · ELPA 2018.05.001 · [Environment](benchmarks/environments/b0293cf2bdee5f70811badda92accba92a4194e7bf39519b216d4d64bbf067da.json)

**size v2 · subset** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [3b4937c](https://github.com/cohsh/OpenMX-GitHub/commit/3b4937c8e749381acf6da7a27ba8ab3a9217d64c) · 2026-12-28 · [d8-k2](benchmarks/history/2026-12-28-size-949847d5e8a9.json) · [d16-k2](benchmarks/history/2026-12-28-size-cb652c7d3a65.json) · [d32-k2](benchmarks/history/2026-12-28-size-ab54bb5fcf27.json) · [d64-k2](benchmarks/history/2026-12-28-size-c72cc9c711ad.json)

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Diamond · 8 · 2×2×2 | 7.181 | 3.706 | 1.937× | 902.50 | 903.18 | 8 | 32 | 1 | 8 | 2×2×2 | 24×24×24 | 0 | 1e-12 | Pass |
| Diamond · 16 · 2×2×2 | 12.581 | 5.739 | 2.192× | 1006.70 | 1007.89 | 16 | 64 | 1 | 8 | 2×2×2 | 48×24×24 | 0 | 1e-12 | Pass |
| Diamond · 32 · 2×2×2 | 24.248 | 10.284 | 2.358× | 1210.62 | 1209.86 | 32 | 128 | 1 | 8 | 2×2×2 | 48×48×24 | 0 | 1e-12 | Pass |
| Diamond · 64 · 2×2×2 | 59.560 | 23.722 | 2.511× | 1612.84 | 1610.27 | 64 | 256 | 1 | 8 | 2×2×2 | 48×48×48 | 1.02e-12 | 1e-12 | Pass |

1 warm-up and 3 measured pairs.

| System | MPI × OMP | SCF samples per pair | RSS change | Max Δσ (Ha/Bohr³) | Max ΔM (μB) | Max site ΔM (μB) | Timing |
| --- | ---: | --- | ---: | ---: | ---: | ---: | --- |
| Diamond · 8 · 2×2×2 | 1 × 8 | 20/20, 20/20, 20/20 | +0.07% | — | 0 | 0 | faster |
| Diamond · 16 · 2×2×2 | 1 × 8 | 20/20, 20/20, 20/20 | +0.12% | — | 0 | 0 | faster |
| Diamond · 32 · 2×2×2 | 1 × 8 | 20/20, 20/20, 20/20 | -0.06% | — | 0 | 0 | faster |
| Diamond · 64 · 2×2×2 | 1 × 8 | 20/20, 20/20, 20/20 | -0.16% | — | 0 | 0 | faster |

Median seconds, reference → development. Stage maxima can overlap.

| System | MPI × OMP | DFT / SCF sample | DFT | Diagonalization | Hamiltonian | Density FFT | Poisson | Force |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Diamond · 8 · 2×2×2 | 1 × 8 | 0.258 → 0.102 | 5.152 → 2.033 | 0.393 → 0.115 | 0.117 → 0.098 | 0.020 → 0.020 | 0.007 → 0.007 | 1.249 → 0.340 |
| Diamond · 16 · 2×2×2 | 1 × 8 | 0.519 → 0.193 | 10.377 → 3.859 | 1.560 → 0.282 | 0.232 → 0.179 | 0.026 → 0.023 | 0.014 → 0.013 | 2.311 → 0.678 |
| Diamond · 32 · 2×2×2 | 1 × 8 | 1.089 → 0.406 | 21.779 → 8.113 | 4.617 → 1.247 | 0.431 → 0.327 | 0.038 → 0.035 | 0.027 → 0.027 | 4.573 → 1.353 |
| Diamond · 64 · 2×2×2 | 1 × 8 | 2.819 → 1.045 | 56.375 → 20.900 | 22.048 → 7.033 | 0.939 → 0.691 | 0.089 → 0.078 | 0.056 → 0.055 | 9.075 → 2.711 |

## Reproduction and scope

Use the [fixed suite protocol](docs/benchmarks.md), the [v1](benchmarks/v1.json) and [v2](benchmarks/v2.json) catalogs and the [numerical checks](openmx4.0/tests/README.md). SCF convergence, parameter convergence and physical accuracy are distinct. Agreement of two builds alone cannot establish the latter two.

[Measurement history](benchmarks/history/README.md)
