# Latest Benchmark Results

CPU measurements for this unofficial fork of [OpenMX](https://www.openmx-square.org/). Speedup divides the reference median by the candidate median for the same case. Peak RSS is per process, using the largest rank peak for MPI. A positive RSS change means more memory. A dash marks missing or inapplicable data.

**Upstream 4.0.1.** No direct standard measurement is available for the current CPU sources.

## Supplementary comparisons

### Standard · Before change · b12529e

**standard v1** · Before change [f9e1aff](https://github.com/cohsh/OpenMX-GitHub/commit/f9e1aff96b162e930a0ddf3b2d6866a927ee0835) → [b12529e](https://github.com/cohsh/OpenMX-GitHub/commit/b12529e44b8251cf01d4e17c06a7a52456c40248) · 2026-12-28 · [AMD EPYC 7763 64-Core Processor, Intel LLVM 2022.2.1](benchmarks/environments/120ecf46d5bed565c15dbe25379b62f9e035356137d75e0a8a2f22b0be80f12a.json) · [Record](benchmarks/history/2026-12-28-standard-9bf183cda847.json)

| System | Before (s) | After (s) | Speedup | RSS before (MiB) | RSS after (MiB) | ΔE (Ha) | ΔF (Ha/Bohr) | k grid | FFT grid | MPI × OMP | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Methane | 4.520 | 4.540 | 0.996× | 499.56 | 499.61 | 0 | 1e-12 | 1×1×1 | 64×64×64 | 1 × 4 | Pass |
| Cdia | 11.980 | 12.015 | 0.997× | 625.90 | 625.64 | 0 | 1e-12 | 1×1×2 | 16×16×16 | 1 × 4 | Pass |
| GaAs · SOC | 14.717 | 14.211 | 1.036× | 955.63 | 955.57 | 8.98e-12 | 4e-12 | 3×3×3 | 24×24×24 | 1 × 4 | Pass |
| BCC Fe | 22.763 | 22.698 | 1.003× | 905.23 | 905.11 | 3e-12 | 0 | 5×5×5 | 27×27×27 | 1 × 4 | Pass, mixed timing |

1 warm-up and 3 measured pairs.

| System | MPI × OMP | SCF samples per pair | RSS change | Max Δσ (Ha/Bohr³) | Max ΔM (μB) | Max site ΔM (μB) | Timing |
| --- | ---: | --- | ---: | ---: | ---: | ---: | --- |
| Methane | 1 × 4 | 14/14, 13/14, 14/13 | +0.01% | — | 0 | 0 | slower |
| Cdia | 1 × 4 | 11/11, 11/11, 11/11 | -0.04% | 0 | 0 | 0 | slower |
| GaAs · SOC | 1 × 4 | 15/15, 15/15, 15/15 | -0.01% | — | 0 | 0 | faster |
| BCC Fe | 1 × 4 | 19/19, 19/19, 19/19 | -0.01% | — | 0 | 0 | mixed order |

2 sockets, 128 physical cores, linux x86_64.

### Projectors · Before change · b12529e

**Pre-suite study** · Before change [f7f259b](https://github.com/cohsh/OpenMX-GitHub/commit/f7f259bf074c698583fe8c181007013fdcc5bd6f) → [b12529e](https://github.com/cohsh/OpenMX-GitHub/commit/b12529e44b8251cf01d4e17c06a7a52456c40248) · 2026-12-27 · [AMD EPYC 7702, Intel LLVM unknown](benchmarks/environments/0cea82a01369a07dd686dc8a1aa30093fd3b5385fbce229dbc69506369941c92.json) · [Record](benchmarks/history/2026-12-27-projectors-f40d517e61f5.json)

| System | Before (s) | After (s) | Speedup | RSS before (MiB) | RSS after (MiB) | ΔE (Ha) | ΔF (Ha/Bohr) | k grid | FFT grid | MPI × OMP | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Methane | 4.096 | 4.088 | 1.002× | 514.09 | 514.12 | 0 | 0 | 1×1×1 | 64×64×64 | 1 × 4 | Pass, mixed timing |
| Cdia | 12.760 | 11.499 | 1.110× | 637.27 | 637.22 | 0 | 1e-12 | 1×1×2 | 15×15×15 | 1 × 4 | Pass |
| GaAs · SOC | 15.126 | 14.173 | 1.067× | 969.73 | 971.72 | 9.01e-12 | 7e-12 | 3×3×3 | 24×24×24 | 1 × 4 | Pass |

0 warm-up and 3 measured pairs.

| System | MPI × OMP | SCF samples per pair | RSS change | Max Δσ (Ha/Bohr³) | Max ΔM (μB) | Max site ΔM (μB) | Timing |
| --- | ---: | --- | ---: | ---: | ---: | ---: | --- |
| Methane | 1 × 4 | 13/14, 13/14, 13/13 | +0.01% | — | 0 | 0 | mixed order |
| Cdia | 1 × 4 | 11/11, 11/11, 11/11 | -0.01% | 0 | 0 | 0 | faster |
| GaAs · SOC | 1 × 4 | 15/15, 15/15, 15/15 | +0.21% | — | 0 | 0 | faster |

2 sockets, 128 physical cores, linux x86_64.

This study used a 15³ diamond grid and no discarded warm-up. See [force measurements](docs/force-performance.md) for the oneAPI 2025.2 build, slower kernels, eight-rank replay, finite differences and an out-of-tolerance GaAs run. The fixed standard suite uses a different diamond grid.

**Previous stable.** No standard comparison is available for this reference.

## Parallel performance

Strong scaling requires the same executable, workload and hardware. Efficiency divides elapsed-time speedup by the increase in MPI ranks times OpenMP threads. Separate the [eight-rank force checks](docs/force-performance.md#eight-rank-force-replay) from whole-run scaling.

No validated whole-run scaling series is available yet.

## Reproduction and scope

Use the [fixed suite protocol](docs/benchmarks.md), the [versioned catalog](benchmarks/v1.json) and the [numerical checks](openmx4.0/tests/README.md). SCF convergence, parameter convergence and physical accuracy are distinct. Agreement of two builds alone cannot establish the latter two.

## Measurement history

The [earlier comparison with unmodified 4.0.1](docs/cpu-comparison.md) and [band measurements](docs/band-performance.md) predate the fixed suites.

- [2026-12-28 · standard · v1 · diagnostic counters · f9e1aff → b12529e](benchmarks/history/2026-12-28-standard-f86404051be2.json)
- [2026-12-28 · standard · v1 · ordinary timing · f9e1aff → b12529e](benchmarks/history/2026-12-28-standard-9bf183cda847.json)
- [2026-12-28 · standard · v1 · ordinary timing · a4a8d49 → b12529e](benchmarks/history/2026-12-28-standard-06bf97dc9b28.json)
- [2026-12-27 · projectors · pilot · ordinary timing · f7f259b → b12529e](benchmarks/history/2026-12-27-projectors-f40d517e61f5.json)
- [2026-12-27 · projectors · pilot · diagnostic counters · f7f259b → b12529e](benchmarks/history/2026-12-27-projectors-c544f9aa0f7c.json)

Regenerate these tables with `python3 tools/openmx_report.py`.
