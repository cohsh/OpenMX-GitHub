# Latest Benchmark Results

CPU measurements for this unofficial fork of [OpenMX](https://www.openmx-square.org/). Each ratio divides the reference median by the candidate median for the same case. Peak RSS is per process, using the largest rank peak for MPI. A positive RSS change means more memory. A dash marks missing or inapplicable data.

```text
Median wall time (s)   Reference ░   Candidate █
Methane   1 × 4   1.002×   mixed order
  f7f259b ░░░░░░░░                          4.096
  b12529e ████████                          4.088
Cdia   1 × 4   1.110×   faster
  f7f259b ░░░░░░░░░░░░░░░░░░░░░░░░░        12.760
  b12529e ███████████████████████          11.499
GaAs · SOC   1 × 4   1.067×   faster
  f7f259b ░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░   15.126
  b12529e ████████████████████████████     14.173
```

**Upstream 4.0.1.** No comparable fixed-suite result has been published for this reference. Ratios from different experiments cannot be chained.

**Previous stable.** No comparable fixed-suite result has been published for this reference. Ratios from different experiments cannot be chained.

## Before change · projectors · Pre-suite study

2026-12-27 · [`f7f259b`](https://github.com/cohsh/OpenMX-GitHub/commit/f7f259bf074c698583fe8c181007013fdcc5bd6f) → [`b12529e`](https://github.com/cohsh/OpenMX-GitHub/commit/b12529e44b8251cf01d4e17c06a7a52456c40248) · 0 warm-up and 3 measured pairs · [Measurement record](benchmarks/history/2026-12-27-projectors-f40d517e61f5.json)

| Case | MPI × threads | Wall (s) | Ratio | Peak RSS (KiB) | RSS change | Result |
| --- | ---: | ---: | ---: | ---: | ---: | --- |
| Methane | 1 × 4 | 4.096 → 4.088 | 1.002× | 526428 → 526456 | +0.01% | mixed order |
| Cdia | 1 × 4 | 12.760 → 11.499 | 1.110× | 652568 → 652516 | -0.01% | faster |
| GaAs · SOC | 1 × 4 | 15.126 → 14.173 | 1.067× | 993000 → 995044 | +0.21% | faster |

| Case | FFT grid | SCF samples per pair | Max ΔE (Ha) | Max ΔF (Ha/Bohr) | Max Δσ (Ha/Bohr³) | Max ΔM (μB) |
| --- | --- | --- | ---: | ---: | ---: | ---: |
| Methane | 64 × 64 × 64 | 13/14, 13/14, 13/13 | 0 | 0 | — | 0 |
| Cdia | 15 × 15 × 15 | 11/11, 11/11, 11/11 | 0 | 1e-12 | 0 | 0 |
| GaAs · SOC | 24 × 24 × 24 | 15/15, 15/15, 15/15 | 9.01e-12 | 7e-12 | — | 0 |

AMD EPYC 7702, 2 sockets, 128 physical cores, linux x86_64. C compiler Intel LLVM unknown. [Environment 0cea82a0](benchmarks/environments/0cea82a01369a07dd686dc8a1aa30093fd3b5385fbce229dbc69506369941c92.json)

This study used a 15³ diamond grid and no discarded warm-up. See [force measurements](docs/force-performance.md) for the oneAPI 2025.2 build, slower kernels, eight-rank replay, finite differences and an out-of-tolerance GaAs run. The fixed standard suite uses a different diamond grid.

## Parallel performance

Strong scaling requires the same executable, workload and hardware. Efficiency divides elapsed-time speedup by the increase in MPI ranks times OpenMP threads. Separate the [eight-rank force checks](docs/force-performance.md#eight-rank-force-replay) from whole-run scaling.

No validated whole-run scaling series is available yet.

## Reproduction and scope

Use the [fixed suite protocol](docs/benchmarks.md), the [versioned catalog](benchmarks/v1.json) and the [numerical checks](openmx4.0/tests/README.md). SCF convergence, parameter convergence and physical accuracy are distinct. Agreement of two builds alone cannot establish the latter two.

## Measurement history

The [earlier comparison with unmodified 4.0.1](docs/cpu-comparison.md) and [band measurements](docs/band-performance.md) predate the fixed suites.

- [2026-12-27 · projectors · pilot · ordinary timing · f7f259b → b12529e](benchmarks/history/2026-12-27-projectors-f40d517e61f5.json)
- [2026-12-27 · projectors · pilot · diagnostic counters · f7f259b → b12529e](benchmarks/history/2026-12-27-projectors-c544f9aa0f7c.json)

Regenerate this page and its chart with `python3 tools/openmx_report.py`.
