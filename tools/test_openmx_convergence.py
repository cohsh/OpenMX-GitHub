"""Independent one-atom cases for sweep planning and tolerance decisions."""

import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

from openmx_convergence import compare, plan
from test_openmx_input import SAMPLE


def run_record(energy, force, status="converged"):
    return dict(energy_hartree=energy, finished=True, status=status, grid=[8, 8, 8],
                species=["H"], stress_ha_bohr3=None, positions_angstrom=[[0, 0, 0]], forces_ha_bohr=[[force, -force, 0]])


class SweepTests(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory(dir=".")
        self.addCleanup(tmp.cleanup)
        self.template = Path(tmp.name) / "fixture.dat"
        self.template.write_text(SAMPLE, encoding="utf-8")
        self.destination = self.template.parent / "cases"

    def prepare(self, axis="cutoff", values=("100", "150", "200")):
        return plan(self.template, self.destination, axis, values)

    def test_single_species(self):
        manifest = self.prepare("basis", ["H_a=H5.0-s1", "H_a=H5.0-s2p1"])
        self.assertEqual(manifest["reference"], "case-002")
        derived = (self.destination / "case-002/input.dat").read_text(encoding="utf-8")
        self.assertIn("H_a H5.0-s2p1 H_PBE19", derived)
        self.assertIn("scf.Kgrid 3 3 3", derived)
        self.assertEqual(self.template.read_text(encoding="utf-8"), SAMPLE)
        with self.assertRaises(FileExistsError):
            self.prepare()

    def test_ineffective_sweeps(self):
        for axis, values in [("cutoff", ["100", "100.0"]), ("basis", ["A=X", "B=Y"]),
                             ("kgrid", ["3 3 3", "2 0 2"])]:
            with self.subTest(axis=axis), self.assertRaises(ValueError):
                self.prepare(axis, values)
        self.template.write_text(SAMPLE + "scf.Ngrid 16 16 16\n", encoding="utf-8")
        with self.assertRaisesRegex(ValueError, "overrides"):
            self.prepare()
        self.assertFalse(self.destination.exists())

    def test_tolerances(self):
        self.prepare("kgrid", ["3 3 3", "5 5 5", "7 7 7"])
        records = [run_record(-5, 0.1), run_record(-5.001, 0.001), run_record(-5, 0)]
        with patch("openmx_results.read_run", side_effect=records):
            result = compare(self.destination, 0.002, 0.01)
        self.assertEqual(result["first_consistent_case"], "case-002")
        self.assertFalse(result["cases"][0]["within_tolerance"])

    def test_invalidated_evidence(self):
        self.prepare()
        records = [run_record(-5, 0), run_record(-5, 0, "unconverged"), run_record(-5, 0)]
        records[0]["positions_angstrom"][0][0] = 1
        with patch("openmx_results.read_run", side_effect=records):
            result = compare(self.destination, 1e-5)
        self.assertEqual(result["status"], "incomplete")
        self.assertEqual(result["cases"][0]["status"], "incompatible")
        self.assertNotIn("first_consistent_case", result)
        (self.destination / "case-001/input.dat").write_text(SAMPLE, encoding="utf-8")
        with self.assertRaisesRegex(ValueError, "input has changed"):
            compare(self.destination)


if __name__ == "__main__":
    unittest.main()
