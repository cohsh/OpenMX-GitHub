---
name: openmx-input
description: Create or review an OpenMX molecular or periodic input from a matching example. Check species, cell geometry, spin, solver, grids and restart choices before running.
---

# Prepare an OpenMX input

Use the [input manual](https://www.openmx-square.org/openmx_man4.0/s8_2_keywords.html)
for the target version. The helpers below accompany an unofficial CPU fork.
For an official archive, use its examples and read the local keyword and
block handling in `source/Input_std.c`. The optional tools can operate on
an input outside the fork.

## Choose a starting point

Match the physical setting. Examples include a [molecule](../../openmx4.0/work/Methane.dat),
a [crystal](../../openmx4.0/work/Cdia.dat) and a
[noncollinear semiconductor](../../openmx4.0/work/GaAs.dat). Keep the exact
source path. Files in different example directories can share a name.
Confirm charge, electronic state and boundary conditions before copying
defaults. A geometry change also requires reviewing symmetry, constraints
and species-dependent blocks.

## Generate and inspect a case

From the fork root, prepare a fresh launch directory next to `openmx4.0`.
The example assumes the database is installed in `openmx4.0/DFT_DATA19`.

```sh
python3 tools/openmx_input.py check openmx4.0/work/Cdia.dat
mkdir diamond
python3 tools/openmx_input.py derive openmx4.0/work/Cdia.dat diamond/input.dat \
  --set System.Name=diamond --set 'scf.Kgrid=9 9 9' \
  --set DATA.PATH=../openmx4.0/DFT_DATA19 --data openmx4.0/DFT_DATA19
```

The [checker](../../tools/openmx_input.py) resolves `--data` from the
shell directory and checks PAO and VPS headers. It leaves `DATA.PATH`
unchanged unless explicitly set. OpenMX resolves that keyword and
`System.CurrentDirectory` from the launch directory (`diamond/` here).
If the database is unavailable, omit `--data` for a preliminary check only.

Review `database_checked` and warnings in the JSON. Exit 1 indicates
invalid input or a failed file operation. An existing file is preserved.
Compare the result with the template before launching.

- Verify species labels against the species table, atomic counts, ordering,
  spin populations and any extra fields for noncollinear spin or Hubbard U.
  Check valence populations against the chosen pseudopotentials.
- Keep cell and coordinate units explicit. Convert a known distance as
  an independent check, especially with fractional coordinates. Confirm
  vacuum separation for an isolated molecule or slab.
- For Band calculations, distinguish reciprocal sampling from the FFT
  mesh. A fixed `scf.Ngrid` overrides `scf.energycutoff`. Confirm the
  actual grid and solver in the output.
- Use a distinct system name. Record any restart files or live keyword updates.

## Limits

This preflight checks a subset of ordinary 4.0 inputs, with the stock
FFT factors. It does not certify physical validity or interpret every
keyword. It rejects duplicate fields and unsupported solvers. Lead
geometries, specialized blocks and custom builds require their own
release-specific checks. Report any assumptions about unspecified settings.
