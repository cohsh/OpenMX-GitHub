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

From the fork root, inspect the template and generate a new file. Quote
a replacement that contains spaces or shell metacharacters.

```sh
python3 tools/openmx_input.py check openmx4.0/work/Cdia.dat
python3 tools/openmx_input.py derive openmx4.0/work/Cdia.dat diamond.dat \
  --set System.Name=diamond --set 'scf.Kgrid=9 9 9'
```

The [checker](../../tools/openmx_input.py) writes JSON. A successful check
returns exit 0. Invalid input or a failed file operation returns exit 1.
An existing destination is preserved. Compare the generated input with
the template. Outside this fork, edit a fresh copy and perform the same
review using the manual.

- Verify species labels against the species table, atomic counts, ordering,
  spin populations and any extra fields for noncollinear spin or Hubbard U.
  Check valence populations against the chosen pseudopotentials.
- Keep cell and coordinate units explicit. Convert a known distance as
  an independent check, especially with fractional coordinates. Confirm
  vacuum separation for an isolated molecule or slab.
- For Band calculations, distinguish reciprocal sampling from the FFT
  mesh. A fixed `scf.Ngrid` overrides `scf.energycutoff`. Confirm the
  actual grid and solver in the output.
- Resolve `DATA.PATH` and `System.CurrentDirectory` from the launch
  directory. Use a fresh directory and a distinct system name. Record
  any restart files or live keyword updates.

## Limits

This preflight checks a subset of ordinary 4.0 inputs, with the stock
FFT factors. It does not certify physical validity or interpret every
keyword. It rejects duplicate fields and unsupported solvers. Lead
geometries, specialized blocks and custom builds require their own
release-specific checks. Report any assumptions about unspecified settings.
