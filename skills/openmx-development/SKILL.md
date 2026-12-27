---
name: openmx-development
description: Trace an OpenMX CPU calculation from its entry point to a numerical kernel, identify shared state, and plan a focused fix across CLI, API and regression paths.
---

# Trace and change an OpenMX calculation

Locate the target release's `source` directory. The links below refer to
this unofficial fork. Trace the actual caller in the selected revision
before choosing an edit location.

## Follow one observable

| Question | Start here | Check next |
| --- | --- | --- |
| Who owns MPI and the calculation loop? | [CLI](../../openmx4.0/source/openmx.c), [C API](../../openmx4.0/source/openmx_api.c) | [Shared driver](../../openmx4.0/source/openmx_run.c), if present. Older distributions may repeat the loop in each entry point. |
| Where is a keyword interpreted? | [Input reader](../../openmx4.0/source/Input_std.c) | Follow the assigned variable into defaults, restart handling and live updates. |
| Which SCF path is active? | [DFT](../../openmx4.0/source/DFT.c) | Follow the solver and mixing switches for the actual spin and boundary conditions. |
| Who owns an array? | [Declarations](../../openmx4.0/source/openmx_common.h) | Trace allocation, initialization, redistribution and release. Check each lifetime across consecutive cases. |
| Which result is compared? | [Regression driver](../../openmx4.0/source/Runtest.c) | Trace the output key to its writer. Check precision, units and the MD step represented. |

## Trace a band solve

For the CPU band solver, follow the
[collinear](../../openmx4.0/source/Band_DFT_Col.c) or
[noncollinear](../../openmx4.0/source/Band_DFT_NonCol.c) caller into
[the shared solver](../../openmx4.0/source/band_solver.c). Look for
`band_prepare` and `band_release` to determine the lifetime of stored data.
An overlap transform may survive an SCF step at fixed geometry. A
Hamiltonian eigenvector must be recomputed for the next Hamiltonian.
Check where occupations are applied in place before retaining a vector.

Keep process-grid initialization, eigensolver selection and basis
transformations in the shared implementation. Distinguish the orbital
and spinor descriptors when tracing a distributed matrix. Inspect
the actual solver calls in both the stored and replayed paths.

## Define the change

- Reproduce the issue with the smallest matching input. Record the first
  point of disagreement, including dimensions and the active branch.
- Search by the operation as well as its name. For a shared equation,
  keep its implementation and failure policy together. Preserve distinct
  metrics, boundary conditions and spin conventions at the call sites.
- For distributed grids, identify the contiguous axis and local extent
  before reusing a buffer. Trace reads after each FFT. A disposable input
  at one call site may be a retained history at another.
- For MPI changes, compare communicator membership and collective order
  on every branch, including ranks with no local data. A library caller
  may supply a communicator smaller than the launcher's world.
- Check all affected build targets, tests and links. Use
  [the contribution guide](../../CONTRIBUTING.md) to record the comparison.
  Identify any paths that were only inspected.
