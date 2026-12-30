"""Independent paired timings and isolated direct-process measurement checks."""

import json
import os
from pathlib import Path
import sys
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from openmx_performance import check_conditions, compare, launcher_args, main, measure, peak_kib, rank_peaks
from test_openmx_convergence import run_record
from test_openmx_input import SAMPLE
from test_openmx_profile import PROFILE
from openmx_profile import read_profile


def observation(wall, rss, ranks=1, energy=-5):
    row = run_record(energy, 0.25)
    row.update(wall_seconds=wall, peak_rss_kib=rss, mpi_ranks=ranks, omp_threads=2,
               elapsed_seconds=wall-1, stages={"DFT": dict(min_seconds=1, max_seconds=wall-2)})
    return row


class PerformanceTests(unittest.TestCase):
    def test_paired_layouts(self):
        runs = [observation(12, 200), observation(6, 120, 2),
                observation(10, 240), observation(5, 100, 2, -4.5)]
        runs[1]["forces_ha_bohr"] = [[0.5, -0.5, 0]]
        with patch("openmx_results.read_run", side_effect=runs):
            result = compare([(Path("a1"), Path("b1")), (Path("a2"), Path("b2"))])
        self.assertEqual(result["wall_seconds"]["baseline"], dict(min=10, median=11, max=12))
        self.assertEqual(result["wall_seconds"]["paired_ratios"]["median"], 2)
        self.assertEqual(result["layouts"]["candidate"]["mpi_ranks"], 2)
        self.assertEqual(result["max_rank_stage_seconds"]["DFT"]["baseline"]["median"], 9)
        self.assertEqual(result["peak_rss_kib"]["baseline_over_candidate"], 2)
        self.assertEqual(result["max_abs_delta"]["energy_hartree"], 0.5)
        self.assertEqual(result["max_abs_delta"]["force_ha_bohr"], 0.25)
        self.assertIsNone(result["max_abs_delta"]["stress_ha_bohr3"])

    def test_mixed_pair_order_and_rank_spread(self):
        runs = [observation(t, 100, ranks=2) for t in (7, 6, 6, 8)]
        for row in runs:
            row["stages"].update(A=dict(min_seconds=1.0, max_seconds=2.5),
                                 B=dict(min_seconds=0.1, max_seconds=0.2))
        with patch("openmx_results.read_run", side_effect=runs):
            result = compare([(Path("a1"), Path("b1")), (Path("a2"), Path("b2"))], top=1)
        self.assertEqual(result["timing_order_reversals"], ["wall_seconds", "elapsed_seconds"])
        tables = result["max_rank_stage_seconds"]
        self.assertEqual(list(tables), ["A"])
        self.assertEqual(tables["A"]["candidate_rank_range_seconds"]["median"], 1.5)
        self.assertEqual(tables["A"]["paired_ratios"]["median"], 1)

    def test_internal_clock_only(self):
        runs = [observation(12, None), observation(6, None)]
        runs[1].update(wall_seconds=None, stages={})
        with patch("openmx_results.read_run", side_effect=runs):
            result = compare([(Path("a"), Path("b"))])
        self.assertIsNone(result["wall_seconds"]["baseline_over_candidate"])
        self.assertEqual(result["elapsed_seconds"]["baseline_over_candidate"], 11/5)
        self.assertIsNone(result["max_rank_stage_seconds"]["DFT"]["candidate"])

    def test_reject_invalid_pairs(self):
        a, b = Path("a"), Path("b")
        for change in (dict(status="unconverged"), dict(grid=[7, 8, 8]), dict(species=["He"])):
            runs = [observation(10, 100), observation(9, 100)]
            runs[1].update(change)
            with patch("openmx_results.read_run", side_effect=runs), self.assertRaises(ValueError):
                compare([(a, b)])
        with self.assertRaises(ValueError):
            compare([(a, a)])

    def test_zero_exit_with_failed_scf(self):
        args = ["measure.py", "measure", "run", "--exe", "openmx", "--input", "case.dat"]
        record = dict(observation(2, 100), status="unconverged", scf_samples=[25])
        with patch.object(sys, "argv", args), patch("openmx_performance.measure",
                return_value=dict(returncode=0)), patch("openmx_results.read_run", return_value=record):
            report, status = main()
        self.assertEqual(status, 1)
        self.assertEqual(report["returncode"], 0)
        self.assertEqual(report["status"], "unconverged")

    def test_compare_profile_and_scaling(self):
        left = dict(observation(10, 100), input_sha256="same")
        right = dict(observation(6, 100, ranks=2), input_sha256="same",
                     profile=read_profile(PROFILE.splitlines(), 2))
        paths = [(Path("base"), Path("large"))]
        with patch("openmx_results.read_run", side_effect=[left, right]):
            report = compare(paths, top=1, scaling=True)
        self.assertEqual(report["parallel_efficiency"]["elapsed_seconds"], 0.9)
        self.assertEqual(report["max_rank_peak_rss_kib"]["End"]["candidate"]["median"], 8192)
        self.assertEqual(list(report["max_rank_kernel_seconds"]), ["Matrix assembly"])
        self.assertIsNone(report["max_rank_kernel_seconds"]["Matrix assembly"]["paired_ratios"])
        with patch("openmx_results.read_run", side_effect=[left, dict(right, input_sha256="different")]):
            with self.assertRaisesRegex(ValueError, "input.dat"):
                compare(paths)

    def test_scaling_rejects_a_changed_executable(self):
        base = dict(observation(10, 200), input_sha256="same", executable_sha256="first")
        candidate = dict(base, mpi_ranks=2, executable_sha256="second")
        with patch("openmx_results.read_run", side_effect=[base, candidate]):
            with self.assertRaisesRegex(ValueError, "different builds"):
                compare([(Path("a"), Path("b"))], scaling=True)
        with patch("openmx_results.read_run", side_effect=[base, dict(base, cuda_backends=["grid"])]):
            with self.assertRaisesRegex(ValueError, "different CUDA backends"):
                compare([(Path("a"), Path("b"))], scaling=True)

    def test_directory_and_stdout_are_one_observation(self):
        with tempfile.TemporaryDirectory(dir=".") as tmp:
            path = Path(tmp)
            (path / "run.std").touch()
            with self.assertRaisesRegex(ValueError, "distinct"):
                compare([(path, path / "run.std")])

    def test_rank_memory_and_launcher(self):
        from openmx_benchmark import evidence
        self.assertEqual(launcher_args("mpiexec -n {ranks}", 3), ["mpiexec", "-n", "3"])
        with self.assertRaises(ValueError):
            launcher_args("mpiexec -n 2", 3)
        with tempfile.TemporaryDirectory(dir=".") as tmp:
            root = Path(tmp)
            for rank, rss in enumerate([100, 80, 120]):
                path = root / f"worker-{rank}.json"
                path.write_text(json.dumps(dict(rank=rank, returncode=0, peak_rss_kib=rss)))
            self.assertEqual(rank_peaks(root, 3), [100, 80, 120])
            for name in ("input.dat", "metrics.json", "run.std", "trial.out"):
                (root / name).touch()
            direct = evidence(root, 1)
            mpi = evidence(root, 3)
            self.assertEqual(len(mpi), len(direct)+3)
            path.write_text(json.dumps(dict(rank=2, returncode=0, peak_rss_kib=120, tasks=2)))
            self.assertNotEqual(mpi, evidence(root, 3))
            self.assertEqual(direct, evidence(root, 1))
            path.write_text(json.dumps(dict(rank=0, returncode=0, peak_rss_kib=120)))
            with self.assertRaises(ValueError):
                rank_peaks(root, 3)

    def test_cpu_source_identity_includes_build_rules(self):
        from openmx_catalog import source_id
        with tempfile.TemporaryDirectory(dir=".") as folder:
            source = Path(folder)
            (source / "openmx.c").write_text("int main(void) { return 0; }\n")
            rules = source / "makefile"
            rules.write_text("CC = cc\n")
            initial = source_id(source)
            (source / "openmx.o").write_bytes(b"object")
            self.assertEqual(source_id(source), initial)
            rules.write_text("CC = cc -O2\n")
            self.assertNotEqual(source_id(source), initial)
            rules.write_text("CC = cc\n")
            (source / "solver.h").write_text("void solve(void);\n")
            self.assertNotEqual(source_id(source), initial)

    def test_current_results_require_matching_cpu_sources(self):
        from openmx_report import current_comparisons
        study = dict(version="v1", set="standard", reference="upstream", baseline="a"*40,
                     candidate="b"*40, date="2026-02-01", profile=False, cases=[dict(environment_id="cpu")])
        ids = {study["candidate"]: "current"}
        stale = dict(study, date="2026-02-02", candidate="c"*40)
        studies = [stale, dict(study, reference="before"), dict(study, profile=True)]
        self.assertEqual(current_comparisons(studies, ids, "current"), [])
        studies.append(study)
        self.assertEqual(current_comparisons(studies, ids, "current"), [study])
        self.assertEqual(current_comparisons(studies, ids, "changed"), [])

    def test_current_tables_exclude_old_sources_even_on_other_processors(self):
        from openmx_report import current_comparisons, model_groups
        contexts = {name: dict(hardware=dict(cpu=name[0], gpu_count=0))
                    for name in ("a1", "a2", "b1")}

        def record(key, day, candidate):
            return dict(version="v1", set="standard", reference="upstream", baseline="a"*40,
                        candidate=candidate, date=day, profile=False, cases=[dict(environment_id=key)])

        first = record("a1", "2026-02-01", "b"*40)
        second = record("a2", "2026-02-02", "b"*40)
        older = record("b1", "2026-02-01", "c"*40)
        extra = dict(first, set="large")
        studies = [first, second, older, extra, dict(older, set="large"),
                   dict(first, reference="before"), dict(first, profile=True),
                   dict(second, date="2026-02-01"), dict(second, candidate=older["candidate"])]
        sources = {first["candidate"]: "current", older["candidate"]: "old"}
        current = current_comparisons(studies, sources, "current")
        self.assertEqual(model_groups(current, contexts), {"a": [second, first, extra]})
        mixed = dict(first, cases=first["cases"]+older["cases"])
        with self.assertRaisesRegex(ValueError, "one environment"):
            model_groups([mixed], contexts)

    def test_remeasurements_replace_only_matching_workloads(self):
        from openmx_report import current_comparisons, published_comparisons
        contexts = {key: dict(hardware=dict(cpu=cpu, gpu_count=0, memory_kib=ram))
                    for key, cpu, ram in (("a", "A", 1024), ("b", "A", 1032), ("c", "C", 1024))}
        old, new = "a"*40, "b"*40
        sources = {old: "old", new: "new"}
        def run(name, env, sha, status="passed"):
            case = dict(name=name, environment_id=env, layout=dict(ranks=1, threads=4), status=status)
            return dict(version="v3", set="materials", reference="upstream", baseline="c"*40,
                        date="2026-12-29", profile=False, candidate=sha, cases=[case])

        original = run("ag", "a", old)
        copper = run("cu", "a", old)
        other = run("ag", "c", old)
        retry = run("ag", "b", new, "invalid")
        inputs = [original, copper, other, retry, dict(original, reference="before"),
                  dict(other, profile=True)]
        visible, earlier = published_comparisons(inputs, sources, "new", contexts)
        self.assertEqual(visible, [retry, copper, other])
        self.assertEqual(earlier, {old})
        visible, earlier = published_comparisons(inputs, sources, "unmeasured", contexts)
        self.assertCountEqual(visible, [copper, other, retry])
        self.assertEqual(earlier, {old, new})
        self.assertEqual(current_comparisons(inputs, sources, "unmeasured"), [])

    def test_unmeasured_standard_is_explicit(self):
        from openmx_report import UNMEASURED, direct_tables
        for page in (True, False):
            lines = list(direct_tables({}, {}, page=page))
            self.assertIn(UNMEASURED, lines)
            self.assertEqual(any("Not measured" in line for line in lines), page)
            self.assertFalse(any("<svg" in line for line in lines))

    def test_upstream_precedes_newer_incremental_study(self):
        from openmx_report import latest
        first = dict(version="v1", set="standard", reference="upstream", baseline="a"*40,
                     date="2026-01-01", profile=False, cases=[dict(environment_id="cpu")])
        repeat = dict(first, date="2026-01-02")
        change = dict(first, reference="before", baseline="b"*40, date="2026-01-03")
        profile = dict(change, profile=True, date="2026-01-04")
        self.assertEqual(latest([change, repeat, first, profile]), [repeat, change])
        retry = dict(repeat, candidate="c"*40)
        self.assertEqual(latest([repeat, first, retry]), [repeat, retry])

    def test_archived_scaling_requires_pair_validation(self):
        from openmx_archive import scaling_series
        def item(threads, seconds):
            return dict(name="example", layout=dict(ranks=1, threads=threads),
                        candidate=dict(wall_seconds=seconds, elapsed_seconds=seconds))
        record = dict(set="scaling", cases=[item(1, [8, 7, 9]), item(4, [2, 3, 4])],
                      scaling_checks=[dict(valid=False)])
        self.assertIsNone(next(scaling_series(record))[2])
        record["scaling_checks"][0]["valid"] = True
        cost = next(scaling_series(record))[2]
        self.assertAlmostEqual(cost["wall_seconds"]["baseline_over_candidate"], 8/3)
        self.assertAlmostEqual(cost["parallel_efficiency"]["wall_seconds"], 2/3)

    def test_placement_and_toolchain(self):
        state = dict(ranks=1, threads=2, nodes=1, ranks_per_node=[1], cpu_masks=[[0, 1]],
                     affinity_width=[2], thread_runtime=2, transport="none", gpu_count=0,
                     gpus_per_rank=[0], active_cores=1, libraries=["mpi"])
        first = dict(environment_id="a", observed=state,
                     context=dict(binding=dict(launcher="direct"), build=dict(c=dict(version="1.0"))))
        check_conditions(first, dict(first, observed=dict(state, active_cores=2)))
        with self.assertRaisesRegex(ValueError, "observed.libraries"):
            check_conditions(first, dict(first, observed=dict(state, libraries=["mpi", "openmp"])))
        with self.assertRaisesRegex(ValueError, "cpu_masks"):
            check_conditions(first, dict(first, observed=dict(state, cpu_masks=[[2, 3]])))
        mpi = dict(environment_id="b", observed=dict(state, ranks=2, threads=1, transport="unknown"),
                   context=dict(first["context"], binding=dict(launcher="mpiexec")))
        with self.assertRaisesRegex(ValueError, "launcher"):
            check_conditions(first, mpi)
        check_conditions(first, mpi, scaling=True)
        mpi["context"]["build"] = dict(c=dict(version="2.0"))
        with self.assertRaisesRegex(ValueError, "build.c.version"):
            check_conditions(first, mpi, scaling=True)
        with self.assertRaisesRegex(ValueError, "missing environment"):
            check_conditions(first, {})

    def test_dft_rate_and_variability(self):
        runs = [dict(observation(t, 100), scf_samples=[2, 3]) for t in (12, 7, 22, 12)]
        with patch("openmx_results.read_run", side_effect=runs):
            report = compare([(Path("a"), Path("b")), (Path("c"), Path("d"))])
        rate = report["dft_seconds_per_scf_sample"]
        self.assertEqual(rate["baseline"]["median"], 3)
        self.assertEqual(rate["candidate"]["median"], 1.5)
        self.assertEqual(report["wall_seconds"]["mad"], {"baseline": 5, "candidate": 2.5})

    def test_gpu_solver_selection(self):
        from openmx_schema import gpu_paths
        for suite, case, path in (("standard", "bcc-fe", "grid"), ("standard", "gaas-soc", "grid"),
                                  ("large", "silicon-lno", "lno+grid")):
            self.assertEqual(gpu_paths("v1", suite, "upstream", [case], False),
                             dict(baseline="nvblas", candidate=path))
        for cases in (["silicon-lno"], ["bcc-fe", "gaas-soc"]):
            with self.assertRaises(ValueError):
                gpu_paths("v1", "standard", "upstream", cases, False)

    def test_nvblas_dispatch(self):
        from openmx_performance import NVBLAS_TRACE, gpu_dgemm
        with tempfile.TemporaryDirectory(dir=".") as root:
            directory = Path(root)
            trace = directory / NVBLAS_TRACE
            cpu = "[NVBLAS] dgemm[cpu]: ta=N, tb=N, m=64, n=64, k=64\n"
            trace.write_text(cpu)
            self.assertEqual(gpu_dgemm(directory), 0)
            trace.write_text(cpu + cpu.replace("[cpu]", "[gpu]"))
            self.assertEqual(gpu_dgemm(directory), 1)

    def test_rss_units(self):
        self.assertEqual(peak_kib(8192, "darwin"), 8)
        self.assertEqual(peak_kib(8192, "linux"), 8192)

    @unittest.skipUnless(hasattr(os, "wait4") and sys.platform in ("linux", "darwin"),
                         "requires Linux or macOS wait4")
    @patch("openmx_environment.probe", return_value="")
    def test_direct_command_and_failed_child(self, discovery):
        with tempfile.TemporaryDirectory(dir=".") as root:
            directory = Path(root) / "new"
            source = Path(root) / "sample.dat"
            source.write_text(SAMPLE, encoding="utf-8")
            exe = Path(sys.executable)
            usage = SimpleNamespace(ru_maxrss=8192)
            with patch("subprocess.Popen") as launch, patch("os.wait4", return_value=(1, 256, usage)):
                for variable in ("OPENMX_LNO_BACKEND", "OPENMX_GRID_BACKEND"):
                    with self.assertRaisesRegex(ValueError, variable):
                        measure(directory, exe, source, 3, environment={variable: "cuda"})
                self.assertFalse(directory.exists())
                metrics = measure(directory, exe, source, 3)
                self.assertEqual(launch.call_args[0][0], [str(exe.resolve()), "input.dat", "-nt", "3"])
                self.assertFalse(launch.call_args[1].get("shell"))
                self.assertEqual(metrics["returncode"], 1)
                self.assertEqual(json.loads((directory / "metrics.json").read_text()), metrics)
                self.assertTrue((directory / "run.std").exists())
                with self.assertRaises(FileExistsError):
                    measure(directory, exe, source, 3)
                self.assertEqual(launch.call_count, 1)
                # A clean exit alone supplies no evidence of device use.
                with patch("os.wait4", return_value=(1, 0, usage)), self.assertRaisesRegex(
                        ValueError, "without fallback"):
                    measure(Path(root) / "empty", exe, source, 3, lno_cuda=True)
                self.assertTrue((Path(root) / "empty" / "metrics.json").is_file())


if __name__ == "__main__":
    unittest.main()
