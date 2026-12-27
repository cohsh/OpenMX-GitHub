---
name: openmx-build
description: Build the OpenMX CPU executable or C API, diagnose compiler and library mismatches, and verify database discovery with a small calculation.
---

# Build OpenMX on a CPU system

Identify the source root, release and patch level before choosing commands.
For this unofficial fork, use the [CPU build guide](../../docs/openmx4.md)
for the supported tree layout, checksums, restore procedure and example
flags. An official archive may already contain the database and binaries.
Use its own makefile and patch instructions.

## Select a target and toolchain

- Inspect the active definitions of `CC`, `FC`, `LIB`, `LIBELPADIR` and
  `DESTDIR` in `source/makefile`. Check the expanded command for the requested
  target with a make dry run. Record command-line overrides.
- Match C and Fortran MPI wrappers, launcher, ScaLAPACK and BLACS to the
  same MPI implementation. Check the BLAS integer ABI against
  `lapack_prototypes.h`. Keep one OpenMP runtime in the link.
- For the command line, build `openmx`. Inspect `install` before using it
  because it can copy into the example directory. For the C API, look
  for `openmx_api.h` and `api`. Use separate clean build directories for
  incompatible compiler flags, including changes in interprocedural
  optimization or position-independent code.

## Diagnose the earliest failing stage

- A missing Fortran module during a parallel build warrants a serial
  reproduction from clean sources. Identify the module producer and its
  prerequisites before changing the dependency graph.
- For unresolved symbols, inspect the final link command and the first
  unresolved name. Distinguish the Fortran runtime, FFTW, BLAS, MPI and
  bundled eigensolver objects. The compiler wrapper used at link time matters.
- For startup failures, establish a working MPI launch in the intended
  allocation and check the runtime libraries of the actual executable.
  A one-rank run alone cannot validate interprocess communication.
- For absent orbitals or potentials, resolve `DATA.PATH` from the run
  directory and match the species entries to the installed PAO and VPS
  files. Keep the database version fixed for a comparison.

Run the smoke case from the guide or an equivalent input supplied with
the target release. Preserve the input, executable identity, build log,
runtime settings, stdout and output files. Verify the SCF outcome.
