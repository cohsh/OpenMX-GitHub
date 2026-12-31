# CPU regression checks

Use a clean source tree and the same compiler, MPI, OpenMP and library
settings for all targets. See the [build guide](../../docs/openmx4.md) for
database restoration and example compiler flags.

See the [CPU comparison](../../docs/cpu-comparison.md) for a worked example
with odd and even grids, mixing variants, timings and memory measurements.
The [band and grid measurements](../../docs/band-performance.md) include
cases with longer elapsed times and changes in SCF iteration counts.

## Numerical checks

Run `make -C openmx4.0/source check` with the build settings used for OpenMX.
This target requires the numerical libraries but no PAO or VPS data.

- `test-lno` checks the generalized eigenproblem for the
  [local DC-LNO solver](../../docs/benchmarks.md#local-dc-lno-solves).
  It verifies residuals, overlap orthogonality, the Cholesky factor and
  input preservation across changes of size and conditioning. The
  [device checks](../../docs/benchmarks.md#optional-cuda-check) are optional.
- `test-schedule` checks MD interval boundaries, interpolation, invalid
  row counts, zero scaling intervals and incomplete pressure coverage.
- `test-cell` compares a skew cell metric rate with central differences.
  It checks the velocity contraction against an independently factored
  squared norm. It also checks a nonzero origin, reciprocal coordinates
  and wrapping at integer endpoints. Diagonal cells can conceal missing cross terms.
- `test-damping` compares the radial projector weight and slope with
  independent Bernstein polynomials. A sixth-order centered stencil
  with a step of 1/128 Bohr checks the derivative inside the transition.
- `test-bessel` projects a plane wave and its derivative onto Legendre
  polynomials by Gauss–Legendre quadrature. It checks both sides of the
  series and recurrence boundaries and the limiting values at the origin.
  The extra order used by the last derivative must also be initialized.
- `test-radial` checks polynomial values and slopes, the Coulomb tail,
  the inner quadratic continuation and the last interpolation interval.
  Include both the last node and its nearest floating-point predecessor.
  On the first momentum interval a PAO uses the continuation of the
  second segment. A nonlocal projector uses a reflected neighbor. The
  test uses unequal cubic slopes to distinguish these conventions.
- `test-spin` checks the antisymmetry, cyclic commutators and squared
  norms of the angular generators for s, p, d and f projectors. It also
  tests cancellation between the two angular channels.
- `test-dos` checks cumulative integration and tetrahedron interpolation.
  For the compiled converter, see the [DOS checks](../../docs/dos-validation.md).
- `test-cube` compares the cube value formatter with the `%*.3E`
  conversion of `printf` at width 13.
  It covers every decade with its neighbours, values next to rounding
  ties, signed zeros, nonfinite values and random bit patterns. It also
  checks the line breaks for lengths around a multiple of six.
- `test-fft` enumerates the modes of a periodic grid independently of the
  index conversion. It also checks the direction and sign of a wave vector
  for a skew reciprocal basis. The Nyquist mode of an even grid is negative.
- `test-pulay` compares the constrained solve with analytic solutions for
  orthogonal residuals. It checks singular histories, a zero residual,
  nonfinite data and the diagonal shift in Hamiltonian mixing.

## Radial transform restarts

Use the same database, compiler flags and thread count for both builds.
From the repository root, run the fixed GaAs spin-orbit case in a new directory.

```sh
python3 openmx4.0/tests/check_radial.py radial-runs \
  --exe openmx4.0/source/openmx --baseline ./openmx-base --threads 4
```

The candidate must reject `1DFFT.NumGridK 2`, `1DFFT.NumGridR 0` and
`1DFFT.EnergyCutoff -1` in separate runs with a diagnostic for each keyword.
The test then exchanges only the five radial tables between the two builds.
Each run starts without a saved charge density. A missing density restart
is expected. The test checks the converged state and observables against
the standard tolerances. It also checks zero padding, recovery of a short
nonlocal table and preservation of existing files with `scf.restart alloff`.
These binary tables do not identify their basis, pseudopotentials or grid.
Reuse them only for matching inputs and compatible binary representations.

## Atomic Hartree checks

The `test-force-density` executable also checks a one-point Coulomb
quadrature with unequal species weights. Opposite periodic images cancel
in the gradient and add in the stress tensor. The test changes the bond
length between evaluations and includes a rank with zero local atoms.

For a calculation with nonzero forces, compare the same input with
`scf.stress.tensor` on and off. Check SCF histories, total energy and
forces. At `level.of.stdout 2`, isolate `UH0` and the `force(7)` lines
from `<Total_Ene>`. These lines give the energy gradient in Ha/Bohr.
Negate it to obtain the physical force contribution.

For `openmx4.0/work/Methane_ED.dat`, OpenMX merges the temporary
`.DecE` file into the final `.out`. Compare two isolated run directories
with the same initial geometry, data and settings.

```sh
python3 tools/openmx_results.py compare reference candidate \
  --energy-tol 1e-9 --force-tol 1e-9 --ucore-uh0-tol 0
```

Zero tolerance here requires equality of the printed `Ucore+UH0`
column (six decimal places in Ha). The two contributions can cancel.
Use the [derivative tests](#force-and-stress-checks) to check signs and
magnitudes independently of agreement between builds.

For a [variable cell](#npt-regression), check that the lattice and
`UH0` change between the two silicon frames. Compare `UH0`, its
gradient and the stress tensor between builds at each step. A match
at the initial geometry alone cannot rule out reuse of stale distances.

## Local eigensystems

Run `make -C openmx4.0/source test-dc`, then execute
`openmx4.0/source/test-dc` after changing the conventional divide-and-conquer
solver. This optional check uses no atomic data. It constructs a metric with
known discarded modes and a Hermitian spin coupling with an analytic splitting.
It checks the projected residual, metric normalization, spin direction and
cache reuse. Cases at the cutoff distinguish equality from a discarded mode.

Compare each build against upstream separately for scalar and spinor
inputs. Keep the local region, basis, grid and thread count fixed within
each comparison. For spinors, check the spin vector on each
site, including nominally nonmagnetic sites. Repeat after a geometry update
to exercise overlap reconstruction. A successful projection test alone
does not establish SCF convergence or convergence in the local region.

## Grid redistribution

Build `make -C openmx4.0/source test-grid-exchange` and run the executable
on one and four MPI ranks. The directed ring distinguishes the sending
and receiving peers. Check empty, local, remote and mixed transfers for
both partitions, including repeated source indices. The initial density
uses both spin components even without polarization. The subsequent
nonmagnetic update copies the first component to the second. Verify the
two partial core densities separately in the halo.

## Contraction of grid orbitals

Build `make -C openmx4.0/source test-grid-pairs` and run it on one MPI
rank after changing the density or the force integral on the grid. The
test compares the density, the forces and the strain derivative with
direct sums for each spin treatment. Three atoms with one, four and eight
orbitals overlap on a periodic line and with their own images. Unequal
counts expose rows of a product that are read from the wrong position.

## Distributed FFT checks

The optional `test-fft-grid` target uses direct Fourier sums on grids
of at most 60 points. Run it after changes to the Poisson transforms,
grid partitioning or the SCF inverse transform.

```sh
make -C openmx4.0/source test-fft-grid
mpirun -np 1 openmx4.0/source/test-fft-grid
mpirun -np 4 openmx4.0/source/test-fft-grid
```

The four-rank run reverses communicator order and includes empty ranks
and a middle partition larger than the real-space output. Both runs
check mixed odd and even lengths, planar normalization, shared buffers,
preservation of distinct inputs and reuse after a grid change.

## Force and stress checks

Build `test-force-density` separately and run it with one MPI rank and
then four ranks. It checks that the local matrices still belong to the
caller, then checks every received block on a directed ring with unequal
orbital counts. Use more than two ranks to separate the source from
the destination. The cases include real and imaginary spin channels.
The spinor case invalidates one entry per received channel before
exchanging the same atoms through the second-shell map.

For an end-to-end check, run this from the repository root in a
single-rank environment. Use a new output directory. Omit `--baseline`
to check just the current executable. The example uses the supplied
DFT_DATA19 database and four OpenMP threads.

```sh
python3 openmx4.0/tests/check_consistency.py derivatives \
  --exe openmx4.0/source/openmx --baseline ./openmx-base --threads 4
python3 tools/openmx_results.py consistency derivatives/force
python3 tools/openmx_results.py consistency derivatives/stress
```

The [test](check_consistency.py) uses the two H₂ examples under
`force_example` and `stress_example` with `MD.Type nomd` and
`scf.maxIter 100`. It exercises both suite launchers, invalid arguments,
missing cases and an intentionally incomplete SCF calculation.
The baseline uses the direct `-forcetest2 0` or `-stresstest2 0` option
after the input path. Flag 0 enables every term in the diagnostic table.
The comparison limits between builds are 1e-9 for analytic components and
1e-7 for finite differences, in the corresponding units below.

| Output | Observable | Symmetric step |
| --- | --- | --- |
| `forcetest.result` | Negative energy derivative on atom 1 in Ha/Bohr | 0.0003 Bohr |
| `stresstest.result` | Energy derivative with respect to each strain component in Ha | 0.0001 |

The single-point stress printed by [Total_Energy.c](../source/Total_Energy.c)
already includes division by cell volume. Divide the strain derivative
by the **reference** volume in Bohr³ before comparing with that output.
For the stress check set `scf.stress.tensor on`. Keep force evaluation enabled.

The [results reader](../../tools/openmx_results.py) expects one record
and its matching `.std` file per directory. Keep `level.of.stdout` at
least 1. It checks the sequence and outcomes of the electronic solves,
including the older nine-solve force sequence. The current force check
uses one reference and six displacements. The strain check uses one
reference and eighteen distortions. Each displacement or strain can
break the symmetry of the reference structure.

Without `--tol`, `checked` means that the data passed the consistency
checks. Use `--tol` for a limit on the largest printed absolute difference
between analytic and numerical derivatives. Select it from convergence
tests for the system and the observable. The error can depend on the
displacement, basis, real-space grid, SCF threshold and electronic state.
Agreement between builds alone cannot establish the accuracy of a force.

### Compare forces at fixed electronic state

Independent SCF solutions can obscure a change in a derivative. The
[force replay test](force_replay.c) calls both force routines after
the same SCF solve and compares every component on the owning rank.
It restores the projector derivatives that the first call weights
in place. The program alternates call order across cases in a process.
This separates errors in the force evaluation from differences already
present in the electronic state. With stress enabled, the candidate
can also accumulate the neutral stress tensor during the force call.
Replay compares forces only. Check the tensor in a separate calculation
using the [derivative tests](#force-and-stress-checks). A reference that
shares projector routines with the candidate cannot independently
validate those routines.

Use a separate clean source tree at `f7f259b` for the reference, a
linker supporting GNU `--wrap` and a matching CPU build without
interprocedural optimization. Set `FORCE_REFERENCE` to the reference
tree's `openmx4.0/source` directory. Keep the same build variables as
for `openmx`. From the current source directory run

```sh
make test-force-replay FORCE_REFERENCE="$FORCE_REFERENCE"
```

Launch `test-force-replay` in place of `openmx` with profiling disabled.
For example, use the [eight-rank sequence](../../docs/profile-results.md#eight-rank-diagnosis)
with `-maketest -nt 2` in a fresh directory. Require a converged SCF
outcome and a `Force replay` line for each case. The reported
`max_delta` is the global maximum absolute difference before printing
the forces, in Ha/Bohr. Nonfinite differences and values above 1e-9 fail
the test. The two times are separate maxima across ranks in seconds.

Keep the host's stdout next to the generated `input_example` directory.
Use one distinct `System.Name` per file. From the repository root,
check the records, case order, embedded inputs and SCF outcomes with

```sh
python3 tools/openmx_results.py replay suite/rank-0.std --force-tol 1e-9
```

The reader expects the standard `-maketest` completion line. A smaller
limit can reject a completed run. A larger one cannot recover a run
that the executable stopped.

Use fixed structures with uncontracted orbitals. Avoid Hubbard U,
constraints, Zeeman terms and core holes. The test runs both derivatives
in one process and retains extra state. Use ordinary paired runs for
elapsed time and peak memory. Replay cannot validate SCF reproducibility,
the stress tensor or the physical accuracy of either implementation.

## Compare the C API and the command line

Build the `openmx` and `test-api` targets. Start from the repository root
and use fresh directories to keep restart files and outputs separate.
The example uses one MPI process and one OpenMP thread.

```sh
cd openmx4.0
mkdir cli-run api-run
cp work/Methane.dat cli-run/
cp work/Methane.dat api-run/
(cd cli-run && mpirun -np 1 ../source/openmx Methane.dat -nt 1 > run.std)
(cd api-run && mpirun -np 1 ../source/test-api Methane.dat > run.std)
grep -E 'SCF was|normally finished' cli-run/run.std api-run/run.std
grep -E '^[[:space:]]*Utot[.]' cli-run/met.out api-run/met.out
```

The API test passes a duplicate communicator and checks that MPI remains
active on return. It also checks rejection of a null path and a zero
thread count before starting the calculation.

## Compare a reference calculation

Use the same input, data, process count and thread count for both builds.
For a single case, place the input and its reference `.out` in a fresh
`input_example` directory below the run directory. Keep the generated
outputs outside that directory. Invoke `openmx -runtest -nt 1` in the run
directory. The `-maketest` command replaces reference outputs.

Check convergence and grid dimensions before interpreting differences.
For energies use Hartree and for atomic forces use Hartree per Bohr.
The report preserves the signed force sum comparison and also gives the
maximum absolute difference over individual Cartesian components. A zero
sum can hide opposing errors. The report gives measured differences and
does not impose a universal accuracy tolerance.

Use `work/unfolding_example/BCC_Fe_Perfect.dat` for a fixed odd grid of
27 points per axis. Use `work/GaAs.dat` for noncollinear spin with spin-orbit
coupling. Keep each case in its own run directory.

## Band reuse and MPI layout

The CPU band solver can retain unweighted eigenvectors through the
chemical potential search. For a fixed geometry and basis it can also
retain the orthonormalizing overlap transforms between SCF iterations.
Each new DFT loop starts with empty storage. A rank assigned only one
k point can use the original distributed-vector path.

`scf.Band.Cache.MiB` controls additional storage per MPI rank. The default
is 64 MiB. A value of 0 selects recomputation on the multiple-point path.
The solver prioritizes the vectors, which must fit for every local k point
on every rank. Remaining space holds the overlap transforms of the leading
local points. If any rank lacks space for its vectors, all ranks replay
their solves and use the budget for overlap transforms alone. A rank
without k points does not limit the others. Ranks agree on each collective
gather before matrix construction. This budget excludes the ordinary
solver workspace.

Use `work/Cdia.dat` with one rank and set `level.of.stdout` to 2. Run two
fresh cases with the cache set to 0 and 64. Compare the final observables
as above. Use `python3 tools/openmx_scf.py run.std` on each stdout file to
inspect `band_by_rank`. The solve count includes overlap and Hamiltonian
solves. A distributed solve appears on each participating rank, so adding
rank counts would overcount distinct problems. Solver time excludes
matrix assembly, back transformation and density construction.

Build `test-band` with the same settings as `test-api`. Run the executable
with one rank and then four, for example
`mpirun -np 4 ./openmx4.0/source/test-band`. The checks include a rank
with no assigned states, an asymmetric memory requirement, a vector
packing round trip, and the expected mesh weights. The storage checks
also cover a budget that holds only some transforms and a rank without
k points. The spinor assembly check compares the four noncollinear
matrix builders with a reference in global coordinates. It uses row,
column and square process grids with unequal block sizes, including a
rank without input columns. The Bloch sum check assembles two matrices
in one pass and then adds an imaginary term, for two species with
interleaved periodic images. It compares every stored element with a
direct sum over the neighbor lists. The density test
compares an explicit complex sum over seven periodic images against
four ordered atom-pair contractions. It includes unequal orbital counts,
interleaved images, a padded stride and an empty state range. Repeat
with one and two OpenMP threads. The second projection adds to an
existing density with a different weight and omits the optional outputs.
The occupation test sets `empty.occupation.flag` and checks that an explicitly
emptied state leaves higher occupied states in both collinear and spinor
density sums. No database is needed for these checks.

For a complete calculation, include the magnetic BCC Fe and spin-orbit
GaAs inputs from the standard suite. Compare site moments and forces
as well as energies. The collinear band solver rejects `empty.states.flag`
because it lacks the orbital population arrays required by that option.

## XMCD spin constraint across ranks

Use [Mol_MnO_NC.dat](../work/Mol_MnO_NC.dat) to exercise the
[spin penalty](../source/Set_XMCD_penalty.c) for a neighbor owned by
another MPI rank. Keep the noncollinear spin, spin-orbit coupling and
cluster solver settings. Use separate directories and the same database
and executable throughout.

1. Set `XANES.gs.fileout on` and run the ground state to convergence on
   one rank with two threads. Save `mol_mno_nc.lcao`.
2. Start again from the original input. Add `XANES.gs.file mol_mno_nc.lcao`
   and `XMCD.calc on`. Copy the same ground-state file into both run
   directories. A collinear file lacks the required Cartesian spin vector.
3. Run with one and two ranks, both with `-nt 2`. Keep one rank-zero
   `.std` file and the merged `.out` in each directory. Compare the
   results and inspect the site moments in the same atom order.

```sh
python3 tools/openmx_results.py compare one two --energy-tol 1e-9 --force-tol 1e-9 --spin-tol 1e-8
```

The limits apply to the total energy in Ha, force components in Ha/Bohr
and total spin moment in μB. Check each atomic spin component separately
within 1e-8 μB. This test covers the constraint during SCF. An absorption
spectrum requires separate validation.

At [6b4bfab](https://github.com/cohsh/OpenMX-GitHub/commit/6b4bfab6acd083a393691df08aedaa93c124d32a),
both runs converged in 30 iterations on a 70³ grid. The energy differed
by 9.95 × 10⁻¹³ Ha and the maximum force difference was 1.99 × 10⁻¹⁰
Ha/Bohr. Total and site spin moments agreed at the printed precision.

## Closest Wannier functions

Run this single-rank test in a new directory with one library thread.

```sh
python3 openmx4.0/tests/check_cwf.py guides --exe openmx4.0/source/openmx --threads 2
```

The test checks atomic and molecular guide selections and rejects simultaneous
orbital optimization. It compares the spin-restricted and spin-balanced
collinear solutions for diamond using the same LSDA functional and
a 1 × 1 × 3 band mesh centered at Γ and, separately, the cluster solver.
Within each pair, the calculations must converge
to zero moment and agree within 10⁻⁸ Ha in energy and 10⁻⁸ Ha/Bohr in
forces. All 26 populations in the molecular-orbital guide table must
agree within 10⁻⁷ and the table must contain nonzero weights. This
symmetry check detects carryover between
successive spin sums. It does not test a magnetic ground state.

### Parallel checks at [fde0d90](https://github.com/cohsh/OpenMX-GitHub/commit/fde0d90f0f95459c5b2b7c4044380b7f5514dee0)

With GCC and GNU Fortran 8.5.0, Intel MPI 2021.9 and oneMKL 2023.1,
repeat the collinear band input `guides/cwf/input.dat` in separate
directories at two and four MPI ranks with two OpenMP threads per
rank. Keep one library thread. Compare each result to the single-rank
run using the same population and electronic checks. All three runs
converged in 14 SCF samples. The largest absolute population differences
were 1.06 × 10⁻⁹ and 7.67 × 10⁻¹⁰, respectively.

The [six force replays](../../docs/force-performance.md#eight-rank-force-replay)
against the routines at `f7f259b` gave zero component differences at
eight ranks and two threads per rank. The two coarse GaAs solutions
took 25 and 27 SCF samples. Agreement at fixed density leaves the
earlier discrepancy between independent solutions unresolved.

## NPT regression

Start from `work/Si_NPT_VS_PR.dat` and `work/Si_NPT_VS_WV.dat`. The
following short checks exercise time stepping. They cannot establish
equilibration or the accuracy of an ensemble average.

1. Use fresh directories and identical startup conditions. For a smoke
   test, set `MD.maxIter` to 2, `scf.Kgrid` to `2 2 2` and
   `level.of.fileout` to 1. Keep the pressure and temperature controls.
2. Test the corresponding `NPT_NH_PR` and `NPT_NH_WV` methods using the
   same initial structures. Change the temperature schedule to a row
   count of 1 followed by `500 1000` for step and target temperature.
   Omit the velocity-scaling interval and ratio for these two methods.
3. Check both SCF outcomes, finite step records in `.npt.ene`, cell
   volumes, temperatures, energy and forces. The velocity-scaling and
   Nosé–Hoover tables have different headers. See the
   [trajectory checks](../../skills/openmx-md/SKILL.md).
4. For an invalid case, change `MD.maxIter` to 501 on the unmodified
   Parrinello–Rahman example. Its pressure schedule ends at 500.
   The executable should reject this before the first electronic solve.

A Wentzcovitch trajectory can change when the time derivative of the
cofactor metric has off-diagonal components. The kinetic term in the
energy report includes the corresponding cross terms in the lattice
velocities. Both Nosé–Hoover variants include the thermostat contribution
in the reported Hamiltonian. Compare the individual terms when examining
differences with earlier builds.

### Trajectory and restart velocities

For the silicon Parrinello–Rahman case above, set `MD.maxIter` to 1 and
add an `MD.Init.Velocity` block. Give odd-numbered atoms the velocity
(100, −200, 350) m/s and even-numbered atoms its negative. Use one row
per atom with the index first. Check the first frame of the `.md` file
against these initial values. Columns 8–10 include only five decimal
places in m/s. Compare the remaining numeric fields as numbers so that
the sign of a printed zero cannot cause a false failure.

Copy the regenerated input ending in `#` to a fresh case, retain the
completed step number and set `MD.maxIter` to 2. For this test disable
the electronic restart to isolate the state in the regenerated input.
Compare the velocities of the resumed frame with the new
`MD.Init.Velocity` block, allowing for rounding in the trajectory.
This checks transfer of ionic velocities only. Validating a full restart
also requires the electronic state, lattice velocities, barostat and
thermostat state, as applicable.

## Rank timing regression

Build `test-profile` with the same MPI toolchain as the executable.
The test reverses communicator rank order, sets known stage times and
records two consecutive cases. Run in a fresh directory. The example
assumes a system that supports this MPI launcher.

```sh
make -C openmx4.0/source test-profile
mkdir profile-test
(cd profile-test && mpirun -np 4 ../openmx4.0/source/test-profile)
(cd profile-test && python3 ../openmx4.0/tests/check_profile.py 4)
```

The checker verifies the rank-local DFT remainder, tie handling, per-rank
call counts, cache peaks and reset behavior. See the
[profiling guide](../../docs/profiling.md) for real calculations and
the distinction between process high-water marks and allocation sizes.
