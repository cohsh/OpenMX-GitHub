---
name: openmx-transport
description: Set up OpenMX NEGF electrodes and a scattering region, audit lead matching, and interpret transmission, current and conductance at zero or finite bias.
---

# Set up and check OpenMX transport

Use the manual for the target release. The linked examples in this
unofficial fork form a matched OpenMX 4.0 chain calculation.

## Build a consistent device

1. Follow the [lead calculation](https://www.openmx-square.org/openmx_man4.0/s46_2_step1-leads.html).
   In [Lead-Chain.dat](../../openmx4.0/work/negf_example/Lead-Chain.dat),
   `NEGF.output_hks on` and `NEGF.filename.hks` save the electrode
   Hamiltonian and associated data. Converge each distinct periodic
   electrode with transport along lattice vector **a**. Verify the lead
   repeat length is sufficient to avoid coupling beyond adjacent cells.
2. Follow the [central-region setup](https://www.openmx-square.org/openmx_man4.0/s46_3_step2-negf.html).
   Inspect [NEGF-Chain.dat](../../openmx4.0/work/negf_example/NEGF-Chain.dat).
   Match the **b** and **c** vectors, boundary atom ordering and positions,
   species, basis, pseudopotentials and spin treatment. Set
   `scf.EigenvalueSolver NEGF` and resolve the left and right
   `NEGF.filename.hks.l` and `NEGF.filename.hks.r` files in the run directory.
   Reusing a single file requires equivalent electrodes.
3. Establish a zero-bias reference before the finite-bias sweep. The
   example requests 0.1 eV in `NEGF.bias.voltage`. Keep the input,
   electrode provenance and output of each bias point together.

## Interpret the output

Follow the [transport analysis](https://www.openmx-square.org/openmx_man4.0/s46_4_step3-trans.html).
Converge `NEGF.scf.Kgrid` and `NEGF.tran.Kgrid` separately. Both sample
the transverse plane. Record the transmission energy bounds, imaginary
broadening and `NEGF.tran.energydiv`. Refine the current integration step
separately for narrow features.

Read file headers before assigning columns. In the 4.0 collinear
[writer](../../openmx4.0/source/TRAN_Main_Analysis.c), each `.tranI_J`
refers to one transverse k point. The real energy in eV is relative to
the left lead chemical potential. Preserve both lead potentials and
the sign of the bias. Check k-point averaging and spin multiplicity
before comparing transmission with `.current` or `.conductance`.
Check that equilibrium current approaches zero as integration is refined.
