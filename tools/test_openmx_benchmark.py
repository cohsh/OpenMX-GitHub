"""Replay synthetic paired measurements through the public benchmark CLI."""

import os
from pathlib import Path
import sys
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import MagicMock, patch

from openmx_benchmark import main
from test_openmx_input import SAMPLE
from test_openmx_results import OUTPUT, STDOUT


@unittest.skipUnless(hasattr(os, "wait4") and sys.platform in ("linux", "darwin"),
                     "direct measurements require Linux or macOS")
class BenchmarkTests(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory(dir=".")
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.destination = self.root / "study"
        self.source = self.root / "trial.dat"
        self.source.write_text(SAMPLE)
        for name in ("base", "new"):
            exe = self.root / name
            exe.write_text(name)
            exe.chmod(0o700)
        self.pao = self.root / "PAO/H5.0.pao"
        for file in (self.pao, self.root / "VPS/H_PBE19.vps"):
            file.parent.mkdir()
            file.write_text("AtomSpecies 1\nPAO.Lmax 1\nPAO.Mul 1\n")
        self.order = []
        self.energies = {}
        self.change = None
        self.wait = (1, 0, SimpleNamespace(ru_maxrss=4096))

    def launch(self, argv, cwd, stdout, **kwargs):
        self.order.append(Path(argv[0]).name)
        folder = Path(cwd)
        text = OUTPUT.replace("using 2 MPI", "using 1 MPI").replace("1 1.1", "0 1.1")
        text = text.replace("System.Name sample\n", (folder / "input.dat").read_text())
        energy = self.energies.get(len(self.order), "-5")
        (folder / "trial.out").write_text(text.replace("Utot. -5", "Utot. " + energy))
        stdout.write(STDOUT.replace("Utot = -5", "Utot = " + energy).encode())
        if self.change:
            self.change.write_text("changed")
        return MagicMock()

    def invoke(self, *options):
        argv = ["benchmark", "run", self.destination, "--baseline", self.root / "base",
                "--candidate", self.root / "new", "--input", self.source,
                "--data", self.root, "--pairs", "1", "--energy-tol", "0", *options]
        with patch.object(sys, "argv", list(map(str, argv))), \
                patch("subprocess.Popen", side_effect=self.launch), patch("os.wait4", return_value=self.wait):
            return main()

    def replay(self):
        with patch.object(sys, "argv", ["benchmark", "report", str(self.destination)]), \
                patch("subprocess.Popen", side_effect=AssertionError("unexpected launch")):
            return main()

    def test_alternation_and_replay(self):
        result, code = self.invoke("--warmup-pairs", "1", "--pairs", "2", "--top", "1")
        self.assertEqual(self.order, ["base", "new", "new", "base", "base", "new"])
        self.assertEqual(code, 0)
        self.assertEqual(result["warmup"][0]["status"], "passed")
        self.assertEqual(result["performance"]["pairs"], 2)
        self.assertEqual(result["performance"]["max_abs_delta"]["energy_hartree"], 0)
        self.assertEqual(len(result["sha256"]["database"]), 2)
        self.assertNotIn(self.root.name, (self.destination / "manifest.json").read_text())
        self.source.unlink()
        self.assertEqual(self.replay(), (result, code))
        (self.destination / "002-baseline" / "metrics.json").write_text("{}")
        result, code = self.replay()
        self.assertEqual((result["status"], code), ("incomplete", 1))
        self.assertIsNone(result["performance"])

    def test_warmup_still_requires_numerical_agreement(self):
        self.energies[2] = "-4"
        result, code = self.invoke("--warmup-pairs", "1")
        self.assertEqual((result["status"], code), ("failed", 1))
        self.assertEqual(result["warmup"][0]["status"], "failed")
        self.assertEqual(result["measured"][0]["status"], "passed")
        self.assertIsNone(result["performance"])

    def test_numerical_failure(self):
        self.energies[2] = "-4"
        result, code = self.invoke("--force-tol", "0", "--stress-tol", "0", "--spin-tol", "0")
        self.assertEqual((result["status"], code), ("failed", 1))
        self.assertFalse(result["measured"][0]["checks"]["energy_hartree"])
        self.assertIsNone(result["performance"])
        self.assertEqual(self.replay(), (result, code))

    def test_cost_regression_keeps_the_scientific_checks(self):
        result, code = self.invoke("--max-rss-ratio", "0.9")
        self.assertEqual((result["status"], code), ("failed", 1))
        self.assertEqual(result["measured"][0]["status"], "passed")
        check = result["cost_checks"]["peak_rss_kib"]
        self.assertEqual(check["candidate_over_baseline"], 1.0)
        self.assertFalse(check["passed"])
        self.assertEqual(self.replay(), (result, code))

    def test_process_failure(self):
        self.wait = (1, 256, self.wait[2])
        result, code = self.invoke()
        self.assertEqual((result["reason"], code), ("process_failed", 1))
        self.assertEqual(result["returncode"], 1)
        self.assertEqual(self.replay(), (result, code))
        with self.assertRaises(FileExistsError):
            self.invoke()

    def test_changed_database(self):
        self.change = self.pao
        result, code = self.invoke()
        self.assertEqual((result["reason"], code), ("inputs_changed", 1))
        self.assertEqual(self.replay(), (result, code))

    def test_profile_required(self):
        result, code = self.invoke("--profile")
        self.assertEqual((result["reason"], code), ("missing profile", 1))

    def test_invalid_plan(self):
        for args in [("--threads", "0"), ("--warmup-pairs", "-1"), ("--pairs", "0"),
                     ("--energy-tol", "nan"), ("--max-wall-ratio", "inf"), ("--max-rss-ratio", "0")]:
            with self.subTest(args=args), self.assertRaises(ValueError):
                self.invoke(*args)
        self.assertFalse(self.destination.exists())


if __name__ == "__main__":
    unittest.main()
