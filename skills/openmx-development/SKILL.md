---
name: openmx-development
description: Trace OpenMX CPU data dependencies, debug SCF and distributed solver failures, and assess the impact of a refactor across CLI, API and regression paths.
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

## Map the affected paths

Follow one value from its producer to the first consumer that observes
a change. Write down its physical units, owners, dimensions, indexing
and last valid step. Check a second caller before changing shared state.

- **Initialization.** [Input and setup](../../openmx4.0/source/readfile.c)
  include species data and initialization work. Trace the actual default
  and all later overrides before treating an input change as effective.
- **SCF.** Locate `Set_Hamiltonian` and the active eigensolver in `DFT.c`.
  Trace `DM[0]` and `EDM` into mixing, the [grid density](../../openmx4.0/source/Set_Density_Grid.c)
  and the final force calculation. The order of mixing and gridding
  depends on the mixed quantity. Check the final evaluation after SCF too.
- **Forces and stress.** Trace both observables through the relevant
  [grid](../../openmx4.0/source/force_grid.c), [projector](../../openmx4.0/source/force_projector.c)
  or [neutral-atom](../../openmx4.0/source/neutral_projector.c) derivative.
  Inspect [energy assembly](../../openmx4.0/source/Total_Energy.c)
  for the reported stress normalization, then follow
  [the ionic update](../../openmx4.0/source/MD_pac.c) and the output writer.
- **Output or interfaces.** Check the [public C declarations](../../openmx4.0/source/openmx_api.h),
  [build targets](../../openmx4.0/source/makefile) and consumers of a changed
  format. Match MPI and numerical libraries across caller and callee as
  described in the [API notes](https://www.openmx-square.org/openmx_man4.0/s71_5_notes.html).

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

## Narrow a failure

Reproduce the smallest failing case with matching input and data. Locate
the first difference by MD step, SCF iteration, spin and k point. Record
the active branch, array dimensions and any missing or nonfinite values.

| Symptom | Inspect first |
| --- | --- |
| Rank dependence | Global indices, ownership, communicator membership and collective order. Test uneven and empty partitions, including a caller's subcommunicator. |
| Thread dependence | Last writer, first reader and synchronization between them. |
| Invalid access | First invalid index against the allocated extent in a separate build with symbols. |
| Solver disagreement | Solver status, residuals and orthogonality. Compare subspaces for degenerate eigenvalues. |
| Failure on a later case | Array lifetime, retained workspaces and initialization across consecutive calls. |

## Define the change

- Search by the operation as well as its name. For a shared equation,
  keep its implementation and failure policy together. Preserve distinct
  metrics, boundary conditions and spin conventions at the call sites.
- For distributed grids, identify the contiguous axis and local extent
  before reusing a buffer. Trace reads after each FFT. A disposable input
  at one call site may be a retained history at another.
- Compute the position of each row from its index around an `omp simd`
  loop. Do not advance a pointer by the length of the loop: icx 2022.2.1
  drops that update for some lengths at `-O1` and above.
- Exercise the failing path and an unaffected path with the
  [regression guide](../../openmx4.0/tests/README.md). Check affected
  build targets and links. Follow the [contribution guide](../../CONTRIBUTING.md)
  to record the comparison and identify untested paths.
