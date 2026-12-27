"""Independent checks of OpenMX run matching, units and regression decisions."""

import json
import tempfile
import unittest
from pathlib import Path

from openmx_results import compare, read_run, same_structure
from openmx_scf import FINISH
from test_openmx_scf import OK, STEP


OUTPUT = """using 2 MPI processes and 1 OpenMP threads.

date

***
***

System.Name sample
Num.Grid1. 5
Num.Grid2. 6
Num.Grid3. 7
gtv_a = 1, 0, 0
gtv_b = 0, 2, 0
gtv_c = 0, 0, 3
Utot. -5
Chemical potential (Hartree) 0.1
Mulliken populations
Total spin moment (muB) 1.5 Angles (Deg) 45 90
Populations evaluated by CWF
Total spin moment (muB) 0.2
<coordinates.forces
1
1 C 0 0 0 0 -1.5D-02 0
coordinates.forces>
Elapsed.Time. 1.2
DFT = 0 1.0 1 1.1
"""
STRESS = "Stress tensor (Hartree/bohr^3)\n***\n\n1 2 3\n2 4 5\n3 5 6"
STDOUT = "\n".join((STEP, STRESS, "Utot = -5", OK, FINISH))


class ResultTests(unittest.TestCase):
    def setUp(self):
        directory = tempfile.TemporaryDirectory(dir=".")
        self.addCleanup(directory.cleanup)
        self.folder = Path(directory.name)
        (self.folder / "input.dat").write_text("System.Name sample\n")
        self.output = self.folder / "sample.out"
        self.output.write_text(OUTPUT)
        self.stdout = self.folder / "run.std"
        self.stdout.write_text(STDOUT)

    def test_observables(self):
        row = read_run(self.folder)
        self.assertEqual(row["grid"], [5, 6, 7])
        self.assertEqual(row["cell_bohr"][2], [0, 0, 21])
        self.assertEqual(row["forces_ha_bohr"], [[0, -0.015, 0]])
        self.assertEqual(row["spin_moment_muB"], 1.5)
        self.assertEqual(row["stress_ha_bohr3"][0], [1, 2, 3])
        self.assertEqual(row["stages"]["DFT"]["max_rank"], 1)
        self.assertIsNone(row["wall_seconds"])
        self.assertEqual(row["elapsed_seconds"], 1.2)

    def test_merged_file_alone(self):
        record = read_run(self.output)
        self.assertEqual(record["status"], "unknown")
        self.assertEqual(record["energy_hartree"], -5)
        self.assertIsNone(record["stress_ha_bohr3"])
        with self.assertRaises(ValueError):
            compare(record, record, dict(energy_hartree=0))

    def test_limits(self):
        row = read_run(self.stdout)
        other = dict(row, forces_ha_bohr=[[0, 0, 0]])
        result = compare(row, other, dict(force_ha_bohr=0.01))
        self.assertEqual(result["status"], "failed")
        self.assertEqual(compare(row, other, dict(force_ha_bohr=0.015))["status"], "passed")
        self.assertFalse(same_structure(row, dict(row, species=["N"])))
        self.assertFalse(same_structure(row, dict(row, cell_bohr=None)))
        for change in [dict(grid=None), dict(status="unknown"), dict(status="unconverged"),
                       dict(stress_ha_bohr3=None)]:
            with self.assertRaises(ValueError):
                compare(row, dict(row, **change), dict(stress_ha_bohr3=1e-6))

    def test_mixed_or_corrupt_data(self):
        for old, new in [("Utot. -5", "Utot. -4"), ("1 C", "2 C"), ("1.5D-02", "Inf"),
                         ("coordinates.forces>", ""), ("System.Name sample", "System.Name old")]:
            with self.subTest(old=old), self.assertRaises(ValueError):
                self.output.write_text(OUTPUT.replace(old, new))
                read_run(self.folder)
        self.output.write_text(OUTPUT)
        (self.folder / "extra.out").touch()
        with self.assertRaises(ValueError):
            read_run(self.folder)

    def test_truncated_embedded_input(self):
        for text in ("", "System.Name sample\nscf.Kgrid 1 1 2\n"):
            with self.assertRaises(ValueError):
                if not text:
                    (self.folder / "input.dat").write_text("")
                else:
                    (self.folder / "input.dat").write_text("System.Name sample\n")
                    self.output.write_text(OUTPUT.replace("System.Name sample\n", text))
                read_run(self.folder)

    def test_incomplete(self):
        self.stdout.write_text(STDOUT.replace(FINISH, ""))
        self.assertEqual(read_run(self.stdout)["status"], "incomplete")
        self.stdout.write_text(STDOUT.replace("3 5 6", "3 5"))
        with self.assertRaises(ValueError):
            read_run(self.folder)

    def test_measurement(self):
        file = self.folder / "metrics.json"
        metrics = dict(wall_seconds=1.35, peak_rss_kib=256, returncode=0)
        file.write_text(json.dumps(metrics))
        self.assertEqual(read_run(self.folder)["wall_seconds"], 1.35)
        for change in [dict(returncode=1), dict(peak_rss_kib=-1), dict(mpi_ranks=1), dict(rss_scope="node")]:
            file.write_text(json.dumps(dict(metrics, **change)))
            with self.assertRaises(ValueError):
                read_run(self.folder)


if __name__ == "__main__":
    unittest.main()
