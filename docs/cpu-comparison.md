# OpenMX 4.0.1 CPU comparison

The baseline is the unmodified CPU source in revision `63b4e23` of this
repository. The candidate is the CPU source in revision `8821f8e`.
The OpenMX version banner alone cannot distinguish these builds.

## Reproduction conditions

Use separate clean builds and the same DFT_DATA19 files from the
[verified distribution](openmx4.md). These measurements used two AMD
EPYC 7702 processors per node, Intel oneAPI 2025.2, the Intel MPI C and
Fortran wrappers, and the MKL libraries in the CPU makefile. Both
compilers used `-O2 -fp-model=precise -qopenmp`. The C compiler also used
`-fcommon`. The builds included the bundled ELPA sources and the MKL FFTW
headers. Interprocedural optimization was disabled.

Run each input from a fresh directory next to `DFT_DATA19`. Use one
thread for MKL, disable dynamic OpenMP teams, set `OMP_NUM_THREADS` to the
requested thread count and pass the same number to `openmx input.dat -nt N`.
Use the [CPU regression guide](../openmx4.0/tests/README.md) to compare
outputs. Use the explicit SCF outcome for each step. The printed residual
and the printed criterion alone do not describe every stopping rule.

## Numerical comparison

All rows below reached a reported SCF convergence in both builds.
Differences are absolute values calculated from the printed outputs.
A zero denotes agreement at the available precision. The force column
is the largest difference over atoms and Cartesian components.

| Input under work | MPI ranks | Threads per rank | Grid | SCF steps, baseline / candidate | Energy difference (Ha) | Force difference (Ha/Bohr) |
| --- | ---: | ---: | --- | --- | ---: | ---: |
| Methane.dat | 1 | 1 | 64³ | 14 / 14 | 7.0e-11 | 8.0e-12 |
| Methane.dat | 1 | 2 | 64³ | 13 / 14 | 5.0e-12 | 1.0e-12 |
| Methane.dat | 2 | 1 | 64³ | 14 / 14 | 6.6e-11 | 8.0e-12 |
| unfolding_example/BCC_Fe_Perfect.dat | 1 | 2 | 27³ | 19 / 19 | 0 | 0 |
| GaAs.dat | 1 | 2 | 24³ | 13 / 13 | 0 | 1.0e-12 |

### Odd and even grids

Use `work/Cdia.dat` with `scf.stress.tensor on` and one rank and thread.
First use the automatic grid. Repeat with `scf.Ngrid 16 16 16`. Compare
builds at each fixed mesh. The energy difference between two meshes
also contains discretization error.

| Grid | Baseline energy (Ha) | Candidate energy (Ha) | Largest force difference (Ha/Bohr) | Largest stress difference (Ha/Bohr³) |
| --- | ---: | ---: | ---: | ---: |
| 15³ | −11.665871496796 | −11.665871459075 | 3.991e-9 | 1.0e-8 |
| 16³ | −11.665946090749 | −11.665946090749 | 0 | 0 |

The signed modes of a 15-point axis run from −7 through 7. The old
integer cutoff mapped bin 7 to −8. As a control, applying only the
signed-index correction to the baseline reproduced the candidate
energy, forces, stress and printed residual history on the 15³ grid.
On the 16³ grid, the two builds retained the negative Nyquist mode.
The stress output has eight digits after the decimal point.

### Methane

The CLI and C API both gave −8.033540953066 Ha for methane with one rank
and one thread. The residual trajectories changed in some calculations.
For example, the largest difference between the 14 printed methane
residuals in that configuration was 5.13e-4. Compare the final observables
and inspect the path to convergence when evaluating a new platform.

## Elapsed time and memory

Measure monotonic wall time from process creation through termination
and obtain each process's maximum resident set size from Linux
`wait4`. The one-thread methane comparison used five fresh runs of
each binary. Run the candidate first in pairs 1 and 3, and the
baseline first in pairs 2, 4 and 5. Include initialization and I/O.

| Version | Median wall time (s) | Range (s) | Median peak RSS (KiB) |
| --- | ---: | ---: | ---: |
| Baseline | 6.221 | 6.220–6.415 | 274568 |
| Candidate | 6.158 | 6.103–6.988 | 274764 |

The timing ranges overlap. The change in median memory use is small.
These measurements do not establish an end-to-end speedup or a reduction
in peak memory. For a full 64³ grid on one rank, omitting two temporary
double arrays during the density FFT removes 4 MiB of storage in that
operation. Other phases may determine the peak.

With two MPI ranks and one thread per rank, the longest measured process
times were 20.839 and 18.999 seconds. The largest per-rank peak RSS values
were 248672 and 247196 KiB. These were single runs in separate allocations.
They include MPI initialization and cannot establish parallel efficiency.

## Mixing variants

Starting from `work/Methane.dat`, change only `scf.Mixing.Type`.
With one rank and one thread, both builds converged in 43 iterations
for RMM-DIISH, 18 for GR-Pulay, 12 for RMM-DIISV and 13 for RMM-DIISK.
RMM-ADIIS and Kerker did not converge within 100 iterations in either
build. With `scf.maxIter` increased to 500 and the criterion unchanged,
RMM-ADIIS converged in 110 and 109 iterations, respectively.
Kerker remained unconverged in both builds, with the same final printed
residual of 1.2138744e-5. Keep this case separate from converged reference
data.

## Limits of this comparison

The single-rank numerical checks cover orthogonal and repeated histories,
FFT indexing and a skew lattice. Tests of the tridiagonal transport solve
and slab boundary terms cover individual operations. Full device transport
and self-consistent slab calculations require separate validation. These
results do not set tolerances for other systems or compiler configurations.
