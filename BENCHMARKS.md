# Latest Benchmark Results

CPU measurements for this unofficial fork of [OpenMX](https://www.openmx-square.org/). Tables marked as subsets cover only the cases and layouts shown. Speedup divides the reference median by the candidate median for the same case. Peak RSS is per process, using the largest rank peak for MPI. A positive RSS change means more memory. A dash marks missing or inapplicable data.

## Direct comparisons with upstream 4.0.1

### Intel(R) Xeon(R) Gold 6338 CPU @ 2.00GHz

2 sockets, 64 physical cores, 125.5 GiB · C and Fortran Intel LLVM 2023.1.0 · Intel MPI 2021.9.0 · OpenMP libiomp5 2023.1.0 · ScaLAPACK MKL 2023.1.0 · MKL 2023.1.0 · ELPA 2018.05.001 · [Environment](benchmarks/environments/b0293cf2bdee5f70811badda92accba92a4194e7bf39519b216d4d64bbf067da.json)

**standard v1** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [a598ec1](https://github.com/cohsh/OpenMX-GitHub/commit/a598ec1f7f94dc2731579bfecd5ab7f0c668bfc1) · 2026-12-28 · [Record](benchmarks/history/2026-12-28-standard-2b19f7875e49.json)

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Methane | 4.664 | 4.674 | 0.998× | 491.58 | 490.16 | 5 | 8 | 1 | 4 | 1×1×1 | 64×64×64 | 2.5e-11 | 3e-12 | Pass |
| Cdia | 25.367 | 11.310 | 2.243× | 624.81 | 614.98 | 2 | 26 | 1 | 4 | 1×1×2 | 16×16×16 | 0 | 1e-12 | Pass |
| GaAs · SOC | 22.750 | 12.189 | 1.867× | 944.53 | 945.34 | 2 | 26 | 1 | 4 | 3×3×3 | 24×24×24 | 1.9e-11 | 4e-12 | Pass |
| BCC Fe | 23.292 | 9.998 | 2.330× | 897.04 | 897.28 | 1 | 22 | 1 | 4 | 5×5×5 | 27×27×27 | 8e-12 | 1e-12 | Pass |

1 warm-up and 3 measured pairs.

| System | MPI × OMP | SCF samples per pair | RSS change | Max Δσ (Ha/Bohr³) | Max ΔM (μB) | Max site ΔM (μB) | Timing |
| --- | ---: | --- | ---: | ---: | ---: | ---: | --- |
| Methane | 1 × 4 | 13/13, 13/14, 13/13 | -0.29% | — | 0 | 0 | slower |
| Cdia | 1 × 4 | 11/11, 11/11, 11/11 | -1.57% | 0 | 0 | 0 | faster |
| GaAs · SOC | 1 × 4 | 15/15, 15/15, 15/15 | +0.09% | — | 0 | 0 | faster |
| BCC Fe | 1 × 4 | 19/19, 19/19, 19/19 | +0.03% | — | 0 | 0 | faster |

Median seconds, reference → development. Stage maxima can overlap.

| System | MPI × OMP | DFT / SCF sample | DFT | Diagonalization | Hamiltonian | Density FFT | Poisson | Force | Stress |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Methane | 1 × 4 | 0.074 → 0.075 | 0.960 → 1.050 | 0.014 → 0.058 | 0.277 → 0.345 | 0.000 → 0.000 | 0.178 → 0.196 | 0.018 → 0.018 | — → — |
| Cdia | 1 × 4 | 2.106 → 0.830 | 23.171 → 9.129 | 0.102 → 0.024 | 0.211 → 0.104 | 0.016 → 0.016 | 0.001 → 0.001 | 9.279 → 3.190 | — → 1.019 |
| GaAs · SOC | 1 × 4 | 1.289 → 0.586 | 19.331 → 8.786 | 4.055 → 0.813 | 1.968 → 0.790 | 0.026 → 0.024 | 0.005 → 0.005 | 7.118 → 3.121 | — → — |
| BCC Fe | 1 × 4 | 1.085 → 0.385 | 20.620 → 7.306 | 7.315 → 1.064 | 5.558 → 2.259 | 0.032 → 0.032 | 0.011 → 0.011 | 2.128 → 0.683 | — → — |

2 sockets, 64 physical cores, 125.5 GiB · C and Fortran Intel LLVM 2023.1.0 · Intel MPI 2021.9.0 · OpenMP libiomp5 2023.1.0 · ScaLAPACK MKL 2023.1.0 · MKL 2023.1.0 · ELPA 2018.05.001 · [Environment](benchmarks/environments/b0293cf2bdee5f70811badda92accba92a4194e7bf39519b216d4d64bbf067da.json)

**large v1 · subset** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [a598ec1](https://github.com/cohsh/OpenMX-GitHub/commit/a598ec1f7f94dc2731579bfecd5ab7f0c668bfc1) · 2026-12-28 · [Record](benchmarks/history/2026-12-28-large-53ec78a997ee.json)

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Si · DC-LNO | 246.973 | 79.664 | 3.100× | 1346.25 | 1364.62 | 8 | 104 | 1 | 8 | 1×1×1 | 56×56×56 | 4.87e-08 | 2.96e-09 | Pass |

1 warm-up and 3 measured pairs.

| System | MPI × OMP | SCF samples per pair | RSS change | Max Δσ (Ha/Bohr³) | Max ΔM (μB) | Max site ΔM (μB) | Timing |
| --- | ---: | --- | ---: | ---: | ---: | ---: | --- |
| Si · DC-LNO | 1 × 8 | 17/18, 17/18, 17/18 | +1.36% | — | 0 | 0 | faster |

Median seconds, reference → development. Stage maxima can overlap.

| System | MPI × OMP | DFT / SCF sample | DFT | Diagonalization | Hamiltonian | Density FFT | Poisson | Force |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Si · DC-LNO | 1 × 8 | 14.354 → 4.261 | 244.010 → 76.696 | 230.132 → 67.529 | 4.614 → 3.097 | 0.121 → 0.113 | 0.078 → 0.082 | 2.932 → 0.730 |

## Reproduction and scope

Use the [fixed suite protocol](docs/benchmarks.md), the [v1](benchmarks/v1.json) and [v2](benchmarks/v2.json) catalogs and the [numerical checks](openmx4.0/tests/README.md). SCF convergence, parameter convergence and physical accuracy are distinct. Agreement of two builds alone cannot establish the latter two.

[Measurement history](benchmarks/history/README.md)
