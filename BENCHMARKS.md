# Latest Benchmark Results

CPU measurements for this unofficial fork of [OpenMX](https://www.openmx-square.org/). Tables marked as subsets cover only the cases and layouts shown. Speedup divides the reference median by the candidate median for the same case. Peak RSS is per process, using the largest rank peak for MPI. A positive RSS change means more memory. A dash marks missing or inapplicable data.

## Direct comparisons with upstream 4.0.1

### Intel(R) Xeon(R) Gold 6338 CPU @ 2.00GHz

2 sockets, 64 physical cores, 125.5 GiB · C and Fortran Intel LLVM 2023.1.0 · Intel MPI 2021.9.0 · OpenMP libiomp5 2023.1.0 · ScaLAPACK MKL 2023.1.0 · MKL 2023.1.0 · ELPA 2018.05.001 · [Environment](benchmarks/environments/b0293cf2bdee5f70811badda92accba92a4194e7bf39519b216d4d64bbf067da.json)

**standard v1** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [33870e4](https://github.com/cohsh/OpenMX-GitHub/commit/33870e42220b5c3b6dbcbbb919d8fe30ce69193a) · 2026-12-28 · [Record](benchmarks/history/2026-12-28-standard-84e042d31fff.json)

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Methane | 4.594 | 3.501 | 1.312× | 489.61 | 490.02 | 5 | 8 | 1 | 4 | 1×1×1 | 64×64×64 | 5.8e-11 | 7e-12 | Pass |
| Cdia | 25.335 | 8.590 | 2.949× | 622.98 | 618.48 | 2 | 26 | 1 | 4 | 1×1×2 | 16×16×16 | 0 | 1e-12 | Pass |
| GaAs · SOC | 22.728 | 9.233 | 2.462× | 943.09 | 946.90 | 2 | 26 | 1 | 4 | 3×3×3 | 24×24×24 | 2.4e-11 | 4e-12 | Pass |
| BCC Fe | 23.322 | 9.305 | 2.506× | 894.78 | 896.37 | 1 | 22 | 1 | 4 | 5×5×5 | 27×27×27 | 6.99e-12 | 1e-12 | Pass |

1 warm-up and 3 measured pairs.

| System | MPI × OMP | SCF samples per pair | RSS change | Max Δσ (Ha/Bohr³) | Max ΔM (μB) | Max site ΔM (μB) | Timing |
| --- | ---: | --- | ---: | ---: | ---: | ---: | --- |
| Methane | 1 × 4 | 13/13, 17/13, 13/13 | +0.09% | — | 0 | 0 | faster |
| Cdia | 1 × 4 | 11/11, 11/11, 11/11 | -0.72% | 0 | 0 | 0 | faster |
| GaAs · SOC | 1 × 4 | 15/15, 15/15, 15/15 | +0.40% | — | 0 | 0 | faster |
| BCC Fe | 1 × 4 | 19/19, 19/19, 19/19 | +0.18% | — | 0 | 0 | faster |

Median seconds, reference → development. Stage maxima can overlap.

| System | MPI × OMP | DFT / SCF sample | DFT | Diagonalization | Hamiltonian | Density FFT | Poisson | Force | Stress |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Methane | 1 × 4 | 0.073 → 0.079 | 0.957 → 1.032 | 0.024 → 0.031 | 0.277 → 0.371 | 0.000 → 0.000 | 0.178 → 0.197 | 0.018 → 0.020 | — → — |
| Cdia | 1 × 4 | 2.103 → 0.637 | 23.137 → 7.003 | 0.109 → 0.043 | 0.211 → 0.105 | 0.016 → 0.016 | 0.001 → 0.001 | 9.287 → 1.588 | — → 1.006 |
| GaAs · SOC | 1 × 4 | 1.287 → 0.492 | 19.310 → 7.382 | 4.026 → 0.830 | 1.967 → 0.789 | 0.025 → 0.024 | 0.005 → 0.005 | 7.120 → 2.309 | — → — |
| BCC Fe | 1 × 4 | 1.087 → 0.377 | 20.653 → 7.171 | 7.319 → 1.057 | 5.566 → 2.259 | 0.032 → 0.032 | 0.011 → 0.011 | 2.142 → 0.690 | — → — |

## Reproduction and scope

Use the [fixed suite protocol](docs/benchmarks.md), the [v1](benchmarks/v1.json) and [v2](benchmarks/v2.json) catalogs and the [numerical checks](openmx4.0/tests/README.md). SCF convergence, parameter convergence and physical accuracy are distinct. Agreement of two builds alone cannot establish the latter two.

[Measurement history](benchmarks/history/README.md)
