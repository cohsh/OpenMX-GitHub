# Latest Benchmark Results

CPU measurements for this unofficial fork of [OpenMX](https://www.openmx-square.org/). Tables marked as subsets cover only the cases and layouts shown. Speedup divides the reference median by the candidate median for the same case. Peak RSS is per process, using the largest rank peak for MPI. A positive RSS change means more memory. A dash marks missing or inapplicable data.

## Direct comparisons with upstream 4.0.1

### AMD EPYC 7763 64-Core Processor

2 sockets, 128 physical cores, 251.2 GiB · C and Fortran Intel LLVM 2022.2.1 · Intel MPI 2021.12 · OpenMP libiomp5 2022.2.1 · ScaLAPACK MKL 2024.1 · MKL 2024.1 · ELPA 2018.05.001 · [Environment](benchmarks/environments/120ecf46d5bed565c15dbe25379b62f9e035356137d75e0a8a2f22b0be80f12a.json)

**standard v1** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [c74e398](https://github.com/cohsh/OpenMX-GitHub/commit/c74e398767a9b2c52d72cda3fbf4380ec130bd0d) · 2026-12-29 · [Record](benchmarks/history/2026-12-29-standard-da0b2db32f2b.json)

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Methane | 3.234 | 2.332 | 1.387× | 499.59 | 193.02 | 5 | 8 | 1 | 4 | 1×1×1 | 64×64×64 | 1.76e-10 | 2e-11 | Pass |
| Cdia | 11.408 | 4.275 | 2.668× | 625.59 | 233.09 | 2 | 26 | 1 | 4 | 1×1×2 | 16×16×16 | 0 | 1e-12 | Pass |
| GaAs · SOC | 14.792 | 5.911 | 2.502× | 955.54 | 315.43 | 2 | 26 | 1 | 4 | 3×3×3 | 24×24×24 | 7.99e-12 | 8e-12 | Pass |
| BCC Fe | 19.622 | 7.221 | 2.717× | 904.54 | 384.47 | 1 | 22 | 1 | 4 | 5×5×5 | 27×27×27 | 3e-12 | 1e-12 | Pass |

<details>
<summary>SCF iterations, numerical checks and timings</summary>

1 warm-up and 3 measured pairs.

| System | MPI × OMP | SCF samples per pair | RSS change | Max Δσ (Ha/Bohr³) | Max ΔM (μB) | Max site ΔM (μB) | Timing |
| --- | ---: | --- | ---: | ---: | ---: | ---: | --- |
| Methane | 1 × 4 | 13/13, 13/14, 13/14 | -61.36% | — | 0 | 0 | faster |
| Cdia | 1 × 4 | 11/11, 11/11, 11/11 | -62.74% | 0 | 0 | 0 | faster |
| GaAs · SOC | 1 × 4 | 15/15, 15/15, 15/15 | -66.99% | — | 0 | 0 | faster |
| BCC Fe | 1 × 4 | 19/19, 19/19, 19/19 | -57.50% | — | 0 | 0 | faster |

Median seconds, reference → development. Stage maxima can overlap.

| System | MPI × OMP | DFT / SCF sample | DFT | Diagonalization | Hamiltonian | Density FFT | Poisson | Force | Stress |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Methane | 1 × 4 | 0.077 → 0.034 | 0.996 → 0.478 | 0.017 → 0.017 | 0.301 → 0.117 | 0.000 → 0.000 | 0.204 → 0.210 | 0.016 → 0.015 | — → — |
| Cdia | 1 × 4 | 0.891 → 0.264 | 9.802 → 2.900 | 0.084 → 0.030 | 0.175 → 0.090 | 0.017 → 0.017 | 0.001 → 0.001 | 2.507 → 0.529 | — → 0.370 |
| GaAs · SOC | 1 × 4 | 0.844 → 0.288 | 12.656 → 4.313 | 3.946 → 1.378 | 1.463 → 0.671 | 0.028 → 0.028 | 0.005 → 0.005 | 2.927 → 1.271 | — → — |
| BCC Fe | 1 × 4 | 0.922 → 0.288 | 17.512 → 5.467 | 6.554 → 1.578 | 4.416 → 1.839 | 0.032 → 0.031 | 0.009 → 0.009 | 1.914 → 0.438 | — → — |

</details>

2 sockets, 128 physical cores, 251.2 GiB · C and Fortran Intel LLVM 2022.2.1 · Intel MPI 2021.12 · OpenMP libiomp5 2022.2.1 · ScaLAPACK MKL 2024.1 · MKL 2024.1 · ELPA 2018.05.001 · Environments [120ecf46](benchmarks/environments/120ecf46d5bed565c15dbe25379b62f9e035356137d75e0a8a2f22b0be80f12a.json) · [92b64045](benchmarks/environments/92b64045038813dc826250e555800d0ad3ec57131e182a07ec8a161830878f4f.json)

**materials v3 · subset** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Development [c74e398](https://github.com/cohsh/OpenMX-GitHub/commit/c74e398767a9b2c52d72cda3fbf4380ec130bd0d) · 2026-12-29

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| [Al(111)](benchmarks/history/2026-12-29-materials-b6d13a96903c.json) | 57.819 | 28.401 | 2.036× | 1456.30 | 1154.58 | 5 | 70 | 1 | 4 | 1×4×4 | 729×25×25 | 6e-12 | 4e-12 | Pass |
| [Ag(111)](benchmarks/history/2026-12-29-materials-8e04e5c20457.json) | 57.554 | 28.092 | 2.049× | 1774.84 | 1281.82 | 5 | 70 | 1 | 4 | 1×4×4 | 735×27×27 | 5.49e-11 | 1.9e-11 | Pass |
| [Au(111)](benchmarks/history/2026-12-29-materials-ab7aa6b8cf59.json) | 52.657 | 24.752 | 2.127× | 1842.27 | 1297.02 | 5 | 70 | 1 | 4 | 1×4×4 | 735×27×27 | 3.96e-10 | 2e-12 | Pass |
| [Pd(111)](benchmarks/history/2026-12-29-materials-5a0ddd972873.json) | 68.045 | 30.027 | 2.266× | 1525.06 | 1227.75 | 5 | 70 | 1 | 4 | 1×4×4 | 700×25×25 | 3.7e-11 | 2.8e-11 | Pass |

<details>
<summary>SCF iterations, numerical checks and timings</summary>

1 warm-up and 3 measured pairs.

| System | MPI × OMP | SCF samples per pair | RSS change | Max Δσ (Ha/Bohr³) | Max ΔM (μB) | Max site ΔM (μB) | Timing |
| --- | ---: | --- | ---: | ---: | ---: | ---: | --- |
| Al(111) | 1 × 4 | 64/64, 64/64, 64/64 | -20.72% | — | 0 | 0 | faster |
| Ag(111) | 1 × 4 | 55/55, 55/55, 55/55 | -27.78% | — | 0 | 0 | faster |
| Au(111) | 1 × 4 | 51/51, 51/51, 51/51 | -29.60% | — | 0 | 0 | faster |
| Pd(111) | 1 × 4 | 59/57, 59/59, 59/59 | -19.50% | — | 0 | 0 | faster |

Median seconds, reference → development. Stage maxima can overlap.

| System | MPI × OMP | DFT / SCF sample | DFT | Diagonalization | Hamiltonian | Density FFT | Poisson | Force |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Al(111) | 1 × 4 | 0.848 → 0.398 | 54.273 → 25.492 | 7.968 → 1.746 | 18.829 → 9.665 | 0.615 → 0.564 | 0.727 → 0.713 | 3.924 → 1.001 |
| Ag(111) | 1 × 4 | 0.975 → 0.457 | 53.615 → 25.139 | 6.704 → 1.292 | 19.665 → 10.470 | 0.652 → 0.608 | 0.755 → 0.734 | 4.084 → 1.064 |
| Au(111) | 1 × 4 | 0.953 → 0.428 | 48.594 → 21.823 | 6.138 → 1.216 | 16.431 → 8.707 | 0.609 → 0.562 | 0.693 → 0.683 | 4.200 → 1.098 |
| Pd(111) | 1 × 4 | 1.089 → 0.463 | 64.232 → 27.198 | 9.504 → 1.569 | 21.099 → 10.865 | 0.499 → 0.455 | 0.617 → 0.607 | 6.974 → 1.825 |

</details>

## Reproduction and scope

Use the [fixed suite protocol](docs/benchmarks.md), the [v1](benchmarks/v1.json), [v2](benchmarks/v2.json) and [v3](benchmarks/v3.json) catalogs and the [numerical checks](openmx4.0/tests/README.md). SCF convergence, parameter convergence and physical accuracy are distinct. Agreement of two builds alone cannot establish the latter two.

[Measurement history](benchmarks/history/README.md)
