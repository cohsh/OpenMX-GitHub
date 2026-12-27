"""Static build diagnostics with synthetic compiler and library names."""

import io
import json
import os
import tempfile
import unittest
from contextlib import redirect_stdout
from pathlib import Path
from types import SimpleNamespace
from unittest.mock import patch

import openmx_build as build


class BuildTests(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory(dir=os.getcwd())
        self.addCleanup(folder.cleanup)
        self.src = Path(folder.name)
        for name in ("openmx.c", "openmx_common.h", "lapack_prototypes.h"):
            (self.src / name).touch()
        self.make = self.src / "makefile"
        self.make.write_text("CC=mpicc\nFC=mpifort\nLIB=-lscalapack\n", encoding="utf-8")
        self.patch(patch.dict(os.environ, {"PATH": ""}, clear=True))
        self.which = self.patch(patch.object(build.shutil, "which", side_effect=lambda name: name))
        self.patch(patch("subprocess.Popen", side_effect=AssertionError("unexpected execution")))

    def patch(self, context):
        self.addCleanup(context.stop)
        return context.start()

    def issues(self, level, **overrides):
        report = build.diagnose(self.src, overrides)
        return {c["item"] for c in report["checks"] if c["status"] == level}

    def test_make_options(self):
        text = ("# CC=unused\nCC = mpiicx -I${MKLROOT}/include\n"
                "FC=mpiifx\nLIBELPADIR=elpa\nFC += -I$(LIBELPADIR)\n"
                "LIB = -lfirst \\\n -lsecond # note\n\tCC=recipe\n")
        values = build.settings(text, {"MKLROOT": "sdk"})
        self.assertEqual(values["CC"], "mpiicx -Isdk/include")
        self.assertEqual(values["FC"], "mpiifx -Ielpa")
        self.assertEqual(values["LIB"].split(), ["-lfirst", "-lsecond"])
        self.assertEqual(build.settings(text, {"FC": "mpifort"})["FC"], "mpifort")

    def test_unsupported_make_expression(self):
        self.make.write_text("CC=$(shell choose-compiler)\nFC=mpifort\n", encoding="utf-8")
        self.assertIn("CC", self.issues("review"))
        self.assertEqual(build.settings("ifdef MODE\nCC=x\nendif", {}), {})

    def test_missing_compiler_and_incomplete_source(self):
        self.which.side_effect = lambda name: None if name == "mpifort" else name
        (self.src / "openmx.c").unlink()
        self.assertEqual(self.issues("error"), {"FC", "openmx.c"})

    def test_mpi_family_mismatch(self):
        self.assertIn("MPI", self.issues("error", CC="mpicc.openmpi", FC="mpifort.mpich"))
        self.assertIn("MPI", self.issues("error", CC="mpiicx", LIB="-lmkl_blacs_openmpi_lp64"))
        self.assertIn("MPI", self.issues("review"))

    def test_incompatible_numeric_options(self):
        errors = self.issues("error", LIB="-lmkl_intel_ilp64 -lgomp -liomp5")
        self.assertEqual(errors, {"integer ABI", "OpenMP"})
        os.environ["OMP_NUM_THREADS"] = "0"
        self.assertIn("OpenMP", self.issues("review"))

    def test_platform_and_library_evidence(self):
        include = self.src / "inc"
        include.mkdir()
        (include / "mpi.h").touch()
        (include / "fftw3.h").touch()
        for system, suffix in (("Darwin", ".dylib"), ("Linux", ".so")):
            with self.subTest(system=system), patch.object(
                    os, "uname", return_value=SimpleNamespace(sysname=system, machine="cpu"), create=True):
                for lib in ("mkl_core", "mkl_blacs_intelmpi_lp64", "mkl_scalapack_lp64"):
                    (self.src / ("lib" + lib + suffix)).touch()
                seen = self.issues("observed", CC="mpiicx -I inc",
                                   LIB="-L . -lmkl_core -lmkl_blacs_intelmpi_lp64 -lmkl_scalapack_lp64")
                self.assertTrue({"mpi.h", "fftw3.h", "BLAS", "LAPACK", "ScaLAPACK",
                                 "BLACS", "FFTW3"}.issubset(seen))

    def test_cli_does_not_print_raw_options_or_paths(self):
        command = ["openmx_build.py", "--source", str(self.src), "--cc", "mpicc -DUNRELATED=42"]
        for options in ([], ["--json"]):
            with patch.object(build.sys, "argv", command + options), redirect_stdout(io.StringIO()) as out:
                self.assertEqual(build.main(), 0)
            text = out.getvalue()
            self.assertNotIn(str(self.src), text)
            self.assertNotIn("UNRELATED", text)
            if options:
                self.assertEqual(json.loads(text)["status"], "review")
            else:
                self.assertIn("review", text)


if __name__ == "__main__":
    unittest.main()
