# CPU regression checks

Use a clean source tree and the same compiler, MPI, OpenMP and library
settings for all targets. See the [build guide](../../docs/openmx4.md) for
database restoration and example compiler flags.

See the [CPU comparison](../../docs/cpu-comparison.md) for a worked example
with odd and even grids, mixing variants, timings and memory measurements.

## Numerical checks

Run `make -C openmx4.0/source check` with the build settings used for OpenMX.
This target requires the numerical libraries but no PAO or VPS data.

- `test-fft` enumerates the modes of a periodic grid independently of the
  index conversion. It also checks the direction and sign of a wave vector
  for a skew reciprocal basis. The Nyquist mode of an even grid is negative.
- `test-pulay` compares the constrained solve with analytic solutions for
  orthogonal residuals. It checks singular histories, a zero residual,
  nonfinite data and the diagonal shift in Hamiltonian mixing.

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
