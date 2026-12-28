# Latest Benchmark Results

CPU measurements for this unofficial fork of [OpenMX](https://www.openmx-square.org/). Tables marked as subsets cover only the cases and layouts shown. Speedup divides the reference median by the candidate median for the same case. Peak RSS is per process, using the largest rank peak for MPI. A positive RSS change means more memory. A dash marks missing or inapplicable data.

## Direct comparisons with upstream 4.0.1

### Intel(R) Xeon(R) Gold 6338 CPU @ 2.00GHz

2 sockets, 64 physical cores, 125.5 GiB · C and Fortran Intel LLVM 2023.1.0 · Intel MPI 2021.9.0 · OpenMP libiomp5 2023.1.0 · ScaLAPACK MKL 2023.1.0 · MKL 2023.1.0 · ELPA 2018.05.001 · [Environment](benchmarks/environments/b0293cf2bdee5f70811badda92accba92a4194e7bf39519b216d4d64bbf067da.json)

**standard v1** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [98b08aa](https://github.com/cohsh/OpenMX-GitHub/commit/98b08aaa1fc26d05e63687f25a5decba9cd6670b) · 2026-12-28 · [Record](benchmarks/history/2026-12-28-standard-881aae88e9d8.json)

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Methane | 4.861 | 3.453 | 1.408× | 489.88 | 203.32 | 5 | 8 | 1 | 4 | 1×1×1 | 64×64×64 | 5.9e-11 | 7e-12 | Pass |
| Cdia | 25.329 | 6.362 | 3.981× | 623.78 | 236.95 | 2 | 26 | 1 | 4 | 1×1×2 | 16×16×16 | 0 | 1e-12 | Pass |
| GaAs · SOC | 22.518 | 7.139 | 3.154× | 945.02 | 324.16 | 2 | 26 | 1 | 4 | 3×3×3 | 24×24×24 | 1.8e-11 | 5e-12 | Pass |
| BCC Fe | 23.430 | 8.288 | 2.827× | 896.55 | 389.21 | 1 | 22 | 1 | 4 | 5×5×5 | 27×27×27 | 6e-12 | 1e-12 | Pass |

1 warm-up and 3 measured pairs.

| System | MPI × OMP | SCF samples per pair | RSS change | Max Δσ (Ha/Bohr³) | Max ΔM (μB) | Max site ΔM (μB) | Timing |
| --- | ---: | --- | ---: | ---: | ---: | ---: | --- |
| Methane | 1 × 4 | 13/13, 13/13, 13/13 | -58.50% | — | 0 | 0 | faster |
| Cdia | 1 × 4 | 11/11, 11/11, 11/11 | -62.01% | 0 | 0 | 0 | faster |
| GaAs · SOC | 1 × 4 | 15/15, 15/15, 15/15 | -65.70% | — | 0 | 0 | faster |
| BCC Fe | 1 × 4 | 19/19, 19/19, 19/19 | -56.59% | — | 0 | 0 | faster |

Median seconds, reference → development. Stage maxima can overlap.

| System | MPI × OMP | DFT / SCF sample | DFT | Diagonalization | Hamiltonian | Density FFT | Poisson | Force | Stress |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Methane | 1 × 4 | 0.078 → 0.064 | 1.009 → 0.836 | 0.055 → 0.054 | 0.276 → 0.347 | 0.000 → 0.000 | 0.179 → 0.190 | 0.018 → 0.018 | — → — |
| Cdia | 1 × 4 | 2.103 → 0.433 | 23.137 → 4.763 | 0.115 → 0.035 | 0.210 → 0.099 | 0.016 → 0.016 | 0.001 → 0.001 | 9.287 → 1.594 | — → 0.439 |
| GaAs · SOC | 1 × 4 | 1.273 → 0.353 | 19.098 → 5.294 | 4.044 → 0.788 | 1.972 → 0.789 | 0.025 → 0.025 | 0.005 → 0.005 | 6.954 → 2.292 | — → — |
| BCC Fe | 1 × 4 | 1.092 → 0.323 | 20.749 → 6.135 | 7.404 → 1.063 | 5.576 → 2.294 | 0.032 → 0.030 | 0.011 → 0.011 | 2.099 → 0.683 | — → — |

2 sockets, 64 physical cores, 125.5 GiB · C and Fortran Intel LLVM 2023.1.0 · Intel MPI 2021.9.0 · OpenMP libiomp5 2023.1.0 · ScaLAPACK MKL 2023.1.0 · MKL 2023.1.0 · ELPA 2018.05.001 · [Environment](benchmarks/environments/b0293cf2bdee5f70811badda92accba92a4194e7bf39519b216d4d64bbf067da.json)

**large v1 · subset** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [98b08aa](https://github.com/cohsh/OpenMX-GitHub/commit/98b08aaa1fc26d05e63687f25a5decba9cd6670b) · 2026-12-28 · [Record](benchmarks/history/2026-12-28-large-ebb88d9593b0.json)

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Si · DC-LNO | 255.561 | 84.109 | 3.038× | 1320.52 | 1296.64 | 8 | 104 | 1 | 8 | 1×1×1 | 56×56×56 | 2.59e-08 | 3.23e-09 | Pass |

1 warm-up and 3 measured pairs.

| System | MPI × OMP | SCF samples per pair | RSS change | Max Δσ (Ha/Bohr³) | Max ΔM (μB) | Max site ΔM (μB) | Timing |
| --- | ---: | --- | ---: | ---: | ---: | ---: | --- |
| Si · DC-LNO | 1 × 8 | 17/18, 17/18, 17/18 | -1.81% | — | 0 | 0 | faster |

Median seconds, reference → development. Stage maxima can overlap.

| System | MPI × OMP | DFT / SCF sample | DFT | Diagonalization | Hamiltonian | Density FFT | Poisson | Force |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Si · DC-LNO | 1 × 8 | 14.848 → 4.522 | 252.414 → 81.389 | 237.589 → 73.472 | 4.884 → 3.397 | 0.152 → 0.144 | 0.083 → 0.086 | 3.165 → 0.803 |

## Reproduction and scope

Use the [fixed suite protocol](docs/benchmarks.md), the [v1](benchmarks/v1.json) and [v2](benchmarks/v2.json) catalogs and the [numerical checks](openmx4.0/tests/README.md). SCF convergence, parameter convergence and physical accuracy are distinct. Agreement of two builds alone cannot establish the latter two.

[Measurement history](benchmarks/history/README.md)
