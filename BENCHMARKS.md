# Latest Benchmark Results

CPU measurements for this unofficial fork of [OpenMX](https://www.openmx-square.org/). Tables marked as subsets cover only the cases and layouts shown. Speedup divides the reference median by the candidate median for the same case. Peak RSS is per process, using the largest rank peak for MPI. A positive RSS change means more memory. A dash marks missing or inapplicable data.

## Direct comparisons with upstream 4.0.1

### Intel(R) Xeon(R) Gold 6338 CPU @ 2.00GHz

2 sockets, 64 physical cores, 125.5 GiB · C and Fortran Intel LLVM 2023.1.0 · Intel MPI 2021.9.0 · OpenMP libiomp5 2023.1.0 · ScaLAPACK MKL 2023.1.0 · MKL 2023.1.0 · ELPA 2018.05.001 · [Environment](benchmarks/environments/b0293cf2bdee5f70811badda92accba92a4194e7bf39519b216d4d64bbf067da.json)

**standard v1** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [6b4bfab](https://github.com/cohsh/OpenMX-GitHub/commit/6b4bfab6acd083a393691df08aedaa93c124d32a) · 2026-12-28 · [Record](benchmarks/history/2026-12-28-standard-bce51f9e01f4.json)

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Methane | 4.581 | 4.640 | 0.987× | 490.21 | 490.38 | 5 | 8 | 1 | 4 | 1×1×1 | 64×64×64 | 4.21e-10 | 4.6e-11 | Pass, mixed timing |
| Cdia | 25.319 | 11.369 | 2.227× | 622.00 | 617.18 | 2 | 26 | 1 | 4 | 1×1×2 | 16×16×16 | 0 | 1e-12 | Pass |
| GaAs · SOC | 22.571 | 14.413 | 1.566× | 944.74 | 946.96 | 2 | 26 | 1 | 4 | 3×3×3 | 24×24×24 | 6e-12 | 6e-12 | Pass |
| BCC Fe | 23.269 | 17.249 | 1.349× | 896.51 | 897.32 | 1 | 22 | 1 | 4 | 5×5×5 | 27×27×27 | 8e-12 | 1e-12 | Pass |

1 warm-up and 3 measured pairs.

| System | MPI × OMP | SCF samples per pair | RSS change | Max Δσ (Ha/Bohr³) | Max ΔM (μB) | Max site ΔM (μB) | Timing |
| --- | ---: | --- | ---: | ---: | ---: | ---: | --- |
| Methane | 1 × 4 | 13/13, 13/14, 13/14 | +0.03% | — | 0 | 0 | mixed order |
| Cdia | 1 × 4 | 11/11, 11/11, 11/11 | -0.78% | 0 | 0 | 0 | faster |
| GaAs · SOC | 1 × 4 | 15/15, 15/15, 15/15 | +0.23% | — | 0 | 0 | faster |
| BCC Fe | 1 × 4 | 19/19, 19/19, 19/19 | +0.09% | — | 0 | 0 | faster |

Median seconds, reference → development. Stage maxima can overlap.

| System | MPI × OMP | DFT / SCF sample | DFT | Diagonalization | Hamiltonian | Density FFT | Poisson | Force | Stress |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Methane | 1 × 4 | 0.073 → 0.071 | 0.943 → 1.001 | 0.041 → 0.044 | 0.270 → 0.371 | 0.000 → 0.000 | 0.180 → 0.206 | 0.018 → 0.017 | — → — |
| Cdia | 1 × 4 | 2.103 → 0.836 | 23.135 → 9.197 | 0.110 → 0.066 | 0.213 → 0.162 | 0.016 → 0.016 | 0.001 → 0.001 | 9.285 → 3.182 | — → 1.003 |
| GaAs · SOC | 1 × 4 | 1.277 → 0.734 | 19.159 → 11.012 | 4.064 → 2.131 | 1.962 → 1.305 | 0.026 → 0.024 | 0.006 → 0.005 | 7.009 → 3.126 | — → — |
| BCC Fe | 1 × 4 | 1.084 → 0.767 | 20.603 → 14.574 | 7.338 → 4.858 | 5.569 → 3.882 | 0.032 → 0.032 | 0.011 → 0.011 | 2.093 → 0.668 | — → — |

## Reproduction and scope

Use the [fixed suite protocol](docs/benchmarks.md), the [v1](benchmarks/v1.json) and [v2](benchmarks/v2.json) catalogs and the [numerical checks](openmx4.0/tests/README.md). SCF convergence, parameter convergence and physical accuracy are distinct. Agreement of two builds alone cannot establish the latter two.

[Measurement history](benchmarks/history/README.md)
