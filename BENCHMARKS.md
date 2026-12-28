# Latest Benchmark Results

CPU measurements for this unofficial fork of [OpenMX](https://www.openmx-square.org/). Tables marked as subsets cover only the cases and layouts shown. Speedup divides the reference median by the candidate median for the same case. Peak RSS is per process, using the largest rank peak for MPI. A positive RSS change means more memory. A dash marks missing or inapplicable data.

## Direct comparisons with upstream 4.0.1

### Intel(R) Xeon(R) Gold 6338 CPU @ 2.00GHz

2 sockets, 64 physical cores, 125.5 GiB · C and Fortran Intel LLVM 2023.1.0 · Intel MPI 2021.9.0 · OpenMP libiomp5 2023.1.0 · ScaLAPACK MKL 2023.1.0 · MKL 2023.1.0 · ELPA 2018.05.001 · [Environment](benchmarks/environments/b0293cf2bdee5f70811badda92accba92a4194e7bf39519b216d4d64bbf067da.json)

**standard v1** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [05690d7](https://github.com/cohsh/OpenMX-GitHub/commit/05690d7660ef3226c45328e1dbc8267210da27c4) · 2026-12-28 · [Record](benchmarks/history/2026-12-28-standard-80f67d12f97c.json)

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Methane | 4.687 | 3.312 | 1.415× | 489.20 | 201.61 | 5 | 8 | 1 | 4 | 1×1×1 | 64×64×64 | 3e-11 | 4e-12 | Pass |
| Cdia | 25.378 | 6.393 | 3.969× | 624.72 | 233.39 | 2 | 26 | 1 | 4 | 1×1×2 | 16×16×16 | 0 | 1e-12 | Pass |
| GaAs · SOC | 22.808 | 7.152 | 3.189× | 944.92 | 321.75 | 2 | 26 | 1 | 4 | 3×3×3 | 24×24×24 | 1.7e-11 | 5e-12 | Pass |
| BCC Fe | 23.458 | 8.274 | 2.835× | 894.98 | 390.99 | 1 | 22 | 1 | 4 | 5×5×5 | 27×27×27 | 3e-12 | 1e-12 | Pass |

1 warm-up and 3 measured pairs.

| System | MPI × OMP | SCF samples per pair | RSS change | Max Δσ (Ha/Bohr³) | Max ΔM (μB) | Max site ΔM (μB) | Timing |
| --- | ---: | --- | ---: | ---: | ---: | ---: | --- |
| Methane | 1 × 4 | 13/13, 13/14, 14/13 | -58.79% | — | 0 | 0 | faster |
| Cdia | 1 × 4 | 11/11, 11/11, 11/11 | -62.64% | 0 | 0 | 0 | faster |
| GaAs · SOC | 1 × 4 | 15/15, 15/15, 15/15 | -65.95% | — | 0 | 0 | faster |
| BCC Fe | 1 × 4 | 19/19, 19/19, 19/19 | -56.31% | — | 0 | 0 | faster |

Median seconds, reference → development. Stage maxima can overlap.

| System | MPI × OMP | DFT / SCF sample | DFT | Diagonalization | Hamiltonian | Density FFT | Poisson | Force | Stress |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Methane | 1 × 4 | 0.074 → 0.060 | 1.003 → 0.797 | 0.020 → 0.020 | 0.278 → 0.346 | 0.000 → 0.000 | 0.179 → 0.192 | 0.019 → 0.018 | — → — |
| Cdia | 1 × 4 | 2.108 → 0.436 | 23.189 → 4.795 | 0.097 → 0.041 | 0.211 → 0.105 | 0.016 → 0.016 | 0.001 → 0.001 | 9.289 → 1.593 | — → 0.443 |
| GaAs · SOC | 1 × 4 | 1.292 → 0.352 | 19.385 → 5.286 | 4.033 → 0.779 | 1.967 → 0.793 | 0.026 → 0.024 | 0.006 → 0.005 | 7.131 → 2.303 | — → — |
| BCC Fe | 1 × 4 | 1.094 → 0.323 | 20.787 → 6.144 | 7.312 → 1.064 | 5.559 → 2.286 | 0.032 → 0.030 | 0.011 → 0.011 | 2.258 → 0.720 | — → — |

2 sockets, 64 physical cores, 125.5 GiB · C and Fortran Intel LLVM 2023.1.0 · Intel MPI 2021.9.0 · OpenMP libiomp5 2023.1.0 · ScaLAPACK MKL 2023.1.0 · MKL 2023.1.0 · ELPA 2018.05.001 · [Environment](benchmarks/environments/b0293cf2bdee5f70811badda92accba92a4194e7bf39519b216d4d64bbf067da.json)

**large v1 · subset** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [05690d7](https://github.com/cohsh/OpenMX-GitHub/commit/05690d7660ef3226c45328e1dbc8267210da27c4) · 2026-12-28 · [Record](benchmarks/history/2026-12-28-large-90192116002f.json)

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Methane · EF | 17.586 | 15.163 | 1.160× | 1192.95 | 254.48 | 5 | 16 | 1 | 8 | 1×1×1 | 70×63×70 | 2.46e-08 | 4.05e-08 | Pass |

1 warm-up and 3 measured pairs.

| System | MPI × OMP | SCF samples per pair | RSS change | Max Δσ (Ha/Bohr³) | Max ΔM (μB) | Max site ΔM (μB) | Timing |
| --- | ---: | --- | ---: | ---: | ---: | ---: | --- |
| Methane · EF | 1 × 8 | 138/138, 138/138, 138/138 | -78.67% | — | 0 | 0 | faster |

Median seconds, reference → development. Stage maxima can overlap.

| System | MPI × OMP | DFT / SCF sample | DFT | Diagonalization | Hamiltonian | Density FFT | Poisson | Force |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Methane · EF | 1 × 8 | 0.104 → 0.090 | 14.313 → 12.459 | 0.251 → 0.223 | 5.103 → 5.970 | 0.000 → 0.000 | 2.336 → 2.294 | 0.448 → 0.337 |

## Reproduction and scope

Use the [fixed suite protocol](docs/benchmarks.md), the [v1](benchmarks/v1.json) and [v2](benchmarks/v2.json) catalogs and the [numerical checks](openmx4.0/tests/README.md). SCF convergence, parameter convergence and physical accuracy are distinct. Agreement of two builds alone cannot establish the latter two.

[Measurement history](benchmarks/history/README.md)
