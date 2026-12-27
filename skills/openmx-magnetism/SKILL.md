---
name: openmx-magnetism
description: Prepare and compare magnetic states in OpenMX, including collinear order, noncollinear orientations, spin-orbit coupling and Mulliken spin moments.
---

# Compare magnetic states in OpenMX

Start with the magnetic cell, charge, proposed ordering and observable.
Use the [spin input reader](../../openmx4.0/source/Input_std.c) in this
unofficial fork or the corresponding file in the target release.

## Select a representation

- For collinear order, inspect [FeBCC](../../openmx4.0/work/large_example/FeBCC.dat).
  With `scf.SpinPolarization on`, columns 6 and 7 of each atom row give
  initial up and down populations. Check their sum against the intended
  valence. To reverse a sublattice, exchange the populations on those
  sites while preserving the sum. Confirm the cell can represent the order.
- For [noncollinear DFT](https://www.openmx-square.org/openmx_man4.0/s37_ncl-dft.html),
  use `scf.SpinPolarization NC`. Columns 8–9 and 10–11 give the spin and
  orbital polar and azimuthal angles in degrees. Column 12 participates
  in the constraint setup. Check the global constraint settings as well.
  The reader swaps the populations and reverses both axes when the down
  population exceeds the up population. Avoid a second reversal.
- For [spin-orbit coupling](https://www.openmx-square.org/openmx_man4.0/s38_1_full-rel.html),
  check the fully relativistic pseudopotentials, the NC atom layout
  and `scf.SpinOrbit.Coupling on` together. The
  [GaAs example](../../openmx4.0/work/GaAs.dat) illustrates the syntax.

## Identify the converged state

Compare independent starts with the same cell, basis, pseudopotentials,
sampling, temperature and numerical thresholds. Separate restart files.
Verify SCF convergence before ranking energies. For different magnetic
cells, normalize energies to the same composition and resolve differences
against the numerical uncertainty.

Read final site populations, moments and angles from the Mulliken section
of the system output. Check sublattice signs even when the total moment
vanishes. For NC states compare vectors in a common frame. Directions of
nearly zero moments are ill-defined. Label spin moments in μB using the
OpenMX convention, whose sign is opposite to the physical electron magnetic
moment. Keep orbital moments separate.
