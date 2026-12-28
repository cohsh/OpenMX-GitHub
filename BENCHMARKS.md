# Latest Benchmark Results

CPU measurements for this unofficial fork of [OpenMX](https://www.openmx-square.org/). Tables marked as subsets cover only the cases and layouts shown. Speedup divides the reference median by the candidate median for the same case. Peak RSS is per process, using the largest rank peak for MPI. A positive RSS change means more memory. A dash marks missing or inapplicable data.

## Direct comparisons with upstream 4.0.1

### Intel(R) Xeon(R) Gold 6338 CPU @ 2.00GHz

2 sockets, 64 physical cores, 125.5 GiB · C and Fortran Intel LLVM 2023.1.0 · Intel MPI 2021.9.0 · OpenMP libiomp5 2023.1.0 · ScaLAPACK MKL 2023.1.0 · MKL 2023.1.0 · ELPA 2018.05.001 · [Environment](benchmarks/environments/b0293cf2bdee5f70811badda92accba92a4194e7bf39519b216d4d64bbf067da.json)

**standard v1** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [16b2bba](https://github.com/cohsh/OpenMX-GitHub/commit/16b2bbaae5e0aa9bd59b9c0db9e0fee6365c076a) · 2026-12-28 · [Record](benchmarks/history/2026-12-28-standard-10f7f7d62699.json)

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Methane | 4.625 | 3.448 | 1.341× | 493.42 | 486.46 | 5 | 8 | 1 | 4 | 1×1×1 | 64×64×64 | 3.8e-11 | 5e-12 | Pass |
| Cdia | 25.367 | 10.186 | 2.490× | 622.98 | 616.49 | 2 | 26 | 1 | 4 | 1×1×2 | 16×16×16 | 0 | 1e-12 | Pass |
| GaAs · SOC | 22.815 | 10.099 | 2.259× | 944.71 | 943.17 | 2 | 26 | 1 | 4 | 3×3×3 | 24×24×24 | 1.1e-11 | 3e-12 | Pass |
| BCC Fe | 23.354 | 9.296 | 2.512× | 895.17 | 895.65 | 1 | 22 | 1 | 4 | 5×5×5 | 27×27×27 | 2e-12 | 1e-12 | Pass |

1 warm-up and 3 measured pairs.

| System | MPI × OMP | SCF samples per pair | RSS change | Max Δσ (Ha/Bohr³) | Max ΔM (μB) | Max site ΔM (μB) | Timing |
| --- | ---: | --- | ---: | ---: | ---: | ---: | --- |
| Methane | 1 × 4 | 14/13, 13/14, 15/13 | -1.41% | — | 0 | 0 | faster |
| Cdia | 1 × 4 | 11/11, 11/11, 11/11 | -1.04% | 0 | 0 | 0 | faster |
| GaAs · SOC | 1 × 4 | 15/15, 15/15, 15/15 | -0.16% | — | 0 | 0 | faster |
| BCC Fe | 1 × 4 | 19/19, 19/19, 19/19 | +0.05% | — | 0 | 0 | faster |

Median seconds, reference → development. Stage maxima can overlap.

| System | MPI × OMP | DFT / SCF sample | DFT | Diagonalization | Hamiltonian | Density FFT | Poisson | Force | Stress |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Methane | 1 × 4 | 0.071 → 0.075 | 0.988 → 0.983 | 0.014 → 0.015 | 0.293 → 0.352 | 0.000 → 0.000 | 0.191 → 0.196 | 0.018 → 0.018 | — → — |
| Cdia | 1 × 4 | 2.107 → 0.781 | 23.182 → 8.590 | 0.109 → 0.033 | 0.214 → 0.105 | 0.016 → 0.017 | 0.001 → 0.001 | 9.287 → 3.181 | — → 1.009 |
| GaAs · SOC | 1 × 4 | 1.293 → 0.549 | 19.400 → 8.237 | 4.030 → 0.818 | 1.978 → 0.793 | 0.026 → 0.024 | 0.006 → 0.005 | 7.145 → 3.172 | — → — |
| BCC Fe | 1 × 4 | 1.088 → 0.378 | 20.680 → 7.176 | 7.312 → 1.064 | 5.565 → 2.268 | 0.033 → 0.032 | 0.011 → 0.012 | 2.138 → 0.688 | — → — |

## Reproduction and scope

Use the [fixed suite protocol](docs/benchmarks.md), the [v1](benchmarks/v1.json) and [v2](benchmarks/v2.json) catalogs and the [numerical checks](openmx4.0/tests/README.md). SCF convergence, parameter convergence and physical accuracy are distinct. Agreement of two builds alone cannot establish the latter two.

[Measurement history](benchmarks/history/README.md)
