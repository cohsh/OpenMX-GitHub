---
name: openmx-analysis
description: Convert and interpret OpenMX bands, total DOS and projected DOS, check chemical potential and spin conventions, and plot converted spectra as SVG.
---

# Analyze OpenMX spectra

Confirm SCF convergence and match all files to the same input and run.
The standard utilities handle conversion. This unofficial fork adds an
optional [table reader](../../tools/openmx_spectra.py) for JSON and SVG.

## Choose the observable

- For [bands](https://www.openmx-square.org/openmx_man4.0/s22_band.html),
  check `Band.dispersion`, `Band.Nkpath`, the path endpoints and the cell
  defining their reciprocal coordinates. Run `bandgnu13 cdia.Band` in a
  fresh directory. It writes a gnuplot script and one or more
  `.BANDDAT` channels. It already subtracts the chemical potential and
  converts the energies to eV. Inspect separate path segments at jumps.
- For [DOS or PDOS](https://www.openmx-square.org/openmx_man4.0/s23_1_standard-method.html),
  check `Dos.fileout`, `Dos.Erange` and `Dos.Kgrid`. Run
  `DosMain cdia.Dos.val cdia.Dos.vec`. Follow the prompts for integration
  method, broadening if requested, total or projected density and atom
  indices. Keep each conversion in a separate directory. Some versions
  truncate the output stem at the first dot. Record the choices. Refine sampling and broadening separately.

## Read converted tables

The following commands assume the repository root and converted tables
from [Cdia.dat](../../openmx4.0/work/Cdia.dat) in the current directory.
For DOS, select tetrahedra and total DOS, then repeat for PDOS on atom 1.

```sh
python3 tools/openmx_spectra.py band cdia.BANDDAT1 --svg bands.svg
python3 tools/openmx_spectra.py dos cdia.DOS.Tetrahedron --svg total.svg
python3 tools/openmx_spectra.py pdos cdia.PDOS.Tetrahedron.atom1 --data
```

Read the JSON summary on stdout. Add `--data` for numeric blocks in
the listed column order. The SVG path must be unused. Supply a single
bandgnu13 channel, a Gaussian or tetrahedron DOS table, or one atom or
orbital PDOS table. Raw `.Dos.vec`, histogram and aggregate PDOS files
require separate handling. Reject nonfinite values, unequal column
counts and inconsistent sampling.

Both energy axes have zero at the calculation's chemical potential.
The band reader preserves native path distances and drops vertical
guides. Segments spanning zero do not establish a bulk band gap.
The DOS reader reports states per eV and passes through the integrated columns.
For five-column DosMain tables, the reader reverses only column 3
(spin-down density). Both `--data` and SVG already include this correction.
A nearest sample carries its actual energy and is absent
when zero lies outside the grid. Report the projection, spin convention
and energy reference with any comparison. For noncollinear Band output,
inspect `NonCol` and `SpinAngle` in `.Dos.val`. Atomic projections can use
different local axes. Their sums do not define global spin channels.

Check the integrated columns against an independent quadrature of the
printed density over the same interval. In particular, older DosMain
versions can use incorrect endpoint values in the PDOS integral. Test
the energy spacing and window before interpreting electron counts.
Consult the [DOS checks](../../docs/dos-validation.md) for the integration
rule, flat-band limitation and a worked carbon example.
