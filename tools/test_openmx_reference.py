"""Exercise private storage with synthetic fixed-suite measurements."""

from concurrent.futures import ThreadPoolExecutor
from threading import Event
import unittest
from unittest.mock import patch

import openmx_catalog as catalog
import openmx_reference as reference
import openmx_suite as suite
import test_openmx_benchmark as fixtures


class ReferenceTests(unittest.TestCase):
    def setUp(self):
        self.trial = fixtures.paired_fixture(self)
        root = self.trial.root
        self.source = root / "source"
        self.source.mkdir()
        for name in ("openmx.c", "makefile", "openmx.o"):
            (self.source / name).write_text(name)
        registry = patch.object(catalog, "published_sources", return_value={"1"*40: catalog.source_id(self.source)})
        registry.start()
        self.addCleanup(registry.stop)
        self.store = root / "store"
        self.baseline = root / "base"

    def save(self, name="study"):
        result, code = self.trial.command(reference.command, ["reference", self.trial.root / name,
            "--source", self.source, "--baseline", self.baseline, "--destination", self.store])
        self.assertEqual(code, int(result["status"] == "incomplete"))
        folder = self.store / "studies" / result["conditions_sha256"] / result["manifest_sha256"]
        return result, folder

    def test_concurrent_recipe_reuses_first_result(self):
        store = reference.private_root(self.store, self.source)
        key = ("recipes", "a"*64)
        started = Event()
        lock = suite.exclusive_lock

        def acquire(path, *, wait):
            started.set()
            return lock(path, wait=wait)

        def lookup():
            with reference.snapshot(store, *key) as (folder, new):
                return new, (folder/"result").read_text()

        with ThreadPoolExecutor(max_workers=1) as pool:
            with reference.snapshot(store, *key) as (folder, new):
                self.assertTrue(new)
                with patch.object(suite, "exclusive_lock", side_effect=acquire):
                    second = pool.submit(lookup)
                    second.add_done_callback(lambda _: started.set())
                    started.wait()
                (folder/"result").write_text("complete")
            self.assertEqual(second.result(), (False, "complete"))

    def test_replay_and_repeated_storage(self):
        report = self.trial.suite_run()
        run = self.trial.destination / "test-1x1/001-baseline"
        (run / "scratch.dat").write_text("extra")
        (self.source / "openmx.c").write_text("other source")
        with self.assertRaises(ValueError):
            self.save()
        self.assertFalse(self.store.exists())
        (self.source / "openmx.c").write_text("openmx.c")
        result, saved = self.save()
        self.assertEqual(suite.load(saved)[0], report)
        self.assertEqual(self.save(), (result, saved))
        self.assertFalse((saved / run.relative_to(self.trial.destination) / "scratch.dat").exists())
        source = self.store / "sources" / result["source_id"]
        self.assertEqual(catalog.source_id(source), catalog.source_id(self.source))
        self.assertFalse((source / "openmx.o").exists())
        executable = self.store / "builds" / result["binary_sha256"] / "openmx"
        self.assertEqual(catalog.build(executable), catalog.build(self.baseline))
        self.assertEqual(suite.Upstream(saved).origin["manifest_sha256"], result["manifest_sha256"])

        candidate = self.trial.root / "new"
        candidate.write_text("later")
        catalog.build_path(candidate).unlink()
        catalog.record_build(candidate, "3"*40, None, None, None)
        self.trial.suite_run("later")
        _, later = self.save("later")
        self.assertEqual(saved.parent, later.parent)
        self.assertNotEqual(saved, later)
        self.assertEqual(list(source.parent.iterdir()), [source])
        self.assertEqual(list(executable.parent.parent.iterdir()), [executable.parent])
        (self.source / "openmx.c").write_text("changed")
        with self.assertRaises(ValueError):
            self.save()
        self.assertEqual((source / "openmx.c").read_text(), "openmx.c")

    def test_preserve_failed_comparison_without_reuse(self):
        report = self.trial.suite_run(energy="-4")
        result, saved = self.save()
        self.assertEqual(result["status"], "incomplete")
        self.assertEqual(suite.load(saved)[0], report)
        with self.assertRaises(ValueError):
            suite.Upstream(saved)


if __name__ == "__main__":
    unittest.main()
