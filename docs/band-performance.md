# Band solver and real-space grid measurements

These measurements compare CPU revisions `e2fe630` and `44fe3b8` of
this fork. Use the [build and runtime conditions](cpu-comparison.md#reproduction-conditions)
with identical DFT_DATA19 files. The candidate uses the default
[band cache](../openmx4.0/tests/README.md#band-reuse-and-mpi-layout).
The changes include eigensolver reuse, Hamiltonian integration, forces
and stress. The end-to-end measurements include all these changes.

## One MPI rank

Use fresh directories and the inputs under `openmx4.0/work/`. The wall
clock includes process creation, initialization and I/O. Peak RSS is the
high-water mark of that process on Linux. For one pair, the baseline
ran first. Multiple pairs alternated execution order. Values are medians.

| Input and overrides | Threads | Pairs | Wall time in s, baseline → candidate | Peak RSS in KiB, baseline → candidate | SCF steps |
| --- | ---: | ---: | ---: | ---: | ---: |
| Cdia.dat | 1 | 2 | 31.399 → 27.703 | 341928 → 341900 | 12 → 12 |
| Cdia.dat, stress tensor on | 4 | 1 | 21.939 → 17.899 | 648528 → 653852 | 12 → 12 |
| Methane.dat | 4 | 1 | 6.250 → 4.213 | 523032 → 526552 | 13 → 14 |
| GaAs.dat, 3 × 3 × 3 SCF mesh | 4 | 1 | 21.445 → 15.071 | 992548 → 992876 | 15 → 15 |
| unfolding_example/BCC_Fe_Perfect.dat, 5 × 5 × 5 SCF mesh | 4 | 1 | 26.588 → 17.572 | 942612 → 940492 | 19 → 19 |

For single-thread Cdia the ranges were 31.362–31.436 and 27.701–27.706 s.
Across the table, final energies agreed within 4.1 × 10⁻¹² Ha and force
components within 3.1 × 10⁻¹² Ha/Bohr. The printed Cdia stress tensors
agreed. The iron calculation spent 6.069 → 4.512 s in `Set_Hamiltonian`
and 2.779 → 0.738 s in `Force`.

As an independent check, displace atom 2 in Methane.dat along x by
±0.0002 Å. Both builds gave −0.064864081215 Ha/Bohr for the negative
central energy derivative and −0.064890985687 Ha/Bohr for the analytic
force. The discrepancy of 2.69 × 10⁻⁵ Ha/Bohr remains. Agreement between
builds does not establish absolute force accuracy.

## Eight MPI ranks with two OpenMP threads each

The baseline and candidate ran on a single node in separate allocations.
Use `openmx -maketest -nt 2` under the MPI launcher with fresh
`input_example` directories. Copy only the indicated inputs. Give each
mesh variant its own file name and `System.Name`. All meshes below are
`scf.Kgrid` values. The elapsed times are the internal `Elapsed.Time.`
values, each from one run. The last two columns give absolute differences
in printed total energy and the largest Cartesian force component.

| Input | Mesh | SCF steps | Elapsed s, baseline → candidate | ΔE (Ha) | max ΔF (Ha/Bohr) |
| --- | --- | ---: | ---: | ---: | ---: |
| large_example/FeBCC.dat | 6 × 6 × 6 | 62 → 62 | 384.294 → 225.688 | 3.3e-11 | 1.3e-11 |
| large_example/ZrB2_2x2.dat | 1 × 3 × 3 | 48 → 49 | 529.772 → 408.552 | 2.6e-11 | 3.4e-11 |
| Cdia.dat | 7 × 7 × 7 | 12 → 12 | 19.170 → 19.013 | 0 | 1.0e-12 |
| GaAs.dat | 3 × 3 × 3 | 15 → 15 | 13.791 → 17.888 | 3.0e-12 | 3.0e-12 |
| Cdia.dat | 1 × 1 × 2 | 11 → 11 | 9.670 → 10.473 | 0 | 0 |
| GaAs.dat | 1 × 1 × 2 | 26 → 36 | 17.049 → 20.476 | 4.9e-11 | 6.32e-10 |

All twelve calculations reported SCF convergence. The measured grids
and ordered final structures matched within each pair. The largest
absolute difference in the printed Mulliken spin moment was 2 × 10⁻⁹ μB.
The sum of elapsed times fell from 973.746 to 702.090 s. The two larger
cases dominate this figure. The maximum rank time for diagonalization
in FeBCC fell from 354.334 to 197.531 s.

Three smaller cases took longer. For the 3 × 3 × 3 GaAs case, the maximum
rank time in `OutData` rose from 0.244 to 4.554 s while `DFT` took
12.254 → 12.031 s. On the 1 × 1 × 2 GaAs mesh,
the SCF history changed and ten additional iterations were needed.
Repeat both layouts before attributing the changes to a particular
routine. These single-pair timings cannot establish scaling efficiency.
No aggregate MPI memory measurement was taken.

## Isolating the reuse mechanism

A separate single-thread comparison used the earlier collinear-only
revision `78ee3c7` with `work/Cdia.dat`. With `level.of.stdout 2`,
increasing `scf.Band.Cache.MiB` from 0 to 64 reduced local eigensolver
calls from 8256 to 2236. The peak reported cache size was 3720704 bytes.
Both runs took twelve SCF steps and gave −11.665871459075 Ha. Cache bytes
exclude solver workspace and cannot predict peak RSS by themselves.

For new measurements, follow the [paired timing workflow](../skills/openmx-performance/SKILL.md)
and the [observable checks](../skills/openmx-validation/SKILL.md). Extend
the sample count, inputs and process layouts to match the intended use.
