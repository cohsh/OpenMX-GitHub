"""Replay synthetic paired measurements through the public benchmark CLI."""

import json
import os
from pathlib import Path
import sys
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import MagicMock, patch

import openmx_catalog as catalog
import openmx_suite as suite
from openmx_benchmark import cost_checks, main, resume_runs, schedule
from openmx_cli import file_digest
from test_openmx_input import SAMPLE
from test_openmx_results import OUTPUT, STDOUT


class ToolkitTests(unittest.TestCase):
    def test_even_warmups_keep_directory_indices(self):
        order = ("baseline", "candidate")
        rounds = list(schedule(dict(warmup_pairs=2, pairs=1)))
        self.assertEqual(rounds, [("warmup", 1, order), ("warmup", 2, order[::-1]), ("measured", 3, order)])

    def test_budget_uses_medians_at_equality(self):
        # Two individual pairs exceed the limit. The ratio of medians equals it.
        samples = dict(baseline=[1, 10, 10], candidate=[11, 50, 1])
        values = dict(wall_seconds=dict(samples=samples))
        ceilings = dict(wall_seconds=1.1)
        self.assertEqual(cost_checks(values, ceilings), dict(
            wall_seconds=dict(candidate_over_baseline=1.1, maximum=1.1, passed=True)))
        self.assertEqual(cost_checks(values, {}), {})
        samples["candidate"].pop()
        with self.assertRaises(ValueError):
            cost_checks(values, ceilings)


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
        self.hardware = dict(suite.environment.topology()[0], cpu="AMD EPYC 7763 64-Core Processor")
        for context in (patch("openmx_environment.probe", return_value=""),
                        patch("openmx_environment.topology", return_value=(self.hardware, {})),
                        patch("openmx_environment.compiler", return_value=(
                            dict(family="Intel LLVM", version="2024.0", flags=["-O2"]), None))):
            context.start()
            self.addCleanup(context.stop)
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
        text = text.replace("1 C 0", "1 H_a 0").replace("Populations evaluated by CWF",
                            "Up spin Down spin Sum Diff\n1 H_a 2 0.5 2.5 1.5\n\n")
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
        return self.command(main, argv)

    def command(self, program, argv):
        with patch.object(sys, "argv", list(map(str, argv))), \
                patch("subprocess.Popen", side_effect=self.launch), patch("os.wait4", return_value=self.wait):
            return program()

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
        plan = catalog.read_json(self.destination / "manifest.json")
        self.assertEqual(plan["toolkit"], catalog.benchmark_toolkit().pin)
        with self.assertRaisesRegex(ValueError, "different measurement settings"):
            resume_runs(self.destination, dict(plan, runs={}, toolkit={}), None)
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

    def suite_run(self, name="study", energy=None, reuse_upstream=None):
        spec = catalog.definition("v1")
        spec["references"]["upstream"] = "1"*40
        identity = file_digest(self.source)
        spec["sets"]["trial"] = dict(cases=["test"], layouts=[dict(ranks=1, threads=1)],
                                    warmup_pairs=1, pairs=2)
        spec["cases"]["test"] = dict(template="trial.dat", source_sha256=identity, settings={},
                                     generated_sha256=identity, grid=[5, 6, 7], spin_range=[1, 2],
                                     tolerances="tight")
        for path in (self.pao, self.root / "VPS/H_PBE19.vps"):
            spec["database"][path.relative_to(self.root).as_posix()] = file_digest(path)
        builds = [self.root / key for key in ("base", "new")]
        for exe, rev in zip(builds, ("1"*40, "2"*40)):
            if not catalog.build_path(exe).exists():
                catalog.record_build(exe, rev, None, None, None)
        setup = patch("openmx_catalog.definition", return_value=spec)
        source = patch("openmx_catalog.WORK", self.root)
        for context in (setup, source):
            context.start()
            self.addCleanup(context.stop)
        if energy:
            self.energies[4] = energy
        baseline = ("--reuse-upstream", reuse_upstream) if reuse_upstream else ("--baseline", builds[0])
        return self.command(suite.command, ["suite", "run", "trial", self.root/name,
                            "--data", self.root, "--candidate", builds[1], *baseline])[0]

    def test_fixed_suite_replay(self):
        self.source.write_bytes(self.source.read_text().replace("\n", "\r\n").encode())
        report = self.suite_run()
        case = report["cases"]["test-1x1"]
        self.assertIsNotNone(case["performance"], case.get("reason"))
        self.assertEqual(len(case["observed"]), 6)
        self.assertEqual(case["performance"]["max_abs_delta"]["atomic_moment_muB"], 0)
        self.assertEqual(report, suite.load(self.destination)[0])
        self.assertEqual(len(list((self.destination / "environments").glob("*.json"))), 1)
        self.source.unlink()
        self.pao.unlink()
        self.assertEqual(report, suite.load(self.destination)[0])
        (self.destination / "inputs/test.dat").write_text(SAMPLE+"scf.maxIter 2\n")
        with self.assertRaises(ValueError):
            suite.load(self.destination)

    def test_suite_toolkit_identity(self):
        expected = self.suite_run()
        study = self.destination / "manifest.json"
        case = self.destination / "test-1x1/manifest.json"
        lock, pair = map(catalog.read_json, (study, case))
        pin = catalog.benchmark_toolkit().pin
        self.assertEqual(lock["toolkit"], pin)
        study.write_text(json.dumps(dict(lock, toolkit=dict(pin, revision="0"*40))))
        with self.assertRaisesRegex(ValueError, "different benchmark toolkit"):
            suite.load(self.destination)
        del lock["toolkit"]
        study.write_text(json.dumps(lock))
        with self.assertRaisesRegex(ValueError, "inconsistent toolkit"):
            suite.load(self.destination)
        del pair["toolkit"]
        case.write_text(json.dumps(pair))
        lock["manifests"]["test-1x1"] = file_digest(case)
        study.write_text(json.dumps(lock))
        self.assertEqual(suite.load(self.destination)[0]["cases"], expected["cases"])

    def test_profile_skips_warmup_and_checks_repetitions(self):
        with patch("test_openmx_benchmark.OUTPUT", OUTPUT+"Force = 0 1.0 0 1.0\n"), \
                patch("openmx_performance.time") as clock:
            clock.monotonic.side_effect = [0, 12, 0, 12, 0, 2, 0, 4, 0, 4, 0, 2]
            self.suite_run()
        result, code = self.command(suite.command, ["suite", "profile", self.destination])
        self.assertEqual(code, 0)
        report = result["cases"]["test-1x1"]
        self.assertEqual(report["repeats"], 2)
        self.assertEqual(report["stages"]["Force"]["wall_fraction"]["median"], 0.5)

    def test_fixed_suite_repeated_state(self):
        report = self.suite_run(energy="-4")
        self.assertEqual(report["invalid"], ["test-1x1"])
        case = report["cases"]["test-1x1"]
        self.assertIn("physical state", case["reason"])
        self.assertIsNone(case["performance"])
        self.assertEqual(report, suite.load(self.destination)[0])

    def test_saved_upstream_replay(self):
        original = self.suite_run()
        self.assertEqual(original["conditions"]["reference"], "upstream")
        manifest = self.destination/"manifest.json"
        identity = file_digest(manifest)
        self.order.clear()
        (self.root/"later").mkdir()
        target = self.root/"later/study"
        report = self.suite_run("later/study", reuse_upstream=self.destination)
        self.assertEqual(report["conditions"]["reuse"],
                         dict(date=original["conditions"]["date"], manifest_sha256=identity))
        self.assertEqual(report["conditions"]["method"]["order"], "candidate-only")
        case = report["cases"]["test-1x1"]
        self.assertIsNotNone(case["performance"], case.get("reason"))
        self.assertEqual(case["measured"][0]["order"], ["candidate"])
        self.assertEqual(file_digest(manifest), identity)
        replay = self.command(suite.command, ["suite", "report", target, "--reuse-upstream", self.destination])
        self.assertEqual(replay[0], report)
        with self.assertRaises(ValueError):
            suite.load(target)
        with self.assertRaises(ValueError):
            self.suite_run("recursive", reuse_upstream=target)
        manifest.write_text(manifest.read_text()+"\n")
        with self.assertRaisesRegex(ValueError, "different upstream evidence"):
            suite.load(target, self.destination)
        self.assertEqual(self.order, ["new"]*3)

    def test_reuse_requires_a_known_cpu(self):
        self.hardware["cpu"] = "unknown"
        self.suite_run()
        with self.assertRaisesRegex(ValueError, "known CPU"):
            suite.Upstream(self.destination)

    def test_reuse_checks_the_runtime_libraries(self):
        self.suite_run()
        self.order.clear()
        libraries = suite.environment.linked_libraries("libmpi.so => libmpi.so")
        with patch("openmx_environment.runtime_libraries", return_value=libraries):
            with self.assertRaisesRegex(ValueError, "runtime library"):
                self.suite_run("later", reuse_upstream=self.destination)
        self.assertEqual(self.order, [])

    def test_saved_upstream_requires_matching_build_conditions(self):
        self.suite_run()
        self.order.clear()
        path = catalog.build_path(self.root/"new")
        build = catalog.read_json(path)
        build["toolchain"]["precision"] = "binary32"
        path.unlink()
        catalog.save_json(path, build)
        with self.assertRaisesRegex(ValueError, "build.precision"):
            self.suite_run("later", reuse_upstream=self.destination)
        self.assertEqual(self.order, [])

    def test_invalid_plan(self):
        for args in [("--threads", "0"), ("--warmup-pairs", "-1"), ("--pairs", "0"),
                     ("--energy-tol", "nan"), ("--max-wall-ratio", "inf"), ("--max-rss-ratio", "0")]:
            with self.subTest(args=args), self.assertRaises(ValueError):
                self.invoke(*args)
        self.assertFalse(self.destination.exists())


def paired_fixture(case):
    """Share the paired benchmark setup and release its files with the caller."""
    if getattr(BenchmarkTests, "__unittest_skip__", False):
        case.skipTest(BenchmarkTests.__unittest_skip_why__)
    trial = BenchmarkTests()
    case.addCleanup(trial.doCleanups)
    trial.setUp()
    return trial


if __name__ == "__main__":
    unittest.main()
