# CPU profiling checks

These are observations from the [profiling workflow](profiling.md) on
the [CPU comparison platform](cpu-comparison.md#reproduction-conditions).
Use clean builds, DFT_DATA19, one MKL thread and fixed OpenMP team sizes.
The comparisons use the inputs under `openmx4.0/work/`.

## Direct execution

The baseline was `76b5890`. The candidate was the CPU source at `dcf8bd4`.
For Methane.dat, use the [automated benchmark](profiling.md#compare-two-executables)
with four threads and one warm-up pair. Use 1e-9 Ha for total energy
and 1e-9 Ha/Bohr for the maximum force component. Profiling was disabled
in both builds. Replaying the saved evidence reproduced the JSON report
byte for byte.

| Three measured pairs | Baseline | Candidate |
| --- | ---: | ---: |
| Wall time range (s) | 4.404–4.481 | 4.088–4.266 |
| Median wall time (s) | 4.419 | 4.204 |
| Median peak RSS (KiB) | 526240 | 526212 |
| SCF samples in execution order | 14, 14, 14 | 13, 13, 14 |

The largest printed energy difference was zero and the largest force
difference was 1 × 10⁻¹² Ha/Bohr. The iteration count changed in two
pairs. These observations cannot isolate a speed change in any one
routine. A separate one-rank C API run with profiling enabled converged
and agreed with the candidate CLI within both tolerances.

## Cost of enabling the counters

For Cdia.dat, set `scf.stress.tensor on`, `level.of.fileout 1` and
`level.of.stdout 2`. Use one MPI rank, four threads and the **same**
candidate binary throughout. Measure profiling off then on, and repeat
in reverse order. Both pairs converged in twelve SCF steps. The printed
energies and stresses agreed and the largest force component difference
was 1 × 10⁻¹² Ha/Bohr.

| Two pairs | Off | On |
| --- | ---: | ---: |
| Wall time range (s) | 18.088–18.804 | 17.894–18.120 |
| Median wall time (s) | 18.446 | 18.007 |
| Median peak RSS (KiB) | 651950 | 651274 |

These samples do not resolve a positive overhead. They are too few to
quantify the overhead reliably. Profiling adds clock reads, collection
of rank data and file output.

The 7 × 7 × 7 collinear mesh has one inversion-fixed point and 171
pairs. The first profile recorded 172 overlap solves, 2064 Hamiltonian
solves (172 × 12) and a maximum cache allocation of 3720704 bytes.
The stress calculation took 2.504 s, the band DOS call took 1.552 s and
the conventional band path took 0.088 s. The density, effective potential
and Hartree potential grid output calls took 0.016, 0.009 and 0.008 s.
These observations belong to different enclosing stages.

## Eight-rank diagnosis

Use the three small cases below in two consecutive copies each, ordered
as shown, with eight MPI ranks and two OpenMP threads per rank. Use
`-maketest` in a fresh run directory, giving the copies distinct file
and system names a0, a1, b0, b1, c0 and c1. Preserve all settings except
`System.Name` and `scf.Kgrid`. The profile was collected at `2d19b6a`
with `OPENMX_PROFILE=1`, before the separate band path and DOS counters
were added. The time columns are maxima across ranks, in seconds.

| Case | SCF mesh | Steps | Elapsed | DFT | Force | Diagonalization | OutData |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| a0 GaAs | 3 × 3 × 3 | 15 | 15.180 | 12.805 | 4.038 | 1.100 | 0.332 |
| a1 GaAs | 3 × 3 × 3 | 15 | 12.424 | 10.861 | 4.056 | 0.571 | 0.211 |
| b0 GaAs | 1 × 1 × 2 | 27 | 14.692 | 13.095 | 4.028 | 0.445 | 0.220 |
| b1 GaAs | 1 × 1 × 2 | 24 | 13.952 | 12.358 | 4.017 | 0.293 | 0.232 |
| c0 Cdia | 1 × 1 × 2 | 11 | 9.783 | 8.743 | 3.656 | 0.195 | 0.046 |
| c1 Cdia | 1 × 1 × 2 | 11 | 9.377 | 8.387 | 3.642 | 0.107 | 0.005 |

For a reference, the earlier CPU implementation at `e2fe630` ran the
same input sequence in a separate allocation. All twelve calculations
converged. Both builds had the same FFT grids and ordered structures.
Across the six comparisons the largest absolute differences were
1.28 × 10⁻¹⁰ Ha in total energy and 2.21 × 10⁻¹⁰ Ha/Bohr in a force
component, within the 1e-9 limits in those units.

| Reference | Steps | Elapsed (s) | Force (s) | Diagonalization (s) | OutData (s) |
| --- | ---: | ---: | ---: | ---: | ---: |
| a0 | 15 | 24.303 | 4.225 | 3.505 | 0.659 |
| a1 | 15 | 13.712 | 4.191 | 1.458 | 0.291 |
| b0 | 30 | 16.494 | 4.229 | 1.351 | 0.367 |
| b1 | 26 | 14.472 | 4.143 | 0.467 | 0.243 |
| c0 | 11 | 12.094 | 3.599 | 1.090 | 0.024 |
| c1 | 11 | 9.792 | 3.601 | 0.142 | 0.006 |

The profiled build finished sooner in each of these comparisons.
Startup costs, output variability and the different iteration counts
in b0 and b1 limit any speedup claim. In particular, a0 took much
longer than a1 in the reference build at the same SCF iteration count.
The reference predates the band and grid changes. This comparison does
not measure the cost of profiling alone.

The [earlier 4.554 s output time](band-performance.md#eight-mpi-ranks-with-two-openmp-threads-each)
did not recur. Both a cases assigned three or four k points per rank,
with 45 or 60 Hamiltonian solves per rank. For b and c the distributed
vector exchange took less than 0.003 s per rank in each case. This is
only the measured exchange inside vector redistribution. It does not
bound communication in ELPA, ScaLAPACK, grid operations or force evaluation.

Force evaluation was the largest named stage in all six runs. Similar
rank times may include synchronization. Within c0 the neutral-atom potential
expansion (`Set_ProExpn_VNA`) ranged from 0.545 to 2.182 s per rank.
Inspect stage boundaries and rank ownership before concluding that
redistribution would reduce elapsed time.

Repeated calculations in one process illustrate why the RSS scope
matters. The highest observed rank peak in a0 rose from 109248 to
577980 KiB. The next case started at 577980 KiB. Both c cases started
and ended at 765164 KiB. This does not establish a memory leak or the
amount of memory allocated by c0 or c1.
