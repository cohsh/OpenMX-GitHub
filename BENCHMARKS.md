# Latest Benchmark Results

CPU measurements for this unofficial fork of [OpenMX](https://www.openmx-square.org/). Tables marked as subsets cover only the cases and layouts shown. Speedup divides the reference median by the candidate median for the same case. Peak RSS is per process, using the largest rank peak for MPI. A positive RSS change means more memory. A dash marks missing or inapplicable data.

## Direct comparisons with upstream 4.0.1

### Intel(R) Xeon(R) Gold 6338 CPU @ 2.00GHz

2 sockets, 64 physical cores, 125.5 GiB · C and Fortran Intel LLVM 2023.1.0 · Intel MPI 2021.9.0 · OpenMP libiomp5 2023.1.0 · ScaLAPACK MKL 2023.1.0 · MKL 2023.1.0 · ELPA 2018.05.001 · [Environment](benchmarks/environments/b0293cf2bdee5f70811badda92accba92a4194e7bf39519b216d4d64bbf067da.json)

**standard v1** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [2f7773a](https://github.com/cohsh/OpenMX-GitHub/commit/2f7773a623631fc81e5deda9449f1e0c94657403) · 2026-12-28 · [Record](benchmarks/history/2026-12-28-standard-ca0ea764db1c.json)

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Methane | 4.561 | 4.579 | 0.996× | 490.23 | 490.08 | 5 | 8 | 1 | 4 | 1×1×1 | 64×64×64 | 3.88e-10 | 4.3e-11 | Pass, mixed timing |
| Cdia | 25.274 | 11.252 | 2.246× | 624.45 | 616.77 | 2 | 26 | 1 | 4 | 1×1×2 | 16×16×16 | 0 | 1e-12 | Pass |
| GaAs · SOC | 22.502 | 12.096 | 1.860× | 943.11 | 945.41 | 2 | 26 | 1 | 4 | 3×3×3 | 24×24×24 | 5e-12 | 5e-12 | Pass |
| BCC Fe | 23.235 | 9.946 | 2.336× | 896.39 | 895.84 | 1 | 22 | 1 | 4 | 5×5×5 | 27×27×27 | 5e-12 | 1e-12 | Pass |

1 warm-up and 3 measured pairs.

| System | MPI × OMP | SCF samples per pair | RSS change | Max Δσ (Ha/Bohr³) | Max ΔM (μB) | Max site ΔM (μB) | Timing |
| --- | ---: | --- | ---: | ---: | ---: | ---: | --- |
| Methane | 1 × 4 | 13/13, 13/14, 13/13 | -0.03% | — | 0 | 0 | mixed order |
| Cdia | 1 × 4 | 11/11, 11/11, 11/11 | -1.23% | 0 | 0 | 0 | faster |
| GaAs · SOC | 1 × 4 | 15/15, 15/15, 15/15 | +0.24% | — | 0 | 0 | faster |
| BCC Fe | 1 × 4 | 19/19, 19/19, 19/19 | -0.06% | — | 0 | 0 | faster |

Median seconds, reference → development. Stage maxima can overlap.

| System | MPI × OMP | DFT / SCF sample | DFT | Diagonalization | Hamiltonian | Density FFT | Poisson | Force | Stress |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Methane | 1 × 4 | 0.072 → 0.071 | 0.930 → 0.956 | 0.026 → 0.015 | 0.271 → 0.343 | 0.000 → 0.000 | 0.179 → 0.197 | 0.018 → 0.017 | — → — |
| Cdia | 1 × 4 | 2.100 → 0.825 | 23.102 → 9.079 | 0.092 → 0.050 | 0.211 → 0.104 | 0.016 → 0.016 | 0.001 → 0.001 | 9.282 → 3.188 | — → 1.019 |
| GaAs · SOC | 1 × 4 | 1.273 → 0.580 | 19.096 → 8.707 | 4.045 → 0.831 | 1.972 → 0.789 | 0.025 → 0.024 | 0.005 → 0.005 | 6.953 → 3.112 | — → — |
| BCC Fe | 1 × 4 | 1.083 → 0.383 | 20.569 → 7.275 | 7.319 → 1.064 | 5.554 → 2.257 | 0.032 → 0.032 | 0.011 → 0.011 | 2.095 → 0.672 | — → — |

## Reproduction and scope

Use the [fixed suite protocol](docs/benchmarks.md), the [v1](benchmarks/v1.json) and [v2](benchmarks/v2.json) catalogs and the [numerical checks](openmx4.0/tests/README.md). SCF convergence, parameter convergence and physical accuracy are distinct. Agreement of two builds alone cannot establish the latter two.

[Measurement history](benchmarks/history/README.md)
