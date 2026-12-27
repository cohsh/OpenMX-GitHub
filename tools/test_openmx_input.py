"""Small independent fixtures for the input checker and editor."""

import unittest

from openmx_input import OpenMXInput, assignments, keyword


SAMPLE = """System.Name trial
Species.Number 1
<Definition.of.Atomic.Species
 H_a H5.0-s1 H_PBE19 # selected orbital
Definition.of.Atomic.Species>
Atoms.Number 1
Atoms.SpeciesAndCoordinates.Unit FRAC
<Atoms.SpeciesAndCoordinates
 1 H_a 0 0 0 0.5 0.5
Atoms.SpeciesAndCoordinates>
<Atoms.UnitVectors
 4 0 0
 0 4 0
 0 0 4
Atoms.UnitVectors>
scf.EigenvalueSolver Band
scf.Kgrid 3 3 3 # maintain odd sampling
scf.XcType GGA-PBE
scf.energycutoff 150
MD.Type Nomd
"""


class InputTests(unittest.TestCase):
    def test_derive(self):
        base = OpenMXInput(SAMPLE)
        doc = base.derive({"SCF.KGRID": "5 5 5", "scf.maxIter": "80"}, {"H_a": "H5.0-s2p1"})
        report = doc.check()
        self.assertEqual(report["requested_kgrid"], [5, 5, 5])
        self.assertEqual(report["species"]["H_a"]["channels"], {"s": 2, "p": 1})
        self.assertIn("H5.0-s2p1 H_PBE19 # selected orbital", doc.text)
        self.assertIn("scf.Kgrid 5 5 5 # maintain odd sampling", doc.text)
        self.assertEqual(doc.value("scf.maxiter"), "80")
        self.assertEqual(base.text, SAMPLE)

    def test_reject_ambiguity(self):
        with self.assertRaises(ValueError):
            assignments(["scf.kgrid=3 3 3", "SCF.KGRID=4 4 4"], keyword)
        with self.assertRaises(ValueError):
            OpenMXInput(SAMPLE).derive({"System.Name": "first\nSystem.Name second"})
        with self.assertRaises(ValueError):
            OpenMXInput(SAMPLE).derive(bases={"missing": "H5.0-s2"})

    def test_structure(self):
        for old, new in [("Atoms.Number 1", "Atoms.Number 2"), ("1 H_a", "2 H_a"),
                         ("1 H_a", "1 H_b"), ("FRAC", "xyz"), ("0 0 4", "0 4 0"),
                         ("Atoms.UnitVectors>", "Other>"), ("0.5 0.5", "-1 2"),
                         ("H5.0-s1", "H5.0-s4>1"), ("150", "nan")]:
            with self.subTest(new=new), self.assertRaises(ValueError):
                OpenMXInput(SAMPLE.replace(old, new)).check()

    def test_settings(self):
        for line in ["SCF.kgrid 5 5 5", "scf.Ngrid 0 3 3", "scf.Ngrid 11 3 3",
                     "scf.SpinOrbit.Coupling on", "scf.SpinPolarization nc",
                     "scf.criterion 0", "scf.maxIter 4.5"]:
            with self.subTest(line=line), self.assertRaises(ValueError):
                OpenMXInput(SAMPLE + line).check()
        report = OpenMXInput(SAMPLE + "scf.Ngrid 15 15 15").check()
        self.assertEqual(report["fixed_grid"], [15, 15, 15])
        self.assertTrue(report["warnings"])


if __name__ == "__main__":
    unittest.main()
