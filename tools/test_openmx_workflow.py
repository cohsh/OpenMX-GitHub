"""Exercise the source-to-report workflow with the paired benchmark fixture."""

import os
import unittest
from unittest.mock import patch

import openmx_archive as archive
import openmx_catalog as catalog
import openmx_report
import openmx_suite as suite
import test_openmx_benchmark as fixtures


class WorkflowTests(unittest.TestCase):
    def setUp(self):
        self.trial = fixtures.paired_fixture(self)
        self.root = self.trial.root
        self.trial.suite_run("seed")
        self.trial.order.clear()
        self.store = self.root/"cache"
        self.args = ["--store", self.store, "--revision", "2"*40, "--data", self.root]
        registry = {}
        for n, (side, content) in enumerate((("upstream", "base"), ("candidate", "new")), 1):
            source = self.root/side
            source.mkdir()
            (source/"makefile").write_text("makefile")
            (source/"openmx.c").write_text(content)
            registry[str(n)*40] = catalog.source_id(source)
            self.args.extend(["--"+side+"-source", source])

        def compile_solver(source, config):
            exe = source/"openmx"
            exe.write_bytes((source/"openmx.c").read_bytes())
            exe.chmod(0o700)

        compile_mock = patch("openmx_workflow.compile_solver", side_effect=compile_solver)
        self.compiler = compile_mock.start()
        self.addCleanup(compile_mock.stop)
        for context in (patch.object(catalog, "published_sources", return_value=registry),
                        patch.dict(openmx_report.LABELS, test="Test"),
                        patch.dict(os.environ, CC="mpicc -O2", FC="mpifort -O2", LIB="-lm", MKLROOT="")):
            context.start()
            self.addCleanup(context.stop)

    def workflow(self, name="study", *options):
        argv = ["suite", "workflow", "trial", self.root/name, *self.args, *options]
        return self.trial.command(suite.command, argv)[0]

    def test_automatic_reuse_and_direct_refresh(self):
        first = self.workflow()
        self.assertFalse(first["invalid"])
        self.assertEqual(first["build_reuse"], dict(baseline=False, candidate=False))
        self.assertEqual(len(self.trial.order), 6)
        second = self.workflow("later")
        self.assertFalse(second["invalid"])
        markdown = (self.root/"later"/"summary.md").read_text()
        self.assertIn("Saved upstream measurements", markdown)
        self.assertIn("[Manifest](manifest.json)", markdown)
        self.assertNotIn("benchmarks/history/", markdown)
        self.assertEqual(second["build_reuse"], dict(baseline=True, candidate=True))
        self.assertEqual(second["conditions"]["reuse"]["manifest_sha256"],
                         first["retained"]["manifest_sha256"])
        self.assertEqual(len(self.trial.order), 9)
        self.assertNotIn("reuse", self.workflow("fresh", "--direct")["conditions"])
        self.assertEqual((len(self.trial.order), self.compiler.call_count), (15, 2))
        self.assertEqual(self.workflow("later", "--resume")["conditions"], second["conditions"])
        self.assertEqual(len(self.trial.order), 15)

    def interrupt(self):
        launch = self.trial.launch

        def partial(*args, **kwargs):
            if len(self.trial.order) == 2:
                raise KeyboardInterrupt
            return launch(*args, **kwargs)

        with patch.object(self.trial, "launch", side_effect=partial), self.assertRaises(KeyboardInterrupt):
            self.workflow()

    def test_resume_verifies_completed_attempts(self):
        self.interrupt()
        report, _, plan = suite.load(self.trial.destination)
        row, = archive.record_from_report(report, plan)["cases"]
        self.assertEqual((row["status"], row["reason"]), ("invalid", "incomplete"))
        self.assertEqual(row["baseline"]["wall_seconds"], [])
        self.assertFalse(self.workflow("study", "--resume")["invalid"])
        self.assertEqual(len(self.trial.order), 6)
        self.assertTrue(list((self.trial.destination/"test-1x1").glob(".interrupted-*")))
        self.workflow("study", "--resume")
        self.assertEqual(len(self.trial.order), 6)

    def test_modified_evidence_prevents_resume(self):
        self.interrupt()
        (self.trial.destination/"test-1x1/001-candidate/run.std").write_text("changed")
        with self.assertRaisesRegex(ValueError, "saved measurement failed"):
            self.workflow("study", "--resume")
        self.assertEqual(len(self.trial.order), 2)

    def test_changed_conditions_prevent_resume(self):
        self.interrupt()
        self.trial.hardware["cpu"] = "unknown"
        with self.assertRaisesRegex(ValueError, r"different study conditions.*hardware\.cpu"):
            self.workflow("study", "--resume")
        self.assertEqual(len(self.trial.order), 2)

    def test_changed_input_prevents_resume(self):
        self.interrupt()
        (self.trial.destination/"inputs/test.dat").write_text("changed")
        with self.assertRaises(ValueError):
            self.workflow("study", "--resume")
        self.assertEqual(len(self.trial.order), 2)

    def test_missing_basis_prevents_build(self):
        self.trial.pao.unlink()
        with self.assertRaisesRegex(ValueError, "missing PAO/"):
            self.workflow()
        self.compiler.assert_not_called()
        self.assertFalse(self.store.exists())

    def test_changed_source_prevents_build(self):
        (self.root/"candidate/openmx.c").write_text("changed")
        with self.assertRaisesRegex(ValueError, "registered revision"):
            self.workflow()
        self.compiler.assert_not_called()
