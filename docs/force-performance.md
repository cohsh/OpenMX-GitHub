# CPU force measurements

The initial tests compare two revisions of this unofficial fork. The reference
is [f7f259b](https://github.com/cohsh/OpenMX-GitHub/commit/f7f259bf074c698583fe8c181007013fdcc5bd6f).
The candidate is [b12529e](https://github.com/cohsh/OpenMX-GitHub/commit/b12529e44b8251cf01d4e17c06a7a52456c40248).
Both include the earlier grid and band changes. A comparison with the
official 4.0.1 source needs a separate pair of runs.

## Single-rank study

The runs on 27 December 2026 used Linux, two AMD EPYC 7702 processors per
node and Intel oneAPI 2025.2. Follow the [compiler and library settings](cpu-comparison.md#reproduction-conditions)
and use the same DFT_DATA19 files. Use the three inputs below, in order,
from `openmx4.0/work`. Use `tools/openmx_input.py derive` for overrides.

| Input | Changes | FFT grid | SCF samples, reference → candidate |
| --- | --- | --- | --- |
| Methane.dat | None | 64³ | 13, 13, 13 → 14, 14, 13 |
| Cdia.dat | `scf.Kgrid 1 1 2`, `scf.stress.tensor on` | 15³ | 11 in all runs |
| GaAs.dat | `scf.Kgrid 3 3 3` | 24³ | 15 in all runs |

Run two alternating [diagnostic pairs](profiling.md#compare-two-executables)
with `--profile`, then three alternating pairs with profiling off.
Use four threads per process, one MKL thread and no discarded warm-up.
Start each series with the reference. Use absolute limits of 1e-9 Ha,
1e-9 Ha/Bohr and, for Cdia, 1e-8 Ha/Bohr³. Recheck every run with
`openmx_benchmark.py report`. The wall times below cover the complete
process. The reported ranges span the three unprofiled measurements.

| System | Reference wall time (s) | Candidate wall time (s) | Force median (s) | Peak RSS median (KiB) |
| --- | ---: | ---: | ---: | ---: |
| Methane | 4.096 (3.922–4.147) | 4.088 (3.879–4.409) | 0.021 → 0.020 | 526428 → 526456 |
| Cdia | 12.760 (12.708–12.919) | 11.499 (11.461–11.717) | 2.865 → 2.111 | 652568 → 652516 |
| GaAs | 15.126 (14.991–15.270) | 14.173 (14.167–14.640) | 3.086 → 2.294 | 993000 → 995044 |

The measured wall-time reductions were 9.9% for Cdia and 6.3% for GaAs.
The faster executable changed between methane pairs. Peak memory varied
little and increased by 2044 KiB for GaAs. Removing a local copy of the
density matrix need not change the process peak.

The separate profiles show why whole-stage and kernel measurements both
matter. The median neutral-atom contribution fell from 2.639 to 1.910 s
for Cdia and from 1.374 to 0.986 s for GaAs. The nonlocal term fell from
1.483 to 1.070 s for GaAs but rose from 0.145 to 0.181 s for Cdia.
The methane neutral-atom term rose from 0.81 to 1.63 ms.

Across the fifteen pairs, the largest energy and force component
differences were below 9.1e-12 Ha and 7.1e-12 Ha/Bohr. Printed stresses
agreed. Displacing the second carbon atom in Cdia from 0.890 to 0.910 Å
along x retained agreement within the same limits. The methane
[central difference](band-performance.md#one-mpi-rank) retained a
2.69e-5 Ha/Bohr discrepancy with the analytic force in both builds.

## Eight-rank force replay

Use the [six-case sequence](profile-results.md#eight-rank-diagnosis)
with eight MPI ranks and two threads per rank. Compare the force
routines on the same converged electronic state, alternating the first
routine in each case. These internal times are maxima over ranks.
Each pair of columns contains the two independent SCF solutions.

| Input and mesh | SCF samples | Reference Force (s) | Candidate Force (s) | Maximum difference (Ha/Bohr) |
| --- | --- | --- | --- | ---: |
| GaAs 3 × 3 × 3 | 15, 15 | 3.965, 3.951 | 2.894, 2.882 | 0 |
| GaAs 1 × 1 × 2 | 28, 28 | 3.958, 3.981 | 2.877, 2.927 | 0 |
| Cdia 1 × 1 × 2 | 11, 11 | 3.574, 3.557 | 2.706, 2.690 | 0 |

The comparison used the in-memory components before output rounding.
The input meshes, rank counts and process lifetimes differ from the
single-rank timing study. Dividing the two tables would not measure
parallel efficiency.

An earlier independent comparison with `211f9e0` exceeded the
1e-9 Ha/Bohr force limit on one coarse GaAs run. The largest difference
was 1.378e-9 Ha/Bohr. The two electronic histories differed from the
second SCF sample and reached convergence after 24 and 20 samples.
Force replay at fixed density gave zero differences on six cases,
including both coarse GaAs runs. In a separate test with the electronic
criterion tightened from 1e-10 to 1e-12 Ha, one coarse GaAs run reached
the limit of 100 iterations without convergence. No speed ratio is
reported for either failed comparison.

## Additional checks

- The [H₂ diagnostic tests](../openmx4.0/tests/README.md#force-and-stress-checks)
  agreed in the printed analytic components. The largest differences
  between analytic and numerical derivatives in the candidate were
  4.65e-5 Ha/Bohr for the force and 2.13e-4 Ha for the strain derivative.
- One single-thread pair each covered `force_example/CH_LDA+U.dat` at
  fixed geometry with dual and full projectors, and the full case with
  noncollinear spin and initial angles set to zero. For the latter,
  replace the last field of each atom row with `0 0 0 0 1 off`.
  Additional pairs used `C2H2-CH.dat` with `MD.maxIter 1` and the Cdia
  case above with either the grid potential or collinear LSDA-CA.
  The printed energies and force components agreed in all six cases.
- The [four two-step silicon trajectories](../openmx4.0/tests/README.md)
  had identical printed trajectory files, including forces at five
  decimal places. This is a short integration check.

## Noncollinear DFT+U check

The full projector example above also tests a symmetry limit. In the
absence of spin–orbit coupling, aligning the initial spins along the
quantization axis gives a collinear reference for the noncollinear force.
At one MPI rank and four OpenMP threads, compare the two spin treatments
using the same 54³ grid and the input SCF criterion of 10⁻¹⁵ Ha. Run the
noncollinear case again with `-forcetest2 0` to differentiate the energy
on atom 1 with all terms enabled and a step of 0.0003 Bohr.

| Revision | Maximum force difference between spin treatments (Ha/Bohr) | Maximum residual against a central difference (Ha/Bohr) |
| --- | ---: | ---: |
| [Previous stable](https://github.com/cohsh/OpenMX-GitHub/commit/e2fe630d391a089c9780bfdce93aac4aa6cb0646) | 2.108 × 10⁻² | 2.108 × 10⁻² |
| [Updated projector](https://github.com/cohsh/OpenMX-GitHub/commit/fde0d90f0f95459c5b2b7c4044380b7f5514dee0) | 1.0 × 10⁻¹² | 5.89 × 10⁻⁶ |

The two central differences agreed within 1.7 × 10⁻¹⁰ Ha/Bohr. The
[projector change](https://github.com/cohsh/OpenMX-GitHub/commit/d517f4120a9a79071d46b465591386a428d4d9ba)
includes the reverse contribution of scalar nonlocal projectors when
the spinor density is used. The residual at this grid and displacement
is a diagnostic for this particular input.

## Neutral projector derivatives

On 28 December 2026, the [combined force and stress path](profiling.md#diagnose-force-calculations)
was checked in [6b4bfab](https://github.com/cohsh/OpenMX-GitHub/commit/6b4bfab6acd083a393691df08aedaa93c124d32a)
against [fde0d90](https://github.com/cohsh/OpenMX-GitHub/commit/fde0d90f0f95459c5b2b7c4044380b7f5514dee0)
of this fork. Run the [H₂ derivative checks](../openmx4.0/tests/README.md#force-and-stress-checks)
with one MPI rank and four threads. Each calculation took 17 SCF iterations.
The table gives maximum absolute component differences.

| Observable | Calculations per build | Analytic, between builds | Central difference, between builds | Analytic vs. central difference, candidate |
| --- | ---: | ---: | ---: | ---: |
| Force on atom 1 (Ha/Bohr) | 7 | 0 | 7.90 × 10⁻¹¹ | 4.65 × 10⁻⁵ |
| Energy derivative with respect to strain (Ha) | 19 | 0 | 1.52 × 10⁻¹⁰ | 2.13 × 10⁻⁴ |

Both comparisons passed the regression limits between builds. The last
column describes the residual at the specified grid and step size. No
absolute accuracy threshold was imposed on that column.

### Fixed-density replay

For the same candidate, link [the replay test of that revision](https://github.com/cohsh/OpenMX-GitHub/blob/a5ebec1c724152a314a45787a464b636382b949e/openmx4.0/tests/README.md#compare-forces-at-fixed-electronic-state)
against the earlier force implementation at `f7f259b`. Run each
standard v1 input separately with one rank and three threads. The
two-atom inputs then give the two atoms different numbers of workers.
The reference ran first on the same converged density in each process.

| Maximum force difference (Ha/Bohr) | Methane | Cdia | GaAs with SOC | BCC Fe |
| --- | ---: | ---: | ---: | ---: |
| Fixed density, before printing | 0 | 1.44 × 10⁻¹⁵ | 8.41 × 10⁻¹⁸ | 0 |

Independent runs of the candidate with four threads also agreed with
the three-thread results within the standard numerical tolerances.
These checks isolate derivative and thread-layout effects. The
[wall-time comparison](../BENCHMARKS.md) uses unmodified OpenMX 4.0.1.

### Local projector reuse

On 28 December 2026, [33870e4](https://github.com/cohsh/OpenMX-GitHub/commit/33870e42220b5c3b6dbcbbb919d8fe30ce69193a)
was checked with the same [fixed-density procedure](#fixed-density-replay)
against `f7f259b`, which evaluates the center terms independently.
The local reuse path of this revision changes the order of the force sum.
It has since been replaced by [products around each projector center](profiling.md#diagnose-force-calculations). The table gives the largest absolute
component difference before output rounding.

| Input | MPI ranks × threads | Maximum difference (Ha/Bohr) |
| --- | ---: | ---: |
| Methane | 1 × 3 | 1.11 × 10⁻¹⁶ |
| Cdia | 1 × 3 | 4.36 × 10⁻¹⁵ |
| GaAs with SOC | 1 × 3 | 1.43 × 10⁻¹⁵ |
| BCC Fe | 1 × 3 | 0 |
| Displaced methane | 1 × 3 and 2 × 2 | 1.11 × 10⁻¹⁶ |
| Displaced diamond, 8 atoms | 1 × 3 | 1.27 × 10⁻¹⁵ |
| Displaced diamond, 8 atoms | 2 × 2 | 5.36 × 10⁻¹⁶ |

To exercise unequal orbital counts without tetrahedral symmetry, move
atom 2 in [Methane.dat](../openmx4.0/work/Methane.dat) by
(0.05, −0.03, 0) Å. Both layouts converged in 16 SCF iterations.
For a periodic check, move atom 1 of the [v2](../benchmarks/v2.json)
`d8-k2` input by (0.03, −0.02, 0.01) Å. Both layouts took 22 iterations.
These displaced inputs are used only for validation.

The four standard cases also passed the numerical checks against
independent four-thread runs. For Cdia on one rank with four threads,
switching stress evaluation off changed forces by at most 1.0 × 10⁻¹² Ha/Bohr.

The [H₂ checks](../openmx4.0/tests/README.md#force-and-stress-checks)
used one rank and four threads with
[16b2bba](https://github.com/cohsh/OpenMX-GitHub/commit/16b2bbaae5e0aa9bd59b9c0db9e0fee6365c076a)
as the previous implementation. All 26 solves per build converged in
17 iterations. The reported analytic components agreed. The maximum
changes in central differences were 6.10 × 10⁻¹¹ Ha/Bohr for force
and 2.63 × 10⁻¹⁰ Ha for the strain derivative. The respective residuals
against the analytic derivatives were 4.65 × 10⁻⁵ Ha/Bohr and
2.13 × 10⁻⁴ Ha at the specified grid and step sizes.
