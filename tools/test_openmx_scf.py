"""Independent examples for the OpenMX standard output reader."""

import unittest

from openmx_scf import FINISH, summarize

STEP = "<DFT> MD= 1 SCF= 2 NormRD = 3.0D-8 Criterion = 1e-7"
OK = "The SCF was achieved at MD= 1"
FAILED = "The SCF was not fully achieved at MD= 2"


def residuals(values, md=1):
    return [f"<DFT> MD= {md} SCF= {k} NormRD = {value} Criterion = 1e-7"
            for k, value in enumerate(values, 1)]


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

    def test_optional_fields_leave_default_summary_unchanged(self):
        lines = [STEP, OK, FINISH]
        self.assertEqual(summarize(lines), {
            "status": "converged", "finished": True, "last_energy_hartree": None,
            "pending_samples": 0, "pending_last": None,
            "steps": [dict(md=1, converged=True, samples=1, best=3e-8,
                           last=3e-8, criterion=1e-7)],
        })
        result = summarize(lines, history=True)
        self.assertEqual(result["steps"][0]["history"], [3e-8])
        self.assertNotIn("diagnosis", result["steps"][0])

    def test_diagnosis_does_not_override_outcome(self):
        for values, pattern in [
                ([1, 2, 1, 2, 1, 2], "oscillation"),
                ([1, 1.01, 1, 1.01, 1, 1.01], "stagnation"),
                ([1, 2, 3, 4, 5, 6], "divergence"),
                ([8, 4, 6, 2, 3, 1], "inconclusive"),
                ([1, .1, .01, .001, .0001, 0], "resolution_limited"),
                ([1, .1], "insufficient")]:
            with self.subTest(pattern=pattern):
                lines = residuals(values) + [OK, FINISH]
                result = summarize(iter(lines), diagnose=True)
                self.assertEqual(result["status"], "converged")
                row = result["steps"][0]
                self.assertEqual(row["diagnosis"]["pattern"], pattern)
                self.assertEqual(row["diagnosis"]["window"], values)
                self.assertNotIn("history", row)

    def test_each_md_uses_its_own_recent_samples(self):
        tail = [9, 2, 1, 2, 1, 2, 1]
        lines = residuals([1]*6) + [OK] + residuals(tail, 2) + [FAILED, FINISH]
        result = summarize(lines, history=True, diagnose=True)
        self.assertEqual(result["status"], "unconverged")
        first, second = result["steps"]
        self.assertEqual(first["diagnosis"]["pattern"], "stagnation")
        self.assertEqual(second["history"], tail)
        self.assertEqual(second["diagnosis"]["window"], tail[1:])
        self.assertEqual(second["diagnosis"]["reversals"], 4)

    def test_pending_verbose_step(self):
        lines = [STEP, OK, "***** MD= 2 SCF= 1 *****", "<DFT> NormRD = 0.25 Criterion = 1e-7"]
        result = summarize(lines, history=True, diagnose=True)
        self.assertEqual(result["status"], "incomplete")
        self.assertEqual(result["pending"]["md"], 2)
        self.assertIsNone(result["pending"]["converged"])
        self.assertEqual(result["pending"]["history"], [0.25])
        self.assertEqual(result["pending"]["diagnosis"]["pattern"], "insufficient")
        self.assertEqual(summarize(lines[:-1] + [FINISH])["status"], "incomplete")

    def test_quiet_steps_have_no_inferred_outcomes(self):
        lines = residuals([1, .5]) + residuals([.25, .125], 2) + [FINISH]
        result = summarize(lines, history=True, diagnose=True)
        self.assertEqual(result["status"], "unknown")
        self.assertEqual(result["status"], summarize(lines)["status"])
        self.assertEqual(result["steps"], [])
        self.assertEqual(result["unreported_steps"][0]["history"], [1, .5])
        self.assertEqual(result["pending"]["history"], [.25, .125])

    def test_invalid_data_during_diagnosis(self):
        for lines in (residuals([1, -1]), residuals(["1D999"]), [STEP, FAILED],
                      [STEP, "***** MD= 2 SCF= 1 *****", FAILED, FINISH],
                      [STEP] + residuals([1], 2) + [FAILED, FINISH]):
            with self.assertRaises(ValueError):
                summarize(lines, history=True, diagnose=True)


if __name__ == "__main__":
    unittest.main()
