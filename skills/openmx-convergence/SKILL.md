---
name: openmx-convergence
description: Design and assess OpenMX basis, integration-cutoff and Brillouin-zone convergence studies at fixed geometry. Compare energies and force components against an explicit reference.
---

# Test numerical convergence

Identify the observable and tolerance before changing the input. For an
energy difference, converge both physical states under matched settings
and check the difference itself. Fix the cell, geometry, electron count,
spin state, occupations and pseudopotentials. Keep the SCF uncertainty
small compared with the target accuracy.

## Plan one variable at a time

Order cases from the initial candidate to the reference. The following
example uses a fixed crystal structure. Values illustrate syntax.

```sh
python3 tools/openmx_convergence.py plan openmx4.0/work/Cdia.dat study \
  --cutoff 150 200 250 300
```

Choose one option per study.

- `--cutoff 150 200 250 300` varies the integration cutoff in Ry. Remove
  any fixed FFT mesh before planning. Several requests can yield the same
  mesh. Look at the actual grids. An increase in cutoff can move energy
  in either direction. See [integration grids](https://www.openmx-square.org/openmx_man4.0/s14_1_convergence.html).
- `--kgrid '3 3 3' '5 5 5' '7 7 7'` varies the Band mesh. Keep the
  generating convention fixed and consider parity, reciprocal lengths
  and the nonperiodic direction. A Gamma-only mesh can change the solver.
  See [sampling conventions](https://www.openmx-square.org/openmx_man4.0/s15_k-sampling.html).
- `--basis C=C5.0-s1p1 C=C5.0-s2p2d1` changes one species label.
  Verify that the chosen PAO files contain all requested channels.
  Check cutoff and k-point convergence again at the selected basis.

## Run and compare

The [planner](../../tools/openmx_convergence.py) in this unofficial fork
writes a new directory with `plan.json` and one `input.dat` per case.
It assumes the template runs in its own directory. Use `--data` to set
the actual database location. It launches no processes. Run each case
from its directory and save standard output as `run.std` alongside one
system `.out` file. Keep the executable and parallel settings fixed.
For an official distribution without these tools, use fresh copies and
apply the same one-variable comparison by hand.

```sh
python3 tools/openmx_convergence.py compare study \
  --energy-tol 0.0001 --force-tol 0.00001
```

In the JSON, `setting` gives the requested value along the sweep axis.
For a k-point sweep this is `scf.Kgrid`. The reported `grid` is the
actual real-space FFT mesh. `Dos.Kgrid` controls separate DOS sampling.

The JSON compares the absolute total energy difference for the whole
cell in Ha and the largest absolute Cartesian force difference in Ha/Bohr
with the final case. With tolerances, `first_consistent_case` identifies
the earliest nonreference case that passes together with every later
case. Exit 1 flags invalid, incomplete or incompatible data, or a lack
of an acceptable nonreference case. A passing suffix can still be
misleading if the reference is too coarse or multiple cases use the
same grid. Extend the series and test the target property directly.

Review the input checksums and output provenance. Compare atomic order,
coordinates, lattice and SCF outcomes. Check the
[final magnetic order](../openmx-magnetism/SKILL.md#identify-the-converged-state)
separately before accepting an energy or force plateau. A matching
input checksum alone cannot exclude stale outputs. Isolate any failed
calculation before interpreting numerical trends.

See [a carbon k-mesh study](../../docs/workflow-checks.md#electronic-convergence-at-three-different-k-meshes)
for a worked example.
