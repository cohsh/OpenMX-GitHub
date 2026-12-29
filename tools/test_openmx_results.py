"""Independent checks of OpenMX run matching, units and regression decisions."""

import json
import tempfile
import unittest
from pathlib import Path

from openmx_results import check_state, compare, consistency, read_run, replay, same_structure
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
FORCE_CHECK = """input.dat
  flag= 0
  Numerical force= -(Utot(s+ds)-Utot(s-ds))/(2*ds)
  ds=0.0003000000
  Forces (Hartree/Bohr) on atom 1
  x y z
  Analytic force  1 2 -3
  Numerical force 1 2 -2.75
  diff            0 0 -0.25
"""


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

    def write_steps(self, sequence):
        self.stdout.write_text("\n".join(OK[:-1]+str(md) for md in sequence))

    def test_force_check(self):
        report = self.folder / "forcetest.result"
        report.write_text(FORCE_CHECK)
        for sequence in ([1]+[2, 3]*3, [1, 2, 3]*3):
            self.write_steps(sequence)
            self.assertEqual(consistency(self.folder)["observable"], "atom_1_force_ha_bohr")
            self.assertEqual(consistency(self.folder, 0.25)["status"], "passed")
            self.assertEqual(consistency(self.folder, 0.24)["status"], "failed")
        for bad in (FORCE_CHECK*2, FORCE_CHECK.replace("-0.25", "0.25"),
                    FORCE_CHECK.replace("-2.75", "NaN"), FORCE_CHECK.replace("flag= 0", "flag= 9")):
            report.write_text(bad)
            with self.assertRaises(ValueError):
                consistency(self.folder)
        report.write_text(FORCE_CHECK)
        self.write_steps([1, 2, 3])
        with self.assertRaises(ValueError):
            consistency(self.folder)
        self.write_steps([1]+[2, 3]*3)
        self.stdout.write_text(self.stdout.read_text().replace("was achieved", "was not fully achieved", 1))
        with self.assertRaises(ValueError):
            consistency(self.folder)

    def test_strain_derivatives(self):
        self.write_steps([1]+[2, 3]*9)
        report = self.folder / "stresstest.result"
        report.write_text("input.dat\nflag= 4\nNumerical stress tensor = dE/de\ndep=0.0001\n"
                          "Stress tensor\nAnalytic stress\n1 0 0\n0 2 0\n0 0 3\n"
                          "Numerical stress\n1 0 0\n0 2 0\n0 0 3\nDiff\n0 0 0\n0 0 0\n0 0 0\n")
        record = consistency(self.folder, 0)
        self.assertEqual(record["observable"], "strain_derivative_ha")
        self.assertEqual(record["max_abs_difference"], 0)
        self.assertEqual(record["flag"], 4)
        report.write_text(report.read_text()[:-6])
        with self.assertRaises(ValueError):
            consistency(self.folder)

    def test_force_replay(self):
        suite = self.folder / "input_example"
        suite.mkdir()
        records = []
        for index, name in enumerate(("first", "second")):
            (suite / (name+".dat")).write_text(f"System.Name {name}\n")
            (suite / (name+".out")).write_text(OUTPUT.replace("sample", name))
            records.append(f"Force replay {name} reverse={index} max_delta=2e-12 base=1.0 candidate=0.5\n"
                           + STDOUT + "\n")
        text = "".join(records) + "Generated out files are stored in the directory 'input_example'.\n"
        self.stdout.write_text(text)
        result = replay(self.stdout, 2e-12)
        self.assertEqual(result["status"], "passed")
        self.assertEqual([row["candidate_first"] for row in result["cases"]], [False, True])
        self.assertEqual(replay(self.stdout, 1e-12)["status"], "failed")
        for old, new in (("reverse=1", "reverse=0"), ("2e-12", "nan"),
                         ("first", "second"), ("achieved", "not fully achieved"),
                         ("Utot = -5", "Utot = -6"), ("Generated out", "Incomplete")):
            self.stdout.write_text(text.replace(old, new, 1))
            with self.subTest(change=old), self.assertRaises(ValueError):
                replay(self.stdout, 1e-9)
        self.stdout.write_text(records[1]+text)
        with self.assertRaises(ValueError):
            replay(self.stdout, 1e-9)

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

    def test_atomic_energy(self):
        title = "Decomposed.energies.(Hartree).with.respect.to.atom"
        table = f"{title}\n\nUtot Ukin Uv Ucon Ucore+UH0 Uvdw\n1 C -5 1 2 0 -8 0\n\n"
        key = "atomic_ucore_uh0_hartree"
        plain = read_run(self.folder)
        self.output.write_text(OUTPUT + table)
        row = read_run(self.folder)
        self.assertEqual(row[key], [[-8.0]])
        with self.assertRaises(ValueError):
            compare(plain, row, {key: 0})
        other = dict(row, **{key: [[-7.99]]})
        self.assertEqual(compare(row, other, {key: 0})["status"], "failed")
        for malformed in (table+table, table.replace("1 C", "1 H"), table.replace("-8", "NaN"),
                          table.replace("Ucore+UH0", "other"), table.split("1 C")[0]):
            self.output.write_text(OUTPUT + malformed)
            with self.assertRaises(ValueError):
                read_run(self.folder)

    def test_physical_state_gate(self):
        row = read_run(self.folder)
        row["moment_species"] = row["species"]
        state = dict(species=["C"], grid=[5, 6, 7], spin_min=1, spin_max=2)
        check_state(row, state)
        for change in ({"spin_moment_muB": -1.5}, {"moment_species": []}, {"grid": [6, 6, 7]},
                       {"scf_samples": [0]}, {"scf_samples": [4, 4]}, {"status": "unconverged"}):
            with self.subTest(change=change), self.assertRaises(ValueError):
                check_state(dict(row, **change), state)
        with self.assertRaises(ValueError):
            check_state(row, dict(state, geometry=0.03))
        optimized = dict(row, geometry_converged=True, scf_samples=[5, 6])
        check_state(optimized, dict(state, geometry=0.03))
        with self.assertRaises(ValueError):
            check_state(optimized, dict(state, geometry=0.01))

    def test_opposite_site_moments(self):
        row = dict(read_run(self.folder), species=["Ni"]*2, moment_species=["Ni"]*2, spin_moment_muB=0)
        state = dict(species=row["species"], spin_min=-0.05, spin_max=0.05, opposite_sites=[1, 2, 0.5])
        row["atomic_moments_muB"] = [[0, 0, 1], [0, 0, -1]]
        check_state(row, state)
        row["atomic_moments_muB"] = [[0, 0, 0]]*2
        with self.assertRaisesRegex(ValueError, "antiferromagnetic"):
            check_state(row, state)

    def test_site_spin_and_geometry(self):
        key = "Populations evaluated by CWF"
        table = "Up Down Sum Diff theta phi\n1 C 3 2 5 1 90 0\n\n"
        self.output.write_text(OUTPUT.replace(key, table+key))
        self.stdout.write_text(STDOUT.replace(FINISH, "The geometry optimization was achieved.\n"+FINISH))
        base = read_run(self.folder)
        self.assertTrue(base["geometry_converged"])
        self.assertEqual(base["moment_species"], ["C"])
        self.assertAlmostEqual(base["atomic_moments_muB"][0][0], 1)
        self.output.write_text(OUTPUT.replace(key, table.replace("90 0", "90 180")+key))
        other = read_run(self.folder)
        report = compare(base, other, {"spin_moment_muB": 0, "atomic_moment_muB": 1e-5})
        self.assertTrue(report["checks"]["spin_moment_muB"])
        self.assertFalse(report["checks"]["atomic_moment_muB"])
        self.output.write_text(OUTPUT.replace(key, "Up spin Down spin Sum Diff\n1 C 2 3 5 -1\n\n"+key))
        self.assertEqual(read_run(self.folder)["atomic_moments_muB"], [[0, 0, -1]])
        moved = dict(base, positions_angstrom=[[0.00001, 0, 0]])
        self.assertFalse(same_structure(base, moved))
        self.assertTrue(same_structure(base, moved, 1e-4))
        self.assertFalse(same_structure(base, dict(moved, positions_angstrom=[[0, 0]]), 1))
        self.output.write_text(OUTPUT.replace(key, table.replace("1 C", "2 C")+key))
        with self.assertRaises(ValueError):
            read_run(self.folder)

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
