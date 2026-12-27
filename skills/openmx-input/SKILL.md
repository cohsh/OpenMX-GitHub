---
name: openmx-input
description: Prepare or audit OpenMX input files for molecular or periodic CPU calculations, including species, units, spin, grids, solvers and restart isolation.
---

# Prepare an OpenMX input

Start with a small input in the target release matching the intended
boundary conditions and electronic state. This unofficial fork includes
a [molecule](../../openmx4.0/work/Methane.dat), a
[periodic crystal](../../openmx4.0/work/Cdia.dat) and a
[noncollinear example](../../openmx4.0/work/GaAs.dat).
Treat example settings as starting points for convergence tests.

## Check the physical specification

1. Establish the cell, coordinate convention, species, charge, magnetic
   state and intended observable. Preserve unknown physical choices as
   explicit open questions. Record any coordinate conversion and units.
2. Check `Species.Number` against the entries in
   `Definition.of.Atomic.Species`. Match every atom label to one entry
   and verify its basis and pseudopotential in the selected database.
3. Check `Atoms.Number`, consecutive atom indices, block terminators,
   `Atoms.SpeciesAndCoordinates.Unit` and `Atoms.UnitVectors.Unit`.
   For fractional coordinates, verify a known interatomic distance after
   conversion using the actual cell vectors. Inspect spin occupations
   and any extra noncollinear fields in a matching release example.
4. Choose the boundary treatment and solver together. Distinguish
   `scf.Kgrid` for Brillouin-zone sampling from the real-space FFT mesh.
   If `scf.Ngrid` is fixed, verify all three dimensions against the
   factors allowed by that release. Confirm the actual grid in the output.

## Check the run contract

Consult the release manual and the keyword readers in `Input_std.c`
for accepted spellings, defaults and compatibility restrictions. Use a
unique `System.Name` and a fresh run directory. Resolve `DATA.PATH`
there. Keep restart data separate unless the task explicitly requires
continuation.

Report the changes relative to the starting example and the evidence
for each choice. For convergence studies, vary one numerical parameter
at a time and track the requested observable in its physical units.
