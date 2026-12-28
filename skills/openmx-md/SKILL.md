---
name: openmx-md
description: Prepare or assess an OpenMX molecular dynamics trajectory, select ensemble controls, and diagnose temperature spikes, cell instability or energy drift.
---

# Run and assess molecular dynamics

Establish the ensemble, initial state, constraints and physical duration.
Use `MD.TimeStep` in fs and check the actual time span in the output.
Keep the initial cell, positions, velocities and masses for reproducible
comparisons. In OpenMX 4.0, [initial velocities](https://www.openmx-square.org/openmx_man4.0/s20_8_initial-velocities.html)
in `MD.Init.Velocity` use m/s and one indexed row per atom in input order.
Check velocities along fixed directions and any center-of-mass correction.

## Select an ensemble

- [NVE](https://www.openmx-square.org/openmx_man4.0/s20_1_nve.html) is useful
  for diagnosing integration and electronic convergence errors at fixed cell.
- For NVT, match the `MD.TempControl` row format to the method. After
  the row count, [velocity scaling](../../openmx4.0/work/Gly_VS.dat) uses
  step, scaling interval, target K and scaling ratio.
  [Nosé–Hoover](../../openmx4.0/work/Gly_NH.dat) uses step and target K
  with `NH.Mass.HeatBath` supplied separately. Check schedule coverage.
  The [velocity-scaling manual](https://www.openmx-square.org/openmx_man4.0/s20_2_nvt-vs.html)
  describes a return to NVE after the last control step.
- For NPT, check the [stress restrictions](../openmx-geometry/SKILL.md)
  first. The [silicon example](../../openmx4.0/work/Si_NPT_VS_PR.dat) uses
  `MD.CellPressureControl` with steps and pressures in GPa. Record the
  barostat mass and the degrees of freedom of the cell. Cover every
  step with the pressure schedule, including any extension of a run.
  This fork checks coverage through `MD.maxIter` before starting NPT.
  Each control block has room for 29 rows in this version. Check that
  steps increase, that scaling intervals are positive integers and
  that the row count matches the table. For NPT with Nosé–Hoover,
  extend the temperature schedule through the last step as well.
  On a Wentzcovitch restart preserve the initial `NPT.WV.F0` metric
  and set the original barostat mass explicitly. The default mass
  depends on cell volume. Restore the lattice velocities and any
  thermostat variables from the same step.

## Interpret the trajectory

Confirm the [SCF outcome](../openmx-scf/SKILL.md) at each step. Separate
restart segments, ramps and equilibration from the interval being analyzed.
Check step and time continuity and inspect periodic wrapping before
inferring jumps in position. NPT output can omit the final
`<coordinates.forces>` block. For a [two-step regression](../../openmx4.0/tests/README.md#npt-regression),
match the `.md` frames by time and atom order. Check `scf_conv` and
compare all nine `Cell_Vectors` entries in Å before comparing forces.
Equal volumes alone can conceal shear.

The [trajectory writer](../../openmx4.0/source/iterout.c) records positions
in Å in atom columns 2–4, forces in Ha/Bohr in 5–7 and velocities in m/s
in 8–10. Earlier builds can write zero placeholders for NPT velocities.
Compare the first frame with known initial velocities before interpreting
kinetic data. Use the restart file for full-precision state transfer.

For OpenMX 4.0, read [the energy writer](../../openmx4.0/source/iterout_md.c)
when identifying columns. Indices below start at one.

| File | Quantities |
| --- | --- |
| `.ene` | Step 1, time 2 (fs), nuclear kinetic energy 14, DFT energy 15, sum 16 (Ha), target and measured temperatures 18 and 19 (K), Nosé–Hoover Hamiltonian 22 (Ha) |
| [`.npt.ene`](https://www.openmx-square.org/openmx_man4.0/s20_6_npt-vs-pr.html) for NPT_VS_PR | Read the file header. Time 2 (fs), volume 3 (Bohr³), temperature 4 (K), mean diagonal stress 5 (GPa) |

For NPT with Nosé–Hoover, inspect the header separately. These tables
omit the time column. The volume precedes the cell update and the
velocity-scaling temperature precedes the rescaling operation.

For NVE, inspect the range and fitted drift of column 16 over the chosen
interval. Report Ha per atom per ps and the printed precision. Repeat
from the same initial state with half the time step for the same duration.
Then tighten SCF convergence independently. A sudden excursion warrants
checking the corresponding forces, SCF history and shortest separation.

For NVT or NPT, compare block averages and fluctuations with the target
schedule. Check the temperature convention for constrained systems in
[`MD_pac.c`](../../openmx4.0/source/MD_pac.c). A thermostat exchanges
energy with the nuclei. For [Nosé–Hoover](https://www.openmx-square.org/openmx_man4.0/s20_3_nvt-nh.html)
at constant target temperature, inspect column 22 for drift. For NPT
also check cell volume and shape for sustained oscillations. Column 5
of the NPT_VS_PR table omits the ionic kinetic term used by the barostat.
Include that term before comparing with the prescribed pressure.
