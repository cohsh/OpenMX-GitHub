"""Verify selection, separation of controls and attribution of solver costs."""

import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch

import openmx_catalog as catalog
import openmx_study as study


class StudyTests(unittest.TestCase):
    def test_stage_fractions_preserve_pairs(self):
        runs = [dict(wall_seconds=t, scf_samples=[7],
                     stages={"DFT": dict(max_seconds=t), "Force": dict(max_seconds=x),
                             "Poisson": dict(max_seconds=y), "Stress": dict(max_seconds=0)})
                for t, x, y in ((10, 6, 2), (10, 7, 1), (100, 3, 80))]
        profile = study.stage_profile(runs)
        self.assertEqual(profile["bottleneck"], "Force")
        self.assertEqual(profile["stages"]["Poisson"]["wall_fraction"]["median"], 0.2)
        self.assertEqual(profile["omitted"], ["Stress"])
        runs[1]["scf_samples"] = [8]
        with self.assertRaisesRegex(ValueError, "SCF work"):
            study.stage_profile(runs)

    def test_proposals_rank_by_summed_wall_time(self):
        def runs(wall, force):
            return [dict(wall_seconds=wall, scf_samples=[7],
                         stages={"DFT": dict(max_seconds=wall), "Force": dict(max_seconds=force),
                                 "Poisson": dict(max_seconds=1)}) for _ in range(2)]
        plans = [dict(id="p", stage="Poisson", method="reuse", stage_speedup=2),
                 dict(id="f", stage="Force", method="pairs", stage_speedup=2),
                 dict(id="x", stage="Mixing", method="work arrays", stage_speedup=3)]
        small = study.stage_profile(runs(4, 2), proposals=plans)
        large = study.stage_profile(runs(10, 1), proposals=plans, attempted=["p"])
        self.assertEqual([row["id"] for row in small["ranked"]], ["f", "p"])
        self.assertEqual(small["unmeasured"], ["x"])
        self.assertEqual([row["id"] for row in large["ranked"]], ["f"])
        ranked = study.rank_proposals(dict(small=small, large=large, failed=dict(reason="scf")))
        self.assertEqual([(row["id"], list(row["cases"])) for row in ranked],
                         [("f", ["small", "large"]), ("p", ["small"])])
        self.assertAlmostEqual(ranked[0]["estimated_speedup"], 14/12.5)
        self.assertAlmostEqual(ranked[1]["estimated_speedup"], 14/13.5)
        with TemporaryDirectory() as folder:
            path = Path(folder)/"plan.json"
            path.write_text(json.dumps(dict(proposals=plans, attempted=["p"])), encoding="utf-8")
            self.assertEqual(study.hypotheses(path), (plans, ["p"]))
            path.write_text(json.dumps(dict(proposals=[dict(id="p")])), encoding="utf-8")
            with self.assertRaisesRegex(ValueError, "expected proposals"):
                study.hypotheses(path)

    def test_focus(self):
        standard = [dict(version="v1", set="standard", case=None)]
        self.assertEqual(study.focus([]), standard)
        self.assertEqual(study.focus(["README.md"]), standard)
        for path in ("Divide_Conquer_LNO.c", "lno_solver.h", "lno_cuda.h", "LNO.c"):
            self.assertEqual(study.focus([path]), standard + [
                dict(version="v1", set="large", case="silicon-lno")])
        for path in ("dc_solver.h", "Divide_Conquer_Dosout.c", "Divide_Conquer.c"):
            self.assertEqual([r["case"] for r in study.focus([path])], [None, "diamond-dc"])
        for path in ("order_n_cluster.h", "Eigen_lapack.c", "force_density.c", "truncation.c"):
            cases = [r["case"] for r in study.focus([path, path])]
            self.assertEqual(cases[:3], [None, "diamond-dc", "diamond-krylov"])
        self.assertIn("methane-ef", [r["case"] for r in study.focus(["Free_Arrays.c"])])
        selected = study.focus(["source/Force.c", "force_projector.c", "Force.c"])
        self.assertEqual(selected[0], standard[0])
        self.assertEqual([row["set"] for row in selected], ["standard", "large", "scaling", "size"])
        all_cases = study.focus([terms[0]+".c" for terms, *_ in study.FOCUS])
        self.assertEqual(len(all_cases), len(study.FOCUS)+1)
        for row in all_cases[1:]:
            spec = catalog.definition(row["version"])
            self.assertIn(row["case"], spec["sets"][row["set"]]["cases"])

    def test_radial_focus(self):
        expected = [("v1", "standard", None), ("v1", "scaling", "gaas-soc"),
                    ("v2", "size", "d64-k2")]
        files = ["FT_ProductPAO.c", "Spherical_Bessel.c", "source/radial_transform.h",
                 "radial_interpolation.h",
                 "Dr_KumoF.c", "VH_AtomF.c", "Dr_VNAF.c", "PhiF.c"]
        for paths in [[name] for name in files] + [files]:
            self.assertEqual([(r["version"], r["set"], r["case"]) for r in study.focus(paths)], expected)

    def test_repeated_two_center_and_band_work(self):
        for path in ("Set_Nonlocal.c", "Set_ProExpn_VNA.c", "Set_OLP_Kin.c",
                     "neighbor_pairs.h", "RF_BesselF.c"):
            cases = [row["case"] for row in study.focus([path, path])]
            self.assertEqual(cases, [None, "methane-ef", "gaas-soc", "d64-k2"])
        for path in ("band_solver.c", "band_solver.h"):
            self.assertIn("d64-k2", [row["case"] for row in study.focus([path])])

    def test_hartree_focus(self):
        files = ["eh0.c", "eh0.h", "Total_Energy.c"]
        for paths in [[name] for name in files] + [files]:
            self.assertEqual([r["case"] for r in study.focus(paths)], [None, "methane-ef", "d64-k2"])

    @staticmethod
    def series():
        def timing(seconds):
            return dict(wall_seconds=[seconds], elapsed_seconds=[seconds], peak_rss_kib=[4096],
                        scf_samples=[[3, 2]], dft_seconds_per_scf_sample=0.12,
                        stages={"DFT": 0.6, "Force": 0.1, "Diagonalization": 0.4, "Stress": "unknown"})

        def sample(threads, seconds):
            return dict(name="d64-k2", atoms=64, orbitals=256, kgrid=[2]*3, environment_id="cpu",
                        layout=dict(ranks=1, threads=threads), baseline=timing(12), candidate=timing(seconds),
                        status="passed", reason="valid", regressions=[], maximum_difference={})

        return dict(date="2026-01-01", version="v2", set="scaling", reference="upstream",
                    profile=False, baseline="a"*40, candidate="b"*40, baseline_sha256="c"*64,
                    candidate_sha256="d"*64, method={}, pairs=1, warmup_pairs=0,
                    cases=[sample(1, 8), sample(4, 3)], scaling_checks=[dict(valid=True)])

    def report(self, record):
        contexts = {"cpu": dict(hardware=dict(gpu_count=0, cpu="Model"))}
        with patch("openmx_archive.history", return_value=([record], contexts)):
            result = study.analyze([])
        return result["status"], result["studies"][0]["points"][-1]

    def test_timing(self):
        status, point = self.report(self.series())
        self.assertEqual(status, "passed")
        self.assertEqual(point["full_mesh_points"], 8)
        self.assertEqual(point["reference_over_candidate"], 4)
        self.assertAlmostEqual(point["scaling"]["efficiency"], 2/3)
        cost = point["candidate"]
        self.assertEqual(cost["scf_samples"], [5])
        self.assertAlmostEqual(cost["dft_seconds_per_scf_sample"], 0.12)
        self.assertEqual(list(cost["bottlenecks_seconds"]), ["Diagonalization", "Force"])
        self.assertEqual(cost["band_exchange_seconds"], "unknown")

    def test_distinct_failures(self):
        record = self.series()
        row = record["cases"][1]
        row.update(status="regression", regressions=["peak_rss_kib"])
        self.assertEqual(self.report(record)[0], "regression")
        record["scaling_checks"][0]["valid"] = False
        status, point = self.report(record)
        self.assertEqual(status, "incomplete")
        self.assertEqual(point["scaling"], dict(valid=False))
        self.assertEqual(point["reference_over_candidate"], 4)
        row.update(status="invalid", regressions=[], reason="unconverged")
        status, point = self.report(record)
        self.assertEqual(status, "incomplete")
        self.assertIsNone(point["reference_over_candidate"])
        self.assertNotIn("candidate", point)
