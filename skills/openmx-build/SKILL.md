---
name: openmx-build
description: Build the OpenMX executable or C API, check MPI and numerical libraries, and configure optional CUDA for DC-LNO or real-space grids.
---

# Build OpenMX

Identify the source root, release and patch level before choosing commands.
For this unofficial fork, use the [CPU build guide](../../docs/openmx4.md)
for the supported tree layout, checksums, restore procedure and example
flags. An official archive may already contain the database and binaries.
Use its own makefile and patch instructions.

For local DC-LNO solves or orbital grids, follow the [optional CUDA check](../../docs/benchmarks.md#optional-cuda-check).
A CPU build needs no CUDA libraries.

## Diagnose the selected environment

From this fork's root run [the static build diagnostic](../../tools/openmx_build.py)
in the environment intended for compilation.

```sh
python3 tools/openmx_build.py --source openmx4.0/source --json
```

Omit `--json` for text. For a separate distribution, set `--source` to its source directory.
Supply the actual command-line make overrides via `--cc`, `--fc`, `--lib`
and `--mklroot`. Pass a link option string beginning with a dash using
`--lib='…'`. Use `--launcher` for the program name only.

The diagnostic reads simple assignments and checks files without running
the makefile, compiler, launcher or installed libraries. It recognizes
Linux and macOS search conventions. Wrapper-provided flags, SDK paths,
computed make expressions and cross-compilers can leave gaps.

- `error` signals a missing requested tool, incomplete tree or explicit
  conflict. Check the active configuration and rerun. The exit code is 1.
- `review` signals insufficient evidence. For example, generic MPI wrapper
  names may hide the implementation, and BLACS can be bundled with ScaLAPACK.
- `observed` describes a file or label found. Both this and `review` exit
  with 0. Establish compatibility with an actual build and run.

## Select a target and toolchain

- Inspect the active definitions of `CC`, `FC`, `LIB`, `LIBELPADIR` and
  `DESTDIR` in `source/makefile`. Check the expanded command for the requested
  target with a make dry run only in a trusted tree. Makefile expressions
  may execute during a dry run. Record command-line overrides.
- Match C and Fortran MPI wrappers, launcher, ScaLAPACK and BLACS to the
  same MPI implementation. Check the BLAS integer ABI against
  `lapack_prototypes.h`. Keep one OpenMP runtime in the link.
- For the command line, build `openmx`. Inspect `install` before using it
  because it can copy into the example directory. For the C API, look
  for `openmx_api.h` and `api`. Use separate clean build directories for
  incompatible compiler flags, including changes in interprocedural
  optimization or position-independent code.

Consult the [4.0 library requirements](https://www.openmx-square.org/openmx_man4.0/s4_1_required-libraries.html)
and [wrapper hints](https://www.openmx-square.org/openmx_man4.0/s4_8_hints-installation.html).
For Open MPI, inspect a trusted wrapper's `--showme:compile` and
`--showme:link` output. The [oneAPI FFTW3 interface](https://www.openmx-square.org/openmx_man4.0/s4_5_fftw3.html)
can provide the required symbols without a separate `-lfftw3`.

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
- For absent orbitals or potentials, check the
  [launch directory and database](../openmx-input/SKILL.md#generate-and-inspect-a-case)
  and [species headers](../openmx-basis/SKILL.md#match-the-species-and-files).

Run the smoke case from the guide or an equivalent input supplied with
the target release. Preserve the input, executable identity, build log,
runtime settings, stdout and output files. Verify the SCF outcome.
