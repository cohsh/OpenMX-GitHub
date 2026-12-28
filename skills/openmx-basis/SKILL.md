---
name: openmx-basis
description: Select and validate OpenMX PAO and VPS pairs, interpret orbital multiplicities and contraction, and isolate basis sensitivity from pseudopotential and grid effects.
---

# Choose an OpenMX basis

Identify the target observable, electronic state, exchange-correlation
functional and database release. For OpenMX 4.0, consult the element
benchmarks and the [Database 2019 basis tables](https://www.openmx-square.org/openmx_man4.0/s12_3_basis-db2019.html).
Start from a documented choice for the exact potential and test the
property of interest in the actual chemical environment.

## Match the species and files

Each species row supplies a label, a PAO specification and a VPS stem.
The label can distinguish different sites of one element. Check
`C5.0-s2p2d1` by finding `PAO/C5.0.pao` and counting two radial s
functions, two radial p functions and one radial d function. Including
magnetic components gives 13 spatial orbitals per atom. The numerical
integration cutoff and the PAO cutoff radius control different errors.

Follow the [input example](../openmx-input/SKILL.md#generate-and-inspect-a-case)
with `--basis C=C5.0-s2p2` in place of the k-grid change to remove the
d shell while keeping the potential and mesh fixed. Check the database
headers for both choices with `--data`.

- Match `AtomSpecies` between the two files. A zero-valued VPS identifier
  can denote an empty site. Treat such a site explicitly.
- Check angular and radial availability against `PAO.Lmax` and `PAO.Mul`.
  For orbital optimization, the primitive count must cover the contracted
  count. Follow the syntax accepted by the target release. See
  [the species parser](../../openmx4.0/source/Input_std.c).
- Inspect `valence.electron`, the core treatment and the exchange-correlation
  family. Check semicore states when comparing potential variants.
  For spin-orbit coupling verify the j dependence of the relevant potentials
  and the effective setting in the output. See
  [the database reader](../../openmx4.0/source/SetPara_DFT.c) and
  [valence pseudopotentials](https://www.openmx-square.org/openmx_man4.0/s13_1_valence-pseudo.html).

## Establish sensitivity

Use a fixed structure and potential for a basis series. Change one
species at a time with the [convergence workflow](../openmx-convergence/SKILL.md).
Compare the target energy difference or force, and monitor overlap
conditioning for increasingly diffuse functions. Record the exact PAO
and VPS versions. Perform a separate study when changing a potential.
Raw total energies can have different reference levels across potentials.

Header checks do not validate the radial tables, transferability or the
choice of electronic state. Custom datasets, core holes and modified
valence counts require the corresponding release-specific checks.
