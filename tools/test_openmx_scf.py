"""Independent examples for the OpenMX standard output reader."""

import unittest

from openmx_scf import FINISH, summarize

STEP = "<DFT> MD= 1 SCF= 2 NormRD = 3.0D-8 Criterion = 1e-7"
OK = "The SCF was achieved at MD= 1"
FAILED = "The SCF was not fully achieved at MD= 2"


class ReportTests(unittest.TestCase):
    def test_complete(self):
        result = summarize([STEP, "  Utot  = -1.250", OK, FINISH])
        self.assertEqual(result["status"], "converged")
        self.assertEqual(result["last_energy_hartree"], -1.25)
        self.assertEqual(result["steps"][0]["last"], 3e-8)

    def test_finished_with_failed_step(self):
        result = summarize([STEP.replace("MD= 1", "MD= 2"), FAILED, STEP, OK, FINISH])
        self.assertEqual(result["status"], "unconverged")
        self.assertEqual([s["samples"] for s in result["steps"]], [1, 1])

    def test_band_counts_are_local(self):
        lines = ["<Band_DFT> rank=0 points=3 vectors=1 overlap=1 cache_bytes=768",
                 "<Band_DFT> rank=0 solves=6 solver_seconds=1.25",
                 "<Band_DFT> rank=1 solves=4 solver_seconds=1",
                 "<Band_DFT> rank=0 solves=3 solver_seconds=0.25"]
        ranks = summarize(lines + [OK, FINISH])["band_by_rank"]
        self.assertEqual(ranks["0"], dict(solves=9, solver_seconds=1.5, peak_cache_bytes=768))
        self.assertEqual(ranks["1"]["solves"], 4)
        self.assertNotIn("peak_cache_bytes", ranks["1"])
        self.assertNotIn("band_by_rank", summarize([OK, FINISH]))

    def test_missing_evidence(self):
        self.assertEqual(summarize([STEP, OK])["status"], "incomplete")
        self.assertEqual(summarize([STEP, FINISH])["status"], "unknown")
        self.assertEqual(summarize([FINISH])["status"], "unknown")
        self.assertEqual(summarize([OK, STEP, FINISH])["status"], "incomplete")

    def test_bad_stream(self):
        for lines in ([STEP.replace("3.0D-8", "NaN")], ["Utot = inf"], [STEP, FAILED, FINISH],
                      ["<DFT> NormRD = ****"], [OK, FINISH, OK]):
            with self.assertRaises(ValueError):
                summarize(lines)


if __name__ == "__main__":
    unittest.main()
