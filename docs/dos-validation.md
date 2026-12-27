# DOS integration and projection checks

The CPU utility `DosMain` writes both densities and cumulative integrals.
For a uniform mesh in eV, the integral starts at zero at the first
reported energy. A single interval uses a trapezoid. Each complete pair
uses Simpson integration. At an odd endpoint beyond the first, integrate
the quadratic through the final three samples over the last interval
only. This gives one pass over the spectrum and includes both endpoints.
The energy window limits the integral. A partial window cannot recover
the full state count.

For tetrahedron integration, an evaluation at a vertex uses a neighboring
interval with nonzero width. The continuous density of a completely
flat tetrahedron is zero in this representation. A delta peak requires
separate treatment. For flat bands compare with Gaussian broadening and
check both width and mesh spacing.

## Reproduce the tests

1. Build `test-dos`, `DosMain` and `bandgnu13` in `openmx4.0/source`.
   Run `./openmx4.0/source/test-dos` from the checkout root. This checks
   polynomial antiderivatives, tetrahedron knots, repeated energies,
   sorted projections and constant and linear weights.
2. Run `python3 openmx4.0/tests/dos_tables.py`. The executable reads
   synthetic two-atom data with known projections. The checks cover
   stored spectra, both local spin layouts, selection of the second
   atom, truncated binary data and an invalid atom index.
3. For a real case run [Cdia.dat](../openmx4.0/work/Cdia.dat). Confirm SCF
   convergence and preserve the pair `cdia.Dos.val` and `cdia.Dos.vec`.
   Follow the [conversion guide](../skills/openmx-analysis/SKILL.md)
   in a fresh directory for each build. Select tetrahedra, then total DOS.
   Repeat for the PDOS of atom 1. Do both conversions again with Gaussian
   broadening of 0.1 eV.
4. Compare sample energies and each density column before comparing
   integrals. Integrate the printed density independently with trapezoids
   and check convergence with spacing. For spin-polarized tables undo the
   plotting sign of the down channel. Check the sum of the projections
   when the selected subspaces span the full basis.

## Cdia observations

These measurements used the [CPU toolchain](cpu-comparison.md#reproduction-conditions)
and identical spectra from the stress-enabled Cdia run at `44fe3b8`.
Build `DosMain` at `41fab7c` and `8ca87e3` with the same C flags.
The DOS mesh was 12 × 12 × 12, with a requested energy window of
−25 to +20 eV relative to the chemical potential. For each method the
total, atom and nine orbital tables had identical printed energies and
densities across builds.

| Method | Samples | Atom 1 integral, old → new | Independent trapezoids | Total integral, new |
| --- | ---: | ---: | ---: | ---: |
| Tetrahedra | 44999 | 8.560258 → 8.560387 | 8.560440 | 17.120774 |
| Gaussian | 2249 | 8.559717 → 8.562910 | 8.562874 | 17.125820 |

The two carbon sites are equivalent. Twice the new atom integral matches
the total at the printed precision. Older versions could read an
uninitialized endpoint, so the earlier values need not be reproducible.

| Conversion | Wall time in s, old → new | Peak RSS in KiB, old → new |
| --- | ---: | ---: |
| Tetrahedra, total | 1.704 → 1.178 | 11988 → 15908 |
| Tetrahedra, atom 1 | 113.962 → 23.251 | 21408 → 16588 |
| Gaussian, total | 0.031 → 0.027 | 21820 → 21820 |
| Gaussian, atom 1 | 0.311 → 0.112 | 21820 → 21820 |

Each row is a single direct process launch including I/O, timed with a
monotonic clock and measured using Linux `wait4`. Process startup can
dominate short runs. The total tetrahedron conversion used more peak
memory in this sample. Repeat the measurements before extrapolating.
