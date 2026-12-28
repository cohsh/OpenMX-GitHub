---
name: openmx-wannier
description: Construct and validate OpenMX closest or maximally localized Wannier functions, diagnose projection and energy-window choices, and compare interpolated bands.
---

# Validate an OpenMX Wannier representation

Identify the target orbitals, energy interval and spin treatment. Inspect
the parent bands or DOS before choosing the subspace. The examples here
are from this unofficial fork of OpenMX 4.0.1. Match keyword support to
the target release.

## Choose the construction

- For [closest Wannier functions](https://www.openmx-square.org/openmx_man4.0/s47_1_1_pao-guiding.html),
  use [GaAs-CWF1](../../openmx4.0/work/cwf_example/GaAs-CWF1.dat) as an
  example of `CWF.Calc on` with AO guides. Match the selection flags
  to each species' actual basis. The 4.0.1 reader accepts Cluster or
  Band with `scf.Generation.Kpoint GCenter` and odd SCF grid dimensions.
  Record the guide count, window function and disentanglement range.
  For MO guides, number groups consecutively from one and check that
  each selection fits its group basis. This fork rejects simultaneous
  orbital optimization because the guide indices assume primitive shells.
  Use the [spin-balance regression](../../openmx4.0/tests/README.md#closest-wannier-functions)
  for a nonmagnetic control.
  Compare the distance measure `DM_func.` at the same normalization.
- For [maximally localized Wannier functions](https://www.openmx-square.org/openmx_man4.0/s47_2_1_generation.html),
  inspect [GaAs](../../openmx4.0/work/wf_example/GaAs.dat). Set
  `Wannier.Func.Calc`, `Wannier.Func.Num`, the outer window and
  `Wannier.Kgrid`. Check that each k point supplies enough states in
  the outer window and that any frozen inner window fits the subspace.
  With `Wannier.Initial.Guess on`, supply the requested number of
  projectors and specify their coordinate units. Recompute overlaps if
  the new outer window extends beyond the stored one. Check spread and
  disentanglement convergence separately from SCF convergence.

## Check interpolation

Compare the parent `.Band` with `.CWF.Band` or `.Wannier_Band` when
interpolation is enabled. Convert each in its own directory since
`bandgnu13` removes the final extension and can reuse an output name.
Use the same path, reciprocal basis, energy zero and spin convention.

Check held-out k points and the requested energy range. At crossings
compare matched sets of levels and orbital character. Report the largest
deviation and its location. A small spread or distance measure alone
cannot establish that the bands are accurate.
