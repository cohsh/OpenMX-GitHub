"""Small independent fixtures for the input checker and editor."""

import tempfile
import unittest
from pathlib import Path

from openmx_input import OpenMXInput, assignments, keyword, prepare_case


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
    def test_bundled_starting_points(self):
        work = Path(__file__).resolve().parents[1] / "openmx4.0" / "work"
        for name, atoms, solver, spin in [
                ("Methane", 5, "cluster", "off"), ("Cdia", 2, "band", "off"),
                ("GaAs", 2, "band", "nc"), ("Si_NPT_VS_PR", 8, "band", "off")]:
            with self.subTest(name=name):
                doc = OpenMXInput((work / (name + ".dat")).read_text(encoding="utf-8"))
                report = doc.check()
                self.assertEqual((report["atoms"], report["solver"], report["spin"]),
                                 (atoms, solver, spin))
                with self.assertRaisesRegex(ValueError, "Atoms.Number"):
                    doc.derive({"Atoms.Number": str(atoms + 1)}).check()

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

    def test_relocation(self):
        source, directory = Path("work/base.dat"), Path("cases/run1")
        template = OpenMXInput(SAMPLE + "System.CurrrentDirectory ../output\n")
        case = prepare_case(template, source, directory)
        self.assertEqual(case.value("System.CurrentDirectory"), "./")
        self.assertEqual((directory / case.value("DATA.PATH")).resolve(), Path("DFT_DATA19").resolve())
        for invalid in [template.derive({"System.Name": "../old"}),
                        template.derive({"scf.restart": "on"})]:
            with self.assertRaises(ValueError):
                prepare_case(invalid, source, directory)

    def test_basis_database(self):
        doc = OpenMXInput(SAMPLE)
        with tempfile.TemporaryDirectory(dir=".") as temp:
            root = Path(temp)
            for folder in ("PAO", "VPS"):
                (root / folder).mkdir()
            pao = root / "PAO/H5.0.pao"
            vps = root / "VPS/H_PBE19.vps"
            pao.write_text("AtomSpecies 1\nPAO.Lmax 1\nPAO.Mul 2\n", encoding="utf-8")
            with self.assertRaisesRegex(ValueError, "missing VPS"):
                doc.check(root)
            vps.write_text("AtomSpecies 8\n", encoding="utf-8")
            with self.assertRaisesRegex(ValueError, "different atoms"):
                doc.check(root)
            vps.write_text("AtomSpecies 1\nvalence.electron 1\n", encoding="utf-8")
            report = doc.check(root)
            self.assertTrue(report["database_checked"])
            self.assertEqual(report["species"]["H_a"]["valence_electron"], 1)
            for spec in ("H5.0-s3", "H5.0-s1d1"):
                with self.subTest(spec=spec), self.assertRaisesRegex(ValueError, "PAO lacks"):
                    doc.derive(bases={"H_a": spec}).check(root)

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
