---
name: openmx-geometry
description: Set up or troubleshoot OpenMX geometry and variable-cell optimization, apply atomic and lattice constraints, and check forces, stress and stationarity.
---

# Relax an OpenMX structure

Start with a converged single point at the initial geometry. Inspect the
cell orientation, periodic images and interatomic distances. Record the
electronic state, basis, pseudopotentials, grid and k mesh. Resolve any
unconverged SCF step before trusting its ionic update.

## Choose what can move

- **Fixed cell.** Start from [methane EF](../../openmx4.0/work/geoopt_example/Methane_EF.dat).
  In OpenMX 4.0, `MD.Type Opt` selects steepest descent. For EF or RF, set
  `MD.Opt.StartDIIS` explicitly when the initial steepest descent phase
  matters. The input reader and the example comments can give different
  defaults. See [optimizer selection](https://www.openmx-square.org/openmx_man4.0/s18_2_ef-bfgs-rf.html).
- **Fixed atoms or components.** Supply one indexed row per atom, in
  coordinate order, in the [`MD.Fixed.XYZ` block](https://www.openmx-square.org/openmx_man4.0/s18_4_constraints.html).
  A flag of 1 fixes that Cartesian component. Report constraint forces
  separately from the residuals on free components.
- **Variable cell.** Check [the release restrictions](https://www.openmx-square.org/openmx_man4.0/s19_1_overview.html).
  Version 4.0 documents collinear cell optimization without DFT-D2 or D3.
  Its [input reader](../../openmx4.0/source/Input_std.c) also rejects stress
  with orbital optimization or the full local DFT+U projector.
  For RFC5, [`MD.Fixed.Cell.Vectors`](https://www.openmx-square.org/openmx_man4.0/s19_3_lattice-constraints.html)
  takes three rows in lattice-vector order and three Cartesian flags per row.
  Check that any vacuum direction stays fixed where intended.
- **Applied pressure.** The [silicon example](../../openmx4.0/work/Si8-pV.dat)
  uses positive compressive pressure in GPa. At fixed hydrostatic pressure,
  track the [enthalpy](https://www.openmx-square.org/openmx_man4.0/s19_4_enthalpy-opt.html)
  and volume as well as the energy.

## Decide whether the relaxation succeeded

In this fork, `python3 tools/openmx_results.py show RUN_DIR` checks
termination, SCF convergence and final energy for exit status 0.
For a relaxation, also require `geometry_converged: true` and inspect the
last accepted step. Reaching the iteration limit can still produce final
coordinates. See [the stopping logic](../../openmx4.0/source/MD_pac.c).
Compare the optimizer's reported
force or cell gradient with `MD.Opt.criterion` in Ha/Bohr. Maximum
Cartesian component, atomic force norm and gradient of a cell vector
are distinct measures. For cell optimization check both the free
atomic and cell degrees of freedom.

Use `scf.stress.tensor on` to request [stress at fixed geometry](https://www.openmx-square.org/openmx_man4.0/s19_2_stress-tensor.html).
The 4.0 CPU tensor printed to standard output is already divided by
volume, in Ha/Bohr³. Keep it separate from the lattice-vector gradient.

## Investigate a stalled or surprising result

If forces fluctuate, repeat the same geometry with tighter electronic
convergence, then check the basis and integration grid independently.
For a suspicious component, compare the force with the negative central
energy difference per displacement along a free coordinate. Vary the
displacement and keep the mesh, occupations and electronic state
consistent. For a strain check, hold fractional coordinates fixed and
use the reference volume to convert the strain derivative to stress.
Use the [force and stress checks](../../openmx4.0/tests/README.md#force-and-stress-checks)
for the supported finite-difference reports. The `consistency` command
compares forces on atom 1 in Ha/Bohr or strain derivatives in Ha,
before volume normalization. Inspect all electronic outcomes.
A stationary geometry can be a saddle point. Check the response to
small perturbations or use a vibrational analysis before claiming a minimum.
