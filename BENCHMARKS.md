# Latest Benchmark Results

Measurements for this unofficial fork of [OpenMX](https://www.openmx-square.org/). Tables marked as subsets cover only the cases and layouts shown. Speedup divides the reference median by the candidate median for the same case. Peak RSS is per process, using the largest rank peak for MPI. A positive RSS change means more memory. A dash marks missing or inapplicable data.

## Direct comparisons with upstream 4.0.1

### Intel(R) Xeon(R) CPU Max 9480

2 sockets, 112 physical cores, 124.8 GiB · C Intel LLVM 2023.2.0 · Fortran unknown unknown · MPI unknown · OpenMP libiomp5 unknown · ScaLAPACK MKL unknown · MKL unknown · ELPA 2018.05.001 · [Environment](benchmarks/environments/464159eb3edeeb7e91ec8de8690ebddd911e23a62db68f7421db0f5c1131d4c3.json)

**standard v1** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Fork [5689faa](https://github.com/cohsh/OpenMX-GitHub/commit/5689faa28c828e2d99b300ffc6e2cf10bbae9c38) · 2027-01-01 · [Record](benchmarks/history/2027-01-01-standard-945ad3f25861.json)

| System | Upstream (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Methane | 5.699 | 3.023 | 1.885× | 532.38 | 224.89 | 5 | 8 | 1 | 4 | 1×1×1 | 64×64×64 | 4.55e-10 | 9.9e-11 | Pass |
| Cdia | 29.853 | 5.521 | 5.408× | 659.39 | 259.49 | 2 | 26 | 1 | 4 | 1×1×2 | 16×16×16 | 0 | 1e-12 | Pass |
| GaAs · SOC | 25.683 | 5.501 | 4.669× | 986.48 | 331.49 | 2 | 26 | 1 | 4 | 3×3×3 | 24×24×24 | 6e-12 | 8e-12 | Pass |
| BCC Fe | 25.913 | 5.577 | 4.647× | 937.90 | 404.44 | 1 | 22 | 1 | 4 | 5×5×5 | 27×27×27 | 6e-12 | 1e-12 | Pass |

<details>
<summary>SCF iterations, numerical checks and timings</summary>

1 warm-up and 3 measured pairs.

| System | MPI × OMP | SCF samples per pair | RSS change | Max Δσ (Ha/Bohr³) | Max ΔM (μB) | Max site ΔM (μB) | Timing |
| --- | ---: | --- | ---: | ---: | ---: | ---: | --- |
| Methane | 1 × 4 | 13/13, 13/13, 13/13 | -57.76% | — | 0 | 0 | faster |
| Cdia | 1 × 4 | 11/11, 11/11, 11/11 | -60.65% | 0 | 0 | 0 | faster |
| GaAs · SOC | 1 × 4 | 15/15, 15/15, 15/15 | -66.40% | — | 0 | 0 | faster |
| BCC Fe | 1 × 4 | 19/19, 19/19, 19/19 | -56.88% | — | 0 | 0 | faster |

Median seconds, reference → development. Stage maxima can overlap.

| System | MPI × OMP | DFT / SCF sample | DFT | Diagonalization | Hamiltonian | Density FFT | Poisson | Force | Stress |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Methane | 1 × 4 | 0.069 → 0.028 | 0.900 → 0.362 | 0.018 → 0.017 | 0.269 → 0.097 | 0.000 → 0.000 | 0.177 → 0.119 | 0.018 → 0.016 | — → — |
| Cdia | 1 × 4 | 2.409 → 0.270 | 26.497 → 2.971 | 0.113 → 0.028 | 0.230 → 0.035 | 0.007 → 0.006 | 0.001 → 0.001 | 11.263 → 0.337 | — → 0.409 |
| GaAs · SOC | 1 × 4 | 1.393 → 0.189 | 20.901 → 2.831 | 4.759 → 0.473 | 1.845 → 0.278 | 0.017 → 0.017 | 0.006 → 0.005 | 7.805 → 1.291 | — → — |
| BCC Fe | 1 × 4 | 1.153 → 0.143 | 21.907 → 2.711 | 8.300 → 0.670 | 6.059 → 0.651 | 0.024 → 0.019 | 0.011 → 0.010 | 1.793 → 0.390 | — → — |

</details>

### AMD EPYC 7763 64-Core Processor

2 sockets, 128 physical cores, 251.2 GiB · C and Fortran Intel LLVM 2022.2.1 · Intel MPI 2021.12 · OpenMP libiomp5 2022.2.1 · ScaLAPACK MKL 2024.1 · MKL 2024.1 · ELPA 2018.05.001 · [Environment](benchmarks/environments/01ccb9d062687767acecd4cb0e07cdb04c9ca8a041912d417e1b54525c5029fd.json)

**standard v1 · Previous build (current version unmeasured)** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Fork [cca5cd1](https://github.com/cohsh/OpenMX-GitHub/commit/cca5cd1a554ca73617ba19f4ded865afb98065c8) · 2026-12-30 · [Record](benchmarks/history/2026-12-30-standard-1e4474665cec.json)

| System | Upstream (s) | Earlier build (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Methane | 3.269 | 2.258 | 1.448× | 499.55 | 193.00 | 5 | 8 | 1 | 4 | 1×1×1 | 64×64×64 | 2.1e-11 | 3e-12 | Pass |
| Cdia | 11.476 | 4.302 | 2.668× | 625.61 | 232.35 | 2 | 26 | 1 | 4 | 1×1×2 | 16×16×16 | 0 | 1e-12 | Pass |
| GaAs · SOC | 14.679 | 5.807 | 2.528× | 955.11 | 315.53 | 2 | 26 | 1 | 4 | 3×3×3 | 24×24×24 | 3e-11 | 7e-12 | Pass |
| BCC Fe | 20.173 | 7.079 | 2.850× | 904.68 | 384.55 | 1 | 22 | 1 | 4 | 5×5×5 | 27×27×27 | 4.01e-12 | 1e-12 | Pass |

<details>
<summary>SCF iterations, numerical checks and timings</summary>

1 warm-up and 3 measured pairs.

| System | MPI × OMP | SCF samples per pair | RSS change | Max Δσ (Ha/Bohr³) | Max ΔM (μB) | Max site ΔM (μB) | Timing |
| --- | ---: | --- | ---: | ---: | ---: | ---: | --- |
| Methane | 1 × 4 | 13/14, 16/13, 13/14 | -61.36% | — | 0 | 0 | faster |
| Cdia | 1 × 4 | 11/11, 11/11, 11/11 | -62.86% | 0 | 0 | 0 | faster |
| GaAs · SOC | 1 × 4 | 15/15, 15/15, 15/15 | -66.96% | — | 0 | 0 | faster |
| BCC Fe | 1 × 4 | 19/19, 19/19, 19/19 | -57.49% | — | 0 | 0 | faster |

Median seconds, reference → development. Stage maxima can overlap.

| System | MPI × OMP | DFT / SCF sample | DFT | Diagonalization | Hamiltonian | Density FFT | Poisson | Force | Stress |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Methane | 1 × 4 | 0.076 → 0.027 | 1.000 → 0.372 | 0.018 → 0.019 | 0.296 → 0.093 | 0.000 → 0.000 | 0.209 → 0.136 | 0.016 → 0.014 | — → — |
| Cdia | 1 × 4 | 0.895 → 0.265 | 9.844 → 2.912 | 0.087 → 0.032 | 0.172 → 0.078 | 0.018 → 0.018 | 0.001 → 0.001 | 2.506 → 0.531 | — → 0.367 |
| GaAs · SOC | 1 × 4 | 0.836 → 0.280 | 12.535 → 4.207 | 3.718 → 1.377 | 1.515 → 0.570 | 0.029 → 0.028 | 0.005 → 0.005 | 2.921 → 1.265 | — → — |
| BCC Fe | 1 × 4 | 0.943 → 0.278 | 17.925 → 5.291 | 6.832 → 1.667 | 4.546 → 1.578 | 0.032 → 0.031 | 0.010 → 0.009 | 1.927 → 0.429 | — → — |

</details>

2 sockets, 128 physical cores, 251.2 GiB · C and Fortran Intel LLVM 2022.2.1 · Intel MPI 2021.12 · OpenMP libiomp5 2022.2.1 · ScaLAPACK MKL 2024.1 · MKL 2024.1 · ELPA 2018.05.001 · [Environment](benchmarks/environments/01ccb9d062687767acecd4cb0e07cdb04c9ca8a041912d417e1b54525c5029fd.json)

**large v1 · subset · Previous build (current version unmeasured)** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Fork [cca5cd1](https://github.com/cohsh/OpenMX-GitHub/commit/cca5cd1a554ca73617ba19f4ded865afb98065c8) · 2026-12-30 · [Record](benchmarks/history/2026-12-30-large-45e18006d5c5.json)

| System | Upstream (s) | Earlier build (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| C · DC | 300.666 | 99.335 | 3.027× | 6293.01 | 4306.13 | 216 | 864 | 1 | 8 | 1×1×1 | 70×70×70 | 7.05e-12 | 1.2e-11 | Pass |

<details>
<summary>SCF iterations, numerical checks and timings</summary>

1 warm-up and 3 measured pairs.

| System | MPI × OMP | SCF samples per pair | RSS change | Max Δσ (Ha/Bohr³) | Max ΔM (μB) | Max site ΔM (μB) | Timing |
| --- | ---: | --- | ---: | ---: | ---: | ---: | --- |
| C · DC | 1 × 8 | 21/21, 21/21, 21/21 | -31.57% | — | 0 | 0 | faster |

Median seconds, reference → development. Stage maxima can overlap.

| System | MPI × OMP | DFT / SCF sample | DFT | Diagonalization | Hamiltonian | Density FFT | Poisson | Force |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| C · DC | 1 × 8 | 14.007 → 4.554 | 294.137 → 95.634 | 225.600 → 70.039 | 3.288 → 2.339 | 0.000 → 0.000 | 0.332 → 0.322 | 12.378 → 9.115 |

</details>

2 sockets, 128 physical cores, 251.2 GiB · C and Fortran Intel LLVM 2022.2.1 · Intel MPI 2021.12 · OpenMP libiomp5 2022.2.1 · ScaLAPACK MKL 2024.1 · MKL 2024.1 · ELPA 2018.05.001 · [Environment](benchmarks/environments/120ecf46d5bed565c15dbe25379b62f9e035356137d75e0a8a2f22b0be80f12a.json)

**large v1 · subset · Previous build (current version unmeasured)** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Fork [e8f66cf](https://github.com/cohsh/OpenMX-GitHub/commit/e8f66cf88e85c345b758bae44a3f0026abc0028f) · 2026-12-30 · [Record](benchmarks/history/2026-12-30-large-ebaf66252503.json)

| System | Upstream (s) | Earlier build (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Methane · EF | 14.244 | 6.882 | 2.070× | 1215.88 | 247.13 | 5 | 16 | 1 | 8 | 1×1×1 | 70×63×70 | 3.1e-08 | 5.9e-08 | Pass |

<details>
<summary>SCF iterations, numerical checks and timings</summary>

1 warm-up and 3 measured pairs.

| System | MPI × OMP | SCF samples per pair | RSS change | Max Δσ (Ha/Bohr³) | Max ΔM (μB) | Max site ΔM (μB) | Timing |
| --- | ---: | --- | ---: | ---: | ---: | ---: | --- |
| Methane · EF | 1 × 8 | 138/138, 138/138, 138/138 | -79.67% | — | 0 | 0 | faster |

Median seconds, reference → development. Stage maxima can overlap.

| System | MPI × OMP | DFT / SCF sample | DFT | Diagonalization | Hamiltonian | Density FFT | Poisson | Force |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Methane · EF | 1 × 8 | 0.083 → 0.033 | 11.443 → 4.620 | 0.157 → 0.140 | 4.540 → 1.139 | 0.000 → 0.000 | 1.795 → 1.698 | 0.346 → 0.251 |

</details>

2 sockets, 128 physical cores, 251.2 GiB · C and Fortran Intel LLVM 2022.2.1 · Intel MPI 2021.12 · OpenMP libiomp5 2022.2.1 · ScaLAPACK MKL 2024.1 · MKL 2024.1 · ELPA 2018.05.001 · [Environment](benchmarks/environments/92b64045038813dc826250e555800d0ad3ec57131e182a07ec8a161830878f4f.json)

**large v1 · subset · Previous build (current version unmeasured)** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Fork [bb15482](https://github.com/cohsh/OpenMX-GitHub/commit/bb1548241050de96ad84c5fd148b23c53bed2060) · 2026-12-30 · [Record](benchmarks/history/2026-12-30-large-4c23436b7822.json)

| System | Upstream (s) | Earlier build (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Si · DC-LNO | 355.412 | 92.607 | 3.838× | 1318.54 | 1299.96 | 8 | 104 | 1 | 8 | 1×1×1 | 56×56×56 | 3.57e-08 | 3.93e-09 | Pass |

<details>
<summary>SCF iterations, numerical checks and timings</summary>

1 warm-up and 3 measured pairs.

| System | MPI × OMP | SCF samples per pair | RSS change | Max Δσ (Ha/Bohr³) | Max ΔM (μB) | Max site ΔM (μB) | Timing |
| --- | ---: | --- | ---: | ---: | ---: | ---: | --- |
| Si · DC-LNO | 1 × 8 | 17/18, 17/18, 17/18 | -1.41% | — | 0 | 0 | faster |

Median seconds, reference → development. Stage maxima can overlap.

| System | MPI × OMP | DFT / SCF sample | DFT | Diagonalization | Hamiltonian | Density FFT | Poisson | Force |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Si · DC-LNO | 1 × 8 | 20.674 → 4.967 | 351.450 → 89.402 | 339.065 → 83.563 | 4.084 → 2.529 | 0.074 → 0.071 | 0.070 → 0.071 | 2.612 → 0.685 |

</details>

2 sockets, 128 physical cores, 251.2 GiB · C and Fortran Intel LLVM 2022.2.1 · Intel MPI 2021.12 · OpenMP libiomp5 2022.2.1 · ScaLAPACK MKL 2024.1 · MKL 2024.1 · ELPA 2018.05.001 · [Environment](benchmarks/environments/120ecf46d5bed565c15dbe25379b62f9e035356137d75e0a8a2f22b0be80f12a.json)

**materials v3 · subset · Previous build (current version unmeasured)** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Fork [7984a3c](https://github.com/cohsh/OpenMX-GitHub/commit/7984a3c3ceb89a959026a2aa5ad1a92ee980dbbc) · 2026-12-29 · [Record](benchmarks/history/2026-12-29-materials-857060ea1604.json)

| System | Upstream (s) | Earlier build (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| V(C₆H₆) chain | 63.457 | 28.958 | 2.191× | 2794.61 | 2399.24 | 13 | 151 | 1 | 4 | 1×1×7 | 162×162×32 | 1.2e-11 | 3e-12 | Pass |

<details>
<summary>SCF iterations, numerical checks and timings</summary>

1 warm-up and 3 measured pairs.

| System | MPI × OMP | SCF samples per pair | RSS change | Max Δσ (Ha/Bohr³) | Max ΔM (μB) | Max site ΔM (μB) | Timing |
| --- | ---: | --- | ---: | ---: | ---: | ---: | --- |
| V(C₆H₆) chain | 1 × 4 | 36/36, 36/36, 36/36 | -14.15% | — | 0 | 0 | faster |

Median seconds, reference → development. Stage maxima can overlap.

| System | MPI × OMP | DFT / SCF sample | DFT | Diagonalization | Hamiltonian | Density FFT | Poisson | Force |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| V(C₆H₆) chain | 1 × 4 | 1.582 → 0.659 | 56.967 → 23.730 | 11.500 → 2.714 | 14.532 → 7.355 | 1.123 → 1.004 | 0.707 → 0.667 | 3.646 → 0.870 |

</details>

2 sockets, 128 physical cores, 251.2 GiB · C and Fortran Intel LLVM 2022.2.1 · Intel MPI 2021.12 · OpenMP libiomp5 2022.2.1 · ScaLAPACK MKL 2024.1 · MKL 2024.1 · ELPA 2018.05.001 · Environments [120ecf46](benchmarks/environments/120ecf46d5bed565c15dbe25379b62f9e035356137d75e0a8a2f22b0be80f12a.json) · [92b64045](benchmarks/environments/92b64045038813dc826250e555800d0ad3ec57131e182a07ec8a161830878f4f.json)

**materials v3 · subset · Previous build (current version unmeasured)** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Fork [c74e398](https://github.com/cohsh/OpenMX-GitHub/commit/c74e398767a9b2c52d72cda3fbf4380ec130bd0d) · 2026-12-29

| System | Upstream (s) | Earlier build (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| [Ca · fcc](benchmarks/history/2026-12-29-materials-b2181d2ec176.json) | 23.640 | 8.134 | 2.906× | 1152.05 | 693.01 | 1 | 23 | 1 | 4 | 6×6×6 | 36×36×36 | 0 | 0 | Pass |
| [Cu · fcc](benchmarks/history/2026-12-29-materials-a71c303256b2.json) | 38.053 | 7.979 | 4.769× | 1016.48 | 381.95 | 1 | 34 | 1 | 4 | 6×6×6 | 20×20×20 | 1.99e-12 | 0 | Pass |
| [FePt](benchmarks/history/2026-12-29-materials-e370ae6a84d1.json) | 88.739 | 26.662 | 3.328× | 1354.54 | 802.15 | 4 | 64 | 1 | 4 | 4×4×4 | 32×32×32 | 4.84e-10 | 1.3e-11 | Pass |
| [NaCl](benchmarks/history/2026-12-29-materials-d66b05d6a5fd.json) | 10.862 | 3.830 | 2.836× | 942.93 | 301.92 | 2 | 21 | 1 | 4 | 4×4×4 | 24×24×24 | 0 | 0 | Pass |
| [CoO · U](benchmarks/history/2026-12-29-materials-da6466ce65e0.json) | 57.037 | 17.670 | 3.228× | 1217.74 | 768.89 | 4 | 76 | 1 | 4 | 3×3×3 | 28×28×28 | 2.66e-09 | 1.5e-09 | Pass |
| [FeO · U](benchmarks/history/2026-12-29-materials-84915ae98113.json) | 87.726 | 27.754 | 3.161× | 1423.48 | 765.09 | 4 | 76 | 1 | 4 | 3×3×3 | 28×28×28 | 5e-12 | 9e-12 | Pass |
| [NiO · U](benchmarks/history/2026-12-29-materials-f5149e06f64b.json) | 51.301 | 13.518 | 3.795× | 923.71 | 444.11 | 4 | 76 | 1 | 4 | 3×3×3 | 18×18×18 | 1.02e-12 | 9e-12 | Pass |
| [Al(111)](benchmarks/history/2026-12-29-materials-b6d13a96903c.json) | 57.819 | 28.401 | 2.036× | 1456.30 | 1154.58 | 5 | 70 | 1 | 4 | 1×4×4 | 729×25×25 | 6e-12 | 4e-12 | Pass |
| [Ag(111)](benchmarks/history/2026-12-29-materials-8e04e5c20457.json) | 57.554 | 28.092 | 2.049× | 1774.84 | 1281.82 | 5 | 70 | 1 | 4 | 1×4×4 | 735×27×27 | 5.49e-11 | 1.9e-11 | Pass |
| [Au(111)](benchmarks/history/2026-12-29-materials-ab7aa6b8cf59.json) | 52.657 | 24.752 | 2.127× | 1842.27 | 1297.02 | 5 | 70 | 1 | 4 | 1×4×4 | 735×27×27 | 3.96e-10 | 2e-12 | Pass |
| [Pd(111)](benchmarks/history/2026-12-29-materials-5a0ddd972873.json) | 68.045 | 30.027 | 2.266× | 1525.06 | 1227.75 | 5 | 70 | 1 | 4 | 1×4×4 | 700×25×25 | 3.7e-11 | 2.8e-11 | Pass |

<details>
<summary>SCF iterations, numerical checks and timings</summary>

1 warm-up and 3 measured pairs.

| System | MPI × OMP | SCF samples per pair | RSS change | Max Δσ (Ha/Bohr³) | Max ΔM (μB) | Max site ΔM (μB) | Timing |
| --- | ---: | --- | ---: | ---: | ---: | ---: | --- |
| Ca · fcc | 1 × 4 | 12/12, 12/12, 12/12 | -39.85% | — | 0 | 0 | faster |
| Cu · fcc | 1 × 4 | 15/15, 15/15, 15/15 | -62.42% | — | 0 | 0 | faster |
| FePt | 1 × 4 | 24/25, 26/25, 24/24 | -40.78% | — | 1e-09 | 2e-09 | faster |
| NaCl | 1 × 4 | 20/20, 20/20, 20/20 | -67.98% | — | 0 | 0 | faster |
| CoO · U | 1 × 4 | 35/41, 39/42, 39/35 | -36.86% | — | 0 | 2e-09 | faster |
| FeO · U | 1 × 4 | 66/64, 64/64, 66/66 | -46.25% | — | 0 | 0 | faster |
| NiO · U | 1 × 4 | 45/45, 45/45, 45/45 | -51.92% | — | 0 | 0 | faster |
| Al(111) | 1 × 4 | 64/64, 64/64, 64/64 | -20.72% | — | 0 | 0 | faster |
| Ag(111) | 1 × 4 | 55/55, 55/55, 55/55 | -27.78% | — | 0 | 0 | faster |
| Au(111) | 1 × 4 | 51/51, 51/51, 51/51 | -29.60% | — | 0 | 0 | faster |
| Pd(111) | 1 × 4 | 59/57, 59/59, 59/59 | -19.50% | — | 0 | 0 | faster |

Median seconds, reference → development. Stage maxima can overlap.

| System | MPI × OMP | DFT / SCF sample | DFT | Diagonalization | Hamiltonian | Density FFT | Poisson | Force |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Ca · fcc | 1 × 4 | 1.747 → 0.525 | 20.964 → 6.299 | 3.732 → 0.909 | 4.943 → 2.530 | 0.030 → 0.028 | 0.014 → 0.013 | 5.600 → 0.886 |
| Cu · fcc | 1 × 4 | 2.407 → 0.426 | 36.110 → 6.390 | 13.391 → 2.606 | 1.621 → 0.779 | 0.020 → 0.020 | 0.003 → 0.003 | 11.295 → 1.481 |
| FePt | 1 × 4 | 3.538 → 0.987 | 85.495 → 24.515 | 33.667 → 4.787 | 15.611 → 8.481 | 0.043 → 0.041 | 0.020 → 0.020 | 13.989 → 3.260 |
| NaCl | 1 × 4 | 0.422 → 0.108 | 8.445 → 2.168 | 1.302 → 0.329 | 0.751 → 0.438 | 0.023 → 0.022 | 0.007 → 0.006 | 2.000 → 0.413 |
| CoO · U | 1 × 4 | 1.400 → 0.383 | 54.508 → 15.712 | 23.142 → 3.514 | 6.870 → 3.471 | 0.000 → 0.000 | 0.055 → 0.053 | 9.532 → 2.394 |
| FeO · U | 1 × 4 | 1.291 → 0.399 | 85.149 → 25.793 | 39.310 → 6.085 | 10.936 → 5.071 | 0.000 → 0.000 | 0.081 → 0.073 | 9.678 → 2.466 |
| NiO · U | 1 × 4 | 1.092 → 0.261 | 49.121 → 11.731 | 26.926 → 3.924 | 2.407 → 1.107 | 0.000 → 0.000 | 0.030 → 0.030 | 8.767 → 2.337 |
| Al(111) | 1 × 4 | 0.848 → 0.398 | 54.273 → 25.492 | 7.968 → 1.746 | 18.829 → 9.665 | 0.615 → 0.564 | 0.727 → 0.713 | 3.924 → 1.001 |
| Ag(111) | 1 × 4 | 0.975 → 0.457 | 53.615 → 25.139 | 6.704 → 1.292 | 19.665 → 10.470 | 0.652 → 0.608 | 0.755 → 0.734 | 4.084 → 1.064 |
| Au(111) | 1 × 4 | 0.953 → 0.428 | 48.594 → 21.823 | 6.138 → 1.216 | 16.431 → 8.707 | 0.609 → 0.562 | 0.693 → 0.683 | 4.200 → 1.098 |
| Pd(111) | 1 × 4 | 1.089 → 0.463 | 64.232 → 27.198 | 9.504 → 1.569 | 21.099 → 10.865 | 0.499 → 0.455 | 0.617 → 0.607 | 6.974 → 1.825 |

</details>

2 sockets, 128 physical cores, 251.2 GiB · C and Fortran Intel LLVM 2022.2.1 · Intel MPI 2021.12 · OpenMP libiomp5 2022.2.1 · ScaLAPACK MKL 2024.1 · MKL 2024.1 · ELPA 2018.05.001 · Environments [01ccb9d0](benchmarks/environments/01ccb9d062687767acecd4cb0e07cdb04c9ca8a041912d417e1b54525c5029fd.json) · [120ecf46](benchmarks/environments/120ecf46d5bed565c15dbe25379b62f9e035356137d75e0a8a2f22b0be80f12a.json) · [8e8d9e7d](benchmarks/environments/8e8d9e7d8e71c37fb2c88aeca379c67d56ab932db362bbd3e3ff0b71b91b5d17.json) · [92b64045](benchmarks/environments/92b64045038813dc826250e555800d0ad3ec57131e182a07ec8a161830878f4f.json) · [de2d4460](benchmarks/environments/de2d4460d943ef6774d9cc5f3afe5aec89729e675c4cf658e84a12a45493937e.json)

**materials v3 · subset · Previous build (current version unmeasured)** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Fork [eef9e8d](https://github.com/cohsh/OpenMX-GitHub/commit/eef9e8d72e58f730045ddfaa880f45353d7fc39b) · 2026-12-29

| System | Upstream (s) | Earlier build (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| [Co · hcp](benchmarks/history/2026-12-29-materials-34d93a55ad20.json) | 96.959 | 38.304 | 2.531× | 1108.14 | 749.22 | 2 | 36 | 1 | 4 | 5×5×3 | 32×32×60 | 1.09e-10 | 6.9e-11 | Pass |
| [Ni · fcc](benchmarks/history/2026-12-29-materials-df9585e26adc.json) | 222.348 | 83.439 | 2.665× | 1596.78 | 1259.91 | 4 | 72 | 1 | 4 | 4×4×4 | 54×54×54 | 1.61e-10 | 4.7e-11 | Pass |
| [Mn · fcc, spin off](benchmarks/history/2026-12-29-materials-2aa48f99a895.json) | 64.970 | 23.339 | 2.784× | 1602.64 | 1122.54 | 1 | 34 | 1 | 4 | 6×6×6 | 36×36×36 | 3e-12 | 1e-12 | Pass |
| [ScN](benchmarks/history/2026-12-29-materials-bbae49ac9586.json) | 42.613 | 14.650 | 2.909× | 1079.08 | 704.27 | 2 | 27 | 1 | 4 | 4×4×4 | 28×28×28 | 9.95e-13 | 2e-12 | Pass |
| [TiN](benchmarks/history/2026-12-29-materials-271f035454af.json) | 22.437 | 7.307 | 3.070× | 855.06 | 465.84 | 2 | 27 | 1 | 4 | 4×4×4 | 27×27×27 | 3.91e-10 | 3e-12 | Pass |
| [VN](benchmarks/history/2026-12-29-materials-2b61ec677498.json) | 17.048 | 5.571 | 3.060× | 715.61 | 360.02 | 2 | 27 | 1 | 4 | 4×4×4 | 25×25×25 | 5.77e-10 | 1e-12 | Pass |
| [Bi(111) · SOC](benchmarks/history/2026-12-29-materials-bb29fe969a38.json) | 39.639 | 17.714 | 2.238× | 1509.77 | 1009.08 | 2 | 44 | 1 | 4 | 5×5×1 | 40×40×210 | 9.95e-13 | 6e-12 | Pass · [rejected run (mismatch)](benchmarks/history/2026-12-29-materials-17ddd094c289.json) |
| [Bi₂Se₃ · SOC](benchmarks/history/2026-12-29-materials-b3a26c872d34.json) | 183.511 | 80.193 | 2.288× | 2108.39 | 1478.57 | 5 | 109 | 1 | 4 | 3×3×3 | 48×48×48 | 4e-11 | 5.44e-10 | Pass |
| [CuGaS₂ · SOC](benchmarks/history/2026-12-29-materials-3fdc93340a3d.json) | — | — | — | — | — | 8 | 188 | 1 | 4 | 2×2×2 | — | — | — | incomplete |
| [MnO](benchmarks/history/2026-12-29-materials-9a87c09a09fe.json) | — | — | — | — | — | 4 | 28 | 1 | 4 | 3×3×3 | — | — | — | mismatch |
| [MoS₂](benchmarks/history/2026-12-29-materials-61e3900e9e06.json) | 15.692 | 6.572 | 2.388× | 771.94 | 422.85 | 3 | 31 | 1 | 4 | 5×5×1 | 24×24×840 | 9.95e-13 | 0 | Pass |
| [TiO₂](benchmarks/history/2026-12-29-materials-9aaccc557de7.json) | 20.494 | 9.097 | 2.253× | 1034.65 | 649.78 | 6 | 46 | 1 | 4 | 3×3×3 | 50×50×32 | 5.7e-11 | 4.25e-10 | Pass |
| [V₂O₅](benchmarks/history/2026-12-29-materials-d11fa84fda37.json) | 59.862 | 24.634 | 2.430× | 1441.40 | 1146.12 | 14 | 182 | 1 | 4 | 2×4×2 | 128×40×50 | 5.64e-10 | 1.91e-10 | Pass |
| [VO₂ · rutile](benchmarks/history/2026-12-29-materials-5504b4e2eac0.json) | 54.278 | 18.712 | 2.901× | 1230.34 | 754.95 | 6 | 104 | 1 | 4 | 3×3×3 | 48×48×30 | 9.95e-13 | 0 | Pass |
| [CaVO₃](benchmarks/history/2026-12-29-materials-0d9db52d6b59.json) | 53.387 | 17.997 | 2.966× | 1454.90 | 883.77 | 5 | 77 | 1 | 4 | 3×3×3 | 36×36×36 | 1.99e-12 | 1.1e-11 | Pass |
| [SrVO₃](benchmarks/history/2026-12-29-materials-73b0faab932c.json) | 93.969 | 38.901 | 2.416× | 1594.66 | 1062.27 | 5 | 70 | 1 | 4 | 3×3×3 | 40×40×40 | 1.48e-10 | 1.5e-11 | Pass · [rejected run (mismatch)](benchmarks/history/2026-12-29-materials-77d02242f215.json) |
| [Si₇C](benchmarks/history/2026-12-29-materials-9ce70dcef8fe.json) | 30.585 | 10.227 | 2.991× | 937.32 | 583.48 | 8 | 104 | 1 | 4 | 3×3×3 | 42×42×42 | 0 | 2e-12 | Pass |
| [Al on Si(111)](benchmarks/history/2026-12-29-materials-acf69c47c807.json) | 26.786 | 10.705 | 2.502× | 859.53 | 615.54 | 10 | 130 | 1 | 4 | 1×3×3 | 256×25×25 | 3.43e-10 | 1.9e-11 | Pass |
| [Graphene · buckled](benchmarks/history/2026-12-29-materials-72c6fafe7b1d.json) | 4.378 | 2.539 | 1.724× | 496.00 | 172.94 | 2 | 16 | 1 | 4 | 7×7×1 | 16×16×75 | 9e-11 | 4.45e-10 | Pass · [rejected run (mismatch)](benchmarks/history/2026-12-29-materials-3a188bb6338e.json) |

<details>
<summary>SCF iterations, numerical checks and timings</summary>

Planned sampling of 1 warm-up and 3 measured pairs.

| System | MPI × OMP | SCF samples per pair | RSS change | Max Δσ (Ha/Bohr³) | Max ΔM (μB) | Max site ΔM (μB) | Timing |
| --- | ---: | --- | ---: | ---: | ---: | ---: | --- |
| Co · hcp | 1 × 4 | 54/54, 57/54, 58/59 | -32.39% | — | 0 | 2.5e-08 | faster |
| Ni · fcc | 1 × 4 | 49/49, 53/55, 55/51 | -21.10% | — | 0 | 5.2e-08 | faster |
| Mn · fcc, spin off | 1 × 4 | 16/16, 16/16, 16/16 | -29.96% | — | 0 | 0 | faster |
| ScN | 1 × 4 | 23/23, 23/23, 23/23 | -34.73% | — | 0 | 0 | faster |
| TiN | 1 × 4 | 22/22, 22/22, 22/22 | -45.52% | — | 0 | 0 | faster |
| VN | 1 × 4 | 24/24, 24/24, 24/24 | -49.69% | — | 0 | 0 | faster |
| Bi(111) · SOC | 1 × 4 | 21/21, 21/21, 21/21 | -33.16% | — | 0 | 0 | faster |
| Bi₂Se₃ · SOC | 1 × 4 | 25/27, 27/28, 25/27 | -29.87% | — | 0 | 3.49e-10 | faster |
| CuGaS₂ · SOC | 1 × 4 | — | — | — | — | — | incomplete |
| MnO | 1 × 4 | — | — | — | — | — | mismatch |
| MoS₂ | 1 × 4 | 68/39, 69/39, 63/41 | -45.22% | — | 0 | 0 | faster |
| TiO₂ | 1 × 4 | 23/23, 23/23, 23/28 | -37.20% | — | 0 | 0 | faster |
| V₂O₅ | 1 × 4 | 31/36, 31/35, 31/32 | -20.49% | — | 0 | 0 | faster |
| VO₂ · rutile | 1 × 4 | 31/31, 31/31, 31/31 | -38.64% | — | 0 | 0 | faster |
| CaVO₃ | 1 × 4 | 19/19, 19/19, 19/19 | -39.26% | — | 0 | 0 | faster |
| SrVO₃ | 1 × 4 | 50/51, 51/52, 52/51 | -33.39% | — | 0 | 0 | faster |
| Si₇C | 1 × 4 | 25/25, 25/25, 25/25 | -37.75% | — | 0 | 0 | faster |
| Al on Si(111) | 1 × 4 | 31/31, 31/31, 31/31 | -28.39% | — | 0 | 0 | faster |
| Graphene · buckled | 1 × 4 | 17/17, 17/17, 17/17 | -65.13% | — | 0 | 0 | faster |

Median seconds, reference → development. Stage maxima can overlap.

| System | MPI × OMP | DFT / SCF sample | DFT | Diagonalization | Hamiltonian | Density FFT | Poisson | Force |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Co · hcp | 1 × 4 | 1.640 → 0.671 | 94.248 → 36.238 | 24.144 → 5.293 | 31.822 → 16.767 | 0.000 → 0.000 | 0.187 → 0.182 | 6.877 → 1.196 |
| Ni · fcc | 1 × 4 | 4.118 → 1.582 | 218.202 → 80.510 | 67.279 → 10.160 | 66.813 → 37.251 | 0.000 → 0.000 | 0.343 → 0.323 | 14.667 → 2.631 |
| Mn · fcc, spin off | 1 × 4 | 3.872 → 1.331 | 61.949 → 21.302 | 21.055 → 4.079 | 15.189 → 7.827 | 0.032 → 0.031 | 0.018 → 0.018 | 9.586 → 2.158 |
| ScN | 1 × 4 | 1.694 → 0.542 | 38.956 → 12.472 | 4.203 → 1.034 | 7.435 → 4.143 | 0.027 → 0.026 | 0.012 → 0.012 | 11.639 → 2.427 |
| TiN | 1 × 4 | 0.904 → 0.253 | 19.883 → 5.573 | 3.025 → 0.681 | 2.931 → 1.565 | 0.027 → 0.026 | 0.011 → 0.012 | 5.994 → 1.162 |
| VN | 1 × 4 | 0.618 → 0.164 | 14.842 → 3.938 | 3.210 → 0.666 | 1.859 → 0.969 | 0.025 → 0.024 | 0.009 → 0.009 | 4.041 → 0.752 |
| Bi(111) · SOC | 1 × 4 | 1.719 → 0.692 | 36.093 → 14.530 | 6.271 → 2.550 | 13.052 → 5.532 | 0.406 → 0.361 | 0.167 → 0.175 | 4.502 → 0.993 |
| Bi₂Se₃ · SOC | 1 × 4 | 7.174 → 2.863 | 179.675 → 77.669 | 71.492 → 28.334 | 36.166 → 21.136 | 0.160 → 0.155 | 0.070 → 0.076 | 27.328 → 10.407 |
| CuGaS₂ · SOC | 1 × 4 | — → — | — → — | — → — | — → — | — → — | — → — | — → — |
| MnO | 1 × 4 | — → — | — → — | — → — | — → — | — → — | — → — | — → — |
| MoS₂ | 1 × 4 | 0.189 → 0.103 | 12.595 → 4.051 | 1.869 → 0.283 | 3.160 → 1.171 | 0.000 → 0.000 | 1.494 → 0.878 | 0.988 → 0.275 |
| TiO₂ | 1 × 4 | 0.753 → 0.299 | 17.308 → 7.119 | 1.880 → 0.396 | 4.049 → 2.419 | 0.051 → 0.048 | 0.044 → 0.044 | 3.043 → 0.963 |
| V₂O₅ | 1 × 4 | 1.812 → 0.628 | 56.174 → 22.102 | 26.706 → 6.423 | 10.518 → 6.634 | 0.198 → 0.285 | 0.223 → 0.262 | 3.959 → 1.151 |
| VO₂ · rutile | 1 × 4 | 1.622 → 0.496 | 50.280 → 15.377 | 15.907 → 2.499 | 7.958 → 4.242 | 0.056 → 0.052 | 0.054 → 0.055 | 9.388 → 2.682 |
| CaVO₃ | 1 × 4 | 2.575 → 0.823 | 48.925 → 15.631 | 6.714 → 1.100 | 7.586 → 4.198 | 0.035 → 0.034 | 0.022 → 0.022 | 16.201 → 3.692 |
| SrVO₃ | 1 × 4 | 1.733 → 0.710 | 88.403 → 36.188 | 14.650 → 2.751 | 30.389 → 15.979 | 0.074 → 0.068 | 0.073 → 0.076 | 12.786 → 3.442 |
| Si₇C | 1 × 4 | 1.111 → 0.331 | 27.785 → 8.281 | 10.277 → 1.740 | 4.085 → 2.243 | 0.052 → 0.048 | 0.044 → 0.044 | 4.094 → 1.084 |
| Al on Si(111) | 1 × 4 | 0.770 → 0.280 | 23.857 → 8.691 | 6.154 → 1.116 | 5.357 → 2.968 | 0.144 → 0.146 | 0.137 → 0.144 | 2.515 → 0.742 |
| Graphene · buckled | 1 × 4 | 0.163 → 0.063 | 2.769 → 1.067 | 1.299 → 0.562 | 0.255 → 0.166 | 0.035 → 0.033 | 0.008 → 0.008 | 0.179 → 0.041 |

</details>

### GPU · NVIDIA GH200

1 socket, 72 physical cores, 212.9 GiB · Host Neoverse V2, GPU count 1, VRAM 97871 MiB · C GCC 12.4.0 · Fortran GNU Fortran 12.4.0 · Open MPI 4.1.6 · OpenMP libgomp unknown · OpenBLAS 0.3.21 · FFTW unknown · ELPA 2018.05.001 · CUDA 12.6.77 · GPU driver NVIDIA 615.71.09 · cuBLAS 12.6.4 · cuSOLVER 11.7.1 · NVBLAS 12.6.4 · [Environment](benchmarks/environments/37d053c0c719fc7ed328769ab49702797cb79859ae486791af9380cfa3807f83.json)

Both builds link NVBLAS. The fork also uses CUDA grid kernels. Each record lists GPU DGEMM calls through NVBLAS for both builds. The ratio includes all solver changes. Peak RSS covers host memory only.

**standard v1 · subset · Previous build (current version unmeasured)** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Fork [d8eb202](https://github.com/cohsh/OpenMX-GitHub/commit/d8eb2020f2153b71c0c13d75bb6176fdc9cdaf70) · 2026-12-29

| System | Upstream + NVBLAS (s) | Earlier build + CUDA (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| [BCC Fe](benchmarks/history/2026-12-29-standard-ba9ddc1132da.json) | 16.751 | 3.521 | 4.757× | 1105.12 | 712.38 | 1 | 22 | 1 | 4 | 5×5×5 | 27×27×27 | 3.99e-12 | 0 | Pass |
| [GaAs · SOC](benchmarks/history/2026-12-29-standard-4d62c8f8d856.json) | 12.153 | 3.835 | 3.169× | 1261.00 | 648.38 | 2 | 26 | 1 | 4 | 3×3×3 | 24×24×24 | 1.2e-11 | 5e-12 | Pass |

<details>
<summary>SCF iterations, numerical checks and timings</summary>

1 warm-up and 3 measured pairs.

| System | MPI × OMP | SCF samples per pair | RSS change | Max Δσ (Ha/Bohr³) | Max ΔM (μB) | Max site ΔM (μB) | Timing |
| --- | ---: | --- | ---: | ---: | ---: | ---: | --- |
| BCC Fe | 1 × 4 | 19/19, 19/19, 19/19 | -35.54% | — | 0 | 0 | faster |
| GaAs · SOC | 1 × 4 | 15/15, 15/15, 15/15 | -48.58% | — | 0 | 0 | faster |

Median seconds, reference → development. Stage maxima can overlap.

| System | MPI × OMP | DFT / SCF sample | DFT | Diagonalization | Hamiltonian | Density FFT | Poisson | Force |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| BCC Fe | 1 × 4 | 0.796 → 0.118 | 15.125 → 2.250 | 5.297 → 0.981 | 5.120 → 0.242 | 0.014 → 0.013 | 0.008 → 0.008 | 1.235 → 0.359 |
| GaAs · SOC | 1 × 4 | 0.698 → 0.181 | 10.465 → 2.711 | 3.446 → 0.832 | 1.552 → 0.173 | 0.012 → 0.011 | 0.005 → 0.004 | 2.141 → 0.845 |

</details>

1 socket, 72 physical cores, 212.9 GiB · Host Neoverse V2, GPU count 1, VRAM 97871 MiB · C GCC 12.4.0 · Fortran GNU Fortran 12.4.0 · Open MPI 4.1.6 · OpenMP libgomp unknown · OpenBLAS 0.3.21 · FFTW unknown · ELPA 2018.05.001 · CUDA 12.6.77 · GPU driver NVIDIA 615.71.09 · cuBLAS 12.6.4 · cuSOLVER 11.7.1 · NVBLAS 12.6.4 · [Environment](benchmarks/environments/37d053c0c719fc7ed328769ab49702797cb79859ae486791af9380cfa3807f83.json)

Both builds link NVBLAS. The fork also uses cuSOLVER and CUDA grid kernels. Each record lists GPU DGEMM calls through NVBLAS for both builds. The ratio includes all solver changes. Peak RSS covers host memory only.

**large v1 · subset · Previous build (current version unmeasured)** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Fork [d8eb202](https://github.com/cohsh/OpenMX-GitHub/commit/d8eb2020f2153b71c0c13d75bb6176fdc9cdaf70) · 2026-12-29 · [Record](benchmarks/history/2026-12-29-large-875366f9d856.json)

| System | Upstream + NVBLAS (s) | Earlier build + CUDA (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Si · DC-LNO | 314.157 | 8.586 | 36.590× | 1769.38 | 1779.75 | 8 | 104 | 1 | 8 | 1×1×1 | 56×56×56 | 4.91e-08 | 3.35e-09 | Pass |

<details>
<summary>SCF iterations, numerical checks and timings</summary>

1 warm-up and 3 measured pairs.

| System | MPI × OMP | SCF samples per pair | RSS change | Max Δσ (Ha/Bohr³) | Max ΔM (μB) | Max site ΔM (μB) | Timing |
| --- | ---: | --- | ---: | ---: | ---: | ---: | --- |
| Si · DC-LNO | 1 × 8 | 17/18, 17/18, 17/18 | +0.59% | — | 0 | 0 | faster |

Median seconds, reference → development. Stage maxima can overlap.

| System | MPI × OMP | DFT / SCF sample | DFT | Diagonalization | Hamiltonian | Density FFT | Poisson | Force |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Si · DC-LNO | 1 × 8 | 18.361 → 0.406 | 312.142 → 7.301 | 301.928 → 5.790 | 4.147 → 0.394 | 0.056 → 0.053 | 0.058 → 0.060 | 1.961 → 0.484 |

</details>

### Intel(R) Xeon(R) Gold 6338 CPU @ 2.00GHz

2 sockets, 64 physical cores, 125.5 GiB · C and Fortran Intel LLVM 2023.1.0 · Intel MPI 2021.9.0 · OpenMP libiomp5 2023.1.0 · ScaLAPACK MKL 2023.1.0 · MKL 2023.1.0 · ELPA 2018.05.001 · [Environment](benchmarks/environments/b0293cf2bdee5f70811badda92accba92a4194e7bf39519b216d4d64bbf067da.json)

**standard v1 · Previous build (current version unmeasured)** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Fork [eef9e8d](https://github.com/cohsh/OpenMX-GitHub/commit/eef9e8d72e58f730045ddfaa880f45353d7fc39b) · 2026-12-29 · [Record](benchmarks/history/2026-12-29-standard-c490b1432158.json)

| System | Upstream (s) | Earlier build (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Methane | 4.734 | 3.283 | 1.442× | 489.81 | 201.37 | 5 | 8 | 1 | 4 | 1×1×1 | 64×64×64 | 1.7e-11 | 2e-12 | Pass |
| Cdia | 25.492 | 6.376 | 3.998× | 622.82 | 229.70 | 2 | 26 | 1 | 4 | 1×1×2 | 16×16×16 | 0 | 1e-12 | Pass |
| GaAs · SOC | 22.936 | 6.964 | 3.294× | 942.61 | 314.74 | 2 | 26 | 1 | 4 | 3×3×3 | 24×24×24 | 8.98e-12 | 4e-12 | Pass |
| BCC Fe | 23.785 | 7.905 | 3.009× | 894.59 | 389.98 | 1 | 22 | 1 | 4 | 5×5×5 | 27×27×27 | 3.99e-12 | 1e-12 | Pass |

<details>
<summary>SCF iterations, numerical checks and timings</summary>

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

</details>

2 sockets, 64 physical cores, 125.5 GiB · C and Fortran Intel LLVM 2023.1.0 · Intel MPI 2021.9.0 · OpenMP libiomp5 2023.1.0 · ScaLAPACK MKL 2023.1.0 · MKL 2023.1.0 · ELPA 2018.05.001 · [Environment](benchmarks/environments/b0293cf2bdee5f70811badda92accba92a4194e7bf39519b216d4d64bbf067da.json)

**large v1 · subset · Previous build (current version unmeasured)** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Fork [eef9e8d](https://github.com/cohsh/OpenMX-GitHub/commit/eef9e8d72e58f730045ddfaa880f45353d7fc39b) · 2026-12-29 · [Record](benchmarks/history/2026-12-29-large-154e0d445d31.json)

| System | Upstream (s) | Earlier build (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Si · DC-LNO | 248.109 | 73.887 | 3.358× | 1321.42 | 1303.28 | 8 | 104 | 1 | 8 | 1×1×1 | 56×56×56 | 4.07e-08 | 2.74e-09 | Pass |

<details>
<summary>SCF iterations, numerical checks and timings</summary>

1 warm-up and 3 measured pairs.

| System | MPI × OMP | SCF samples per pair | RSS change | Max Δσ (Ha/Bohr³) | Max ΔM (μB) | Max site ΔM (μB) | Timing |
| --- | ---: | --- | ---: | ---: | ---: | ---: | --- |
| Si · DC-LNO | 1 × 8 | 17/18, 17/18, 17/18 | -1.37% | — | 0 | 0 | faster |

Median seconds, reference → development. Stage maxima can overlap.

| System | MPI × OMP | DFT / SCF sample | DFT | Diagonalization | Hamiltonian | Density FFT | Poisson | Force |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Si · DC-LNO | 1 × 8 | 14.415 → 3.991 | 245.053 → 71.839 | 230.902 → 65.606 | 4.688 → 2.560 | 0.125 → 0.115 | 0.079 → 0.084 | 2.987 → 0.698 |

</details>

2 sockets, 64 physical cores, 125.5 GiB · C and Fortran Intel LLVM 2023.1.0 · Intel MPI 2021.9.0 · OpenMP libiomp5 2023.1.0 · ScaLAPACK MKL 2023.1.0 · MKL 2023.1.0 · ELPA 2018.05.001 · [Environment](benchmarks/environments/b0293cf2bdee5f70811badda92accba92a4194e7bf39519b216d4d64bbf067da.json)

**large v1 · subset · Previous build (current version unmeasured)** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Fork [05690d7](https://github.com/cohsh/OpenMX-GitHub/commit/05690d7660ef3226c45328e1dbc8267210da27c4) · 2026-12-28 · [Record](benchmarks/history/2026-12-28-large-90192116002f.json)

| System | Upstream (s) | Earlier build (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Methane · EF | 17.586 | 15.163 | 1.160× | 1192.95 | 254.48 | 5 | 16 | 1 | 8 | 1×1×1 | 70×63×70 | 2.46e-08 | 4.05e-08 | Pass |

<details>
<summary>SCF iterations, numerical checks and timings</summary>

1 warm-up and 3 measured pairs.

| System | MPI × OMP | SCF samples per pair | RSS change | Max Δσ (Ha/Bohr³) | Max ΔM (μB) | Max site ΔM (μB) | Timing |
| --- | ---: | --- | ---: | ---: | ---: | ---: | --- |
| Methane · EF | 1 × 8 | 138/138, 138/138, 138/138 | -78.67% | — | 0 | 0 | faster |

Median seconds, reference → development. Stage maxima can overlap.

| System | MPI × OMP | DFT / SCF sample | DFT | Diagonalization | Hamiltonian | Density FFT | Poisson | Force |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Methane · EF | 1 × 8 | 0.104 → 0.090 | 14.313 → 12.459 | 0.251 → 0.223 | 5.103 → 5.970 | 0.000 → 0.000 | 2.336 → 2.294 | 0.448 → 0.337 |

</details>

### Neoverse V2

1 socket, 72 physical cores, 212.9 GiB · C GCC 12.4.0 · Fortran GNU Fortran 12.4.0 · Open MPI 4.1.6 · OpenMP libgomp unknown · OpenBLAS 0.3.21 · FFTW unknown · ELPA 2018.05.001 · [Environment](benchmarks/environments/9d297d4cc727aa88da806e2ac574df2510e396721a428613801c0aea9f439f3b.json)

**large v1 · subset · Previous build (current version unmeasured)** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Fork [eef9e8d](https://github.com/cohsh/OpenMX-GitHub/commit/eef9e8d72e58f730045ddfaa880f45353d7fc39b) · 2026-12-29 · [Record](benchmarks/history/2026-12-29-large-27f42f2dac3c.json)

| System | Upstream (s) | Earlier build (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Si · DC-LNO | 363.719 | 97.675 | 3.724× | 1374.38 | 1331.38 | 8 | 104 | 1 | 8 | 1×1×1 | 56×56×56 | 4.09e-08 | 3.06e-09 | Pass |

<details>
<summary>SCF iterations, numerical checks and timings</summary>

1 warm-up and 3 measured pairs.

| System | MPI × OMP | SCF samples per pair | RSS change | Max Δσ (Ha/Bohr³) | Max ΔM (μB) | Max site ΔM (μB) | Timing |
| --- | ---: | --- | ---: | ---: | ---: | ---: | --- |
| Si · DC-LNO | 1 × 8 | 17/18, 17/18, 17/18 | -3.13% | — | 0 | 0 | faster |

Median seconds, reference → development. Stage maxima can overlap.

| System | MPI × OMP | DFT / SCF sample | DFT | Diagonalization | Hamiltonian | Density FFT | Poisson | Force |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Si · DC-LNO | 1 × 8 | 21.278 → 5.351 | 361.721 → 96.311 | 351.280 → 87.820 | 4.211 → 4.609 | 0.057 → 0.055 | 0.060 → 0.065 | 1.999 → 0.494 |

</details>

## Controlled series

<details>
<summary>System size, k-point sampling and parallel layouts</summary>

### Intel(R) Xeon(R) Gold 6338 CPU @ 2.00GHz

2 sockets, 64 physical cores, 125.5 GiB · C and Fortran Intel LLVM 2023.1.0 · Intel MPI 2021.9.0 · OpenMP libiomp5 2023.1.0 · ScaLAPACK MKL 2023.1.0 · MKL 2023.1.0 · ELPA 2018.05.001 · [Environment](benchmarks/environments/b0293cf2bdee5f70811badda92accba92a4194e7bf39519b216d4d64bbf067da.json)

**scaling v1 · subset · Previous build (current version unmeasured)** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Fork [86ac6e2](https://github.com/cohsh/OpenMX-GitHub/commit/86ac6e298c5ca9e35097dfeaf0d5cbf5b7ab33d2) · 2026-12-28 · [Record](benchmarks/history/2026-12-28-scaling-42724252f8ed.json)

| System | Upstream (s) | Earlier build (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks | Dev. efficiency |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- | ---: |
| GaAs · SOC | 52.147 | 43.786 | 1.191× | 429.94 | 427.88 | 2 | 26 | 1 | 1 | 3×3×3 | 24×24×24 | 0 | 0 | Pass | — |
| GaAs · SOC | 22.741 | 18.022 | 1.262× | 949.67 | 945.56 | 2 | 26 | 1 | 4 | 3×3×3 | 24×24×24 | 8.98e-12 | 5e-12 | Pass | 60.7% |

<details>
<summary>SCF iterations, numerical checks and timings</summary>

1 warm-up and 3 measured pairs.

| System | MPI × OMP | SCF samples per pair | RSS change | Max Δσ (Ha/Bohr³) | Max ΔM (μB) | Max site ΔM (μB) | Timing |
| --- | ---: | --- | ---: | ---: | ---: | ---: | --- |
| GaAs · SOC | 1 × 1 | 15/15, 15/15, 15/15 | -0.48% | — | 0 | 0 | faster |
| GaAs · SOC | 1 × 4 | 15/15, 15/15, 15/15 | -0.43% | — | 0 | 0 | faster |

Median seconds, reference → development. Stage maxima can overlap.

| System | MPI × OMP | DFT / SCF sample | DFT | Diagonalization | Hamiltonian | Density FFT | Poisson | Force |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| GaAs · SOC | 1 × 1 | 2.920 → 2.363 | 43.800 → 35.441 | 4.041 → 2.166 | 6.652 → 4.173 | 0.024 → 0.024 | 0.005 → 0.005 | 15.904 → 12.442 |
| GaAs · SOC | 1 × 4 | 1.286 → 0.972 | 19.297 → 14.585 | 4.065 → 2.166 | 1.977 → 1.299 | 0.025 → 0.024 | 0.005 → 0.005 | 7.117 → 5.172 |

</details>

2 sockets, 64 physical cores, 125.5 GiB · C and Fortran Intel LLVM 2023.1.0 · Intel MPI 2021.9.0 · OpenMP libiomp5 2023.1.0 · ScaLAPACK MKL 2023.1.0 · MKL 2023.1.0 · ELPA 2018.05.001 · [Environment](benchmarks/environments/b0293cf2bdee5f70811badda92accba92a4194e7bf39519b216d4d64bbf067da.json)

**size v2 · subset · Previous build (current version unmeasured)** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Fork [05690d7](https://github.com/cohsh/OpenMX-GitHub/commit/05690d7660ef3226c45328e1dbc8267210da27c4) · 2026-12-28

| System | Upstream (s) | Earlier build (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| [Diamond · 8 · 2×2×2](benchmarks/history/2026-12-28-size-2eab9afeb564.json) | 7.179 | 2.823 | 2.543× | 902.93 | 237.89 | 8 | 32 | 1 | 8 | 2×2×2 | 24×24×24 | 0 | 1e-12 | Pass |
| [Diamond · 16 · 2×2×2](benchmarks/history/2026-12-28-size-31c3b1b46e4e.json) | 12.400 | 4.269 | 2.905× | 1002.50 | 343.18 | 16 | 64 | 1 | 8 | 2×2×2 | 48×24×24 | 0 | 1e-12 | Pass |
| [Diamond · 32 · 2×2×2](benchmarks/history/2026-12-28-size-88e626b0b933.json) | 24.452 | 7.341 | 3.331× | 1207.12 | 558.13 | 32 | 128 | 1 | 8 | 2×2×2 | 48×48×24 | 0 | 1e-12 | Pass |
| [Diamond · 64 · 2×2×2](benchmarks/history/2026-12-28-size-96458ec06bf3.json) | 60.021 | 16.557 | 3.625× | 1616.68 | 1005.84 | 64 | 256 | 1 | 8 | 2×2×2 | 48×48×48 | 1.02e-12 | 1e-12 | Pass |

<details>
<summary>SCF iterations, numerical checks and timings</summary>

1 warm-up and 3 measured pairs.

| System | MPI × OMP | SCF samples per pair | RSS change | Max Δσ (Ha/Bohr³) | Max ΔM (μB) | Max site ΔM (μB) | Timing |
| --- | ---: | --- | ---: | ---: | ---: | ---: | --- |
| Diamond · 8 · 2×2×2 | 1 × 8 | 20/20, 20/20, 20/20 | -73.65% | — | 0 | 0 | faster |
| Diamond · 16 · 2×2×2 | 1 × 8 | 20/20, 20/20, 20/20 | -65.77% | — | 0 | 0 | faster |
| Diamond · 32 · 2×2×2 | 1 × 8 | 20/20, 20/20, 20/20 | -53.76% | — | 0 | 0 | faster |
| Diamond · 64 · 2×2×2 | 1 × 8 | 20/20, 20/20, 20/20 | -37.78% | — | 0 | 0 | faster |

Median seconds, reference → development. Stage maxima can overlap.

| System | MPI × OMP | DFT / SCF sample | DFT | Diagonalization | Hamiltonian | Density FFT | Poisson | Force |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Diamond · 8 · 2×2×2 | 1 × 8 | 0.259 → 0.057 | 5.178 → 1.150 | 0.398 → 0.083 | 0.117 → 0.094 | 0.020 → 0.019 | 0.007 → 0.007 | 1.253 → 0.346 |
| Diamond · 16 · 2×2×2 | 1 × 8 | 0.511 → 0.120 | 10.223 → 2.406 | 1.229 → 0.241 | 0.282 → 0.194 | 0.025 → 0.026 | 0.013 → 0.014 | 2.322 → 0.689 |
| Diamond · 32 · 2×2×2 | 1 × 8 | 1.096 → 0.257 | 21.927 → 5.142 | 4.620 → 0.861 | 0.450 → 0.360 | 0.040 → 0.039 | 0.027 → 0.028 | 4.593 → 1.360 |
| Diamond · 64 · 2×2×2 | 1 × 8 | 2.837 → 0.681 | 56.734 → 13.620 | 22.104 → 4.805 | 0.988 → 0.787 | 0.085 → 0.074 | 0.057 → 0.056 | 9.079 → 2.776 |

</details>

2 sockets, 64 physical cores, 125.5 GiB · C and Fortran Intel LLVM 2023.1.0 · Intel MPI 2021.9.0 · OpenMP libiomp5 2023.1.0 · ScaLAPACK MKL 2023.1.0 · MKL 2023.1.0 · ELPA 2018.05.001 · [Environment](benchmarks/environments/b0293cf2bdee5f70811badda92accba92a4194e7bf39519b216d4d64bbf067da.json)

**kmesh v2 · subset · Previous build (current version unmeasured)** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Fork [fde0d90](https://github.com/cohsh/OpenMX-GitHub/commit/fde0d90f0f95459c5b2b7c4044380b7f5514dee0) · 2026-12-28

| System | Upstream (s) | Earlier build (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| [Diamond · 8 · 4×4×4](benchmarks/history/2026-12-28-kmesh-f43506aae0d8.json) | 8.300 | 7.415 | 1.119× | 902.84 | 903.06 | 8 | 32 | 1 | 8 | 4×4×4 | 24×24×24 | 0 | 0 | Pass |
| [Diamond · 8 · 8×8×8](benchmarks/history/2026-12-28-kmesh-eaf85305e584.json) | 18.423 | 13.514 | 1.363× | 902.01 | 911.46 | 8 | 32 | 1 | 8 | 8×8×8 | 24×24×24 | 0 | 0 | Pass |

<details>
<summary>SCF iterations, numerical checks and timings</summary>

1 warm-up and 3 measured pairs.

| System | MPI × OMP | SCF samples per pair | RSS change | Max Δσ (Ha/Bohr³) | Max ΔM (μB) | Max site ΔM (μB) | Timing |
| --- | ---: | --- | ---: | ---: | ---: | ---: | --- |
| Diamond · 8 · 4×4×4 | 1 × 8 | 20/20, 20/20, 20/20 | +0.02% | — | 0 | 0 | faster |
| Diamond · 8 · 8×8×8 | 1 × 8 | 20/20, 20/20, 20/20 | +1.05% | — | 0 | 0 | faster |

Median seconds, reference → development. Stage maxima can overlap.

| System | MPI × OMP | DFT / SCF sample | DFT | Diagonalization | Hamiltonian | Density FFT | Poisson | Force |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Diamond · 8 · 4×4×4 | 1 × 8 | 0.317 → 0.273 | 6.339 → 5.451 | 1.662 → 1.030 | 0.114 → 0.106 | 0.020 → 0.020 | 0.007 → 0.007 | 1.246 → 0.939 |
| Diamond · 8 · 8×8×8 | 1 × 8 | 0.822 → 0.575 | 16.437 → 11.504 | 11.714 → 7.081 | 0.118 → 0.107 | 0.020 → 0.020 | 0.007 → 0.008 | 1.247 → 0.941 |

</details>

### AMD EPYC 7763 64-Core Processor

2 sockets, 128 physical cores, 251.2 GiB · C and Fortran Intel LLVM 2022.2.1 · Intel MPI 2021.12 · OpenMP libiomp5 2022.2.1 · ScaLAPACK MKL 2024.1 · MKL 2024.1 · ELPA 2018.05.001 · [Environment](benchmarks/environments/92b64045038813dc826250e555800d0ad3ec57131e182a07ec8a161830878f4f.json)

**size v2 · subset · Previous build (current version unmeasured)** · Upstream 4.0.1 [a4a8d49](https://github.com/cohsh/OpenMX-GitHub/commit/a4a8d4981d53e807b11a252d766d53c5f704ccf8) → Fork [56864d2](https://github.com/cohsh/OpenMX-GitHub/commit/56864d2f89de85e41fd21ff242bf51f1efda1446) · 2026-12-28

| System | Upstream (s) | Earlier build (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| [Diamond · 8 · 2×2×2](benchmarks/history/2026-12-28-size-705444875cce.json) | 6.231 | 6.158 | 1.012× | 913.26 | 913.61 | 8 | 32 | 1 | 8 | 2×2×2 | 24×24×24 | 0 | 1e-12 | Pass |
| [Diamond · 16 · 2×2×2](benchmarks/history/2026-12-28-size-4c45c517687b.json) | 9.469 | 9.206 | 1.028× | 1015.14 | 1015.84 | 16 | 64 | 1 | 8 | 2×2×2 | 48×24×24 | 0 | 1e-12 | Pass |

<details>
<summary>SCF iterations, numerical checks and timings</summary>

1 warm-up and 3 measured pairs.

| System | MPI × OMP | SCF samples per pair | RSS change | Max Δσ (Ha/Bohr³) | Max ΔM (μB) | Max site ΔM (μB) | Timing |
| --- | ---: | --- | ---: | ---: | ---: | ---: | --- |
| Diamond · 8 · 2×2×2 | 1 × 8 | 20/20, 20/20, 20/20 | +0.04% | — | 0 | 0 | faster |
| Diamond · 16 · 2×2×2 | 1 × 8 | 20/20, 20/20, 20/20 | +0.07% | — | 0 | 0 | faster |

Median seconds, reference → development. Stage maxima can overlap.

| System | MPI × OMP | DFT / SCF sample | DFT | Diagonalization | Hamiltonian | Density FFT | Poisson | Force |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Diamond · 8 · 2×2×2 | 1 × 8 | 0.165 → 0.161 | 3.291 → 3.223 | 0.352 → 0.231 | 0.128 → 0.092 | 0.024 → 0.023 | 0.007 → 0.007 | 0.345 → 0.377 |
| Diamond · 16 · 2×2×2 | 1 × 8 | 0.318 → 0.306 | 6.356 → 6.115 | 1.072 → 0.732 | 0.250 → 0.192 | 0.028 → 0.027 | 0.013 → 0.015 | 0.678 → 0.743 |

</details>

</details>

## Parallel performance

Efficiency divides the development version's wall-time speedup by the increase in MPI ranks times OpenMP threads.

**Intel(R) Xeon(R) Gold 6338 CPU @ 2.00GHz** · v1 · Previous build [86ac6e2](https://github.com/cohsh/OpenMX-GitHub/commit/86ac6e298c5ca9e35097dfeaf0d5cbf5b7ab33d2) · 2026-12-28 · [Record](benchmarks/history/2026-12-28-scaling-42724252f8ed.json)

| Case | MPI × threads | Wall (s) | Speedup | Efficiency |
| --- | --- | ---: | ---: | ---: |
| GaAs · SOC | 1 × 1 → 1 × 4 | 43.786 → 18.022 | 2.430× | 60.7% |

## Reproduction and scope

Use the [fixed suite protocol](docs/benchmarks.md), the [v1](benchmarks/v1.json), [v2](benchmarks/v2.json) and [v3](benchmarks/v3.json) catalogs and the [numerical checks](openmx4.0/tests/README.md). SCF convergence, parameter convergence and physical accuracy are distinct. Agreement of two builds alone cannot establish the latter two.

[Measurement history](benchmarks/history/README.md)
