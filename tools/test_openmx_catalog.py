"""Check the diamond series independently of the input generator."""

from fractions import Fraction
import unittest

import openmx_catalog as catalog
from openmx_input import ATOMS, CELL, OpenMXInput


class DiamondCatalogTests(unittest.TestCase):
    def test_materials(self):
        plan, inputs = catalog.plan("v3", "materials")
        cases = plan["cases"]
        self.assertEqual(len(inputs), len(set(inputs.values())))
        self.assertEqual(len(cases), 31)
        for name in ("ag", "au", "pd"):
            self.assertEqual(cases[name]["atoms"], 5)
            self.assertNotIn("E", cases[name]["basis"])
        self.assertTrue(cases["bi2se3"]["soc"])
        self.assertEqual(cases["nio"]["state"]["opposite_sites"][:2], [1, 2])

    def test_size_series(self):
        plan, inputs = catalog.plan("v2", "size")
        self.assertEqual([case["atoms"] for case in plan["cases"].values()], [8, 16, 32, 64, 128, 256])
        self.assertEqual(plan["protocol"]["layouts"], [dict(ranks=1, threads=8)])
        for key, case in plan["cases"].items():
            with self.subTest(case=key):
                self.assertEqual(case["orbitals"], 4*case["atoms"])
                self.assertEqual((case["solver"], case["spin"], case["md"]), ("band", "off", "nomd"))
                self.assertEqual(case["mesh"], [2, 2, 2])
                doc = OpenMXInput(inputs[key].decode())
                # In quarter-cell units, diamond consists of two FCC sublattices.
                unit = Fraction("3.567")/4
                lengths = [Fraction(row[i])/unit for i, (_, row) in enumerate(doc.blocks[CELL])]
                self.assertEqual(case["state"]["grid"], [6*n for n in lengths])
                sites = set()
                for _, row in doc.blocks[ATOMS]:
                    xyz = tuple(Fraction(v)/unit for v in row[2:5])
                    self.assertTrue(all(x.denominator == 1 and 0 <= x < n for x, n in zip(xyz, lengths)))
                    self.assertTrue(all(x % 2 == xyz[0] % 2 for x in xyz))
                    self.assertEqual(sum(xyz) % 4, 3*(xyz[0] % 2))
                    sites.add(xyz)
                self.assertEqual(len(sites), case["atoms"])

    def test_shared_workloads(self):
        _, size = catalog.plan("v2", "size")
        kplan, mesh = catalog.plan("v2", "kmesh")
        scaling, parallel = catalog.plan("v2", "scaling")
        self.assertEqual(mesh["d8-k2"], size["d8-k2"])
        self.assertEqual(parallel, {"d64-k2": size["d64-k2"]})
        self.assertEqual([case["mesh"] for case in kplan["cases"].values()],
                         [[n]*3 for n in (2, 4, 8, 12, 16)])
        for content in mesh.values():
            doc = OpenMXInput(content.decode()).derive({"scf.Kgrid": "2 2 2"})
            self.assertEqual(doc.text.encode(), mesh["d8-k2"])
        self.assertEqual([(row["ranks"], row["threads"]) for row in scaling["protocol"]["layouts"]],
                         [(1, 1), (1, 4), (4, 1), (2, 2), (1, 16), (16, 1), (4, 4),
                          (1, 64), (64, 1), (16, 4)])

    def test_parent_and_input_identity(self):
        spec = catalog.definition("v2")
        with self.assertRaisesRegex(ValueError, "parent catalog"):
            catalog.extend_diamond(spec, {})
        spec["cases"]["d8-k2"]["settings"]["scf.Kgrid"] = "4 4 4"
        with self.assertRaisesRegex(ValueError, "generated input changed"):
            catalog.case_definition(spec, "d8-k2")

    def test_fixed_subsets(self):
        from openmx_archive import is_partial, verify_selection
        for version in ("v1", "v2"):
            plan, _ = catalog.plan(version, "scaling", family="openmp")
            spec = catalog.definition(version)["sets"]["scaling"]
            name = spec["cases"][0]
            rows = [dict(name=name, layout=layout) for layout in plan["protocol"]["layouts"]]
            self.assertEqual([r["layout"]["threads"] for r in rows], [1, 4] if version == "v1"
                             else [1, 4, 16, 64])
            record = dict(version=version, set="scaling", pairs=spec["pairs"],
                          warmup_pairs=spec["warmup_pairs"], cases=rows)
            self.assertEqual(verify_selection(record, spec), [name])
            self.assertTrue(is_partial(record))
            with self.assertRaisesRegex(ValueError, "layout series"):
                verify_selection(dict(record, cases=rows[1:]), spec)
        with self.assertRaisesRegex(ValueError, "no OpenMP"):
            catalog.plan("v2", "size", family="openmp")

    def test_material_retry_replaces_only_the_matching_case(self):
        from openmx_report import latest, observations
        salt = dict(name="nacl", environment_id="cpu", layout=dict(ranks=1, threads=4))
        copper = dict(salt, name="cu")
        original = dict(version="v3", set="materials", reference="upstream", baseline="a"*40,
                        profile=False, cases=[salt, copper], date="2026-01-01")
        failure = dict(salt, status="invalid", reason="accuracy", maximum_difference={"energy_hartree": 1})
        retry = dict(original, cases=[failure], date="2026-01-02")
        current, rest = latest([original, retry])
        self.assertEqual(rest["cases"], [copper])
        self.assertIs(rest["source_record"], original)
        row = next(observations(current))
        self.assertIsNone(row["ratio"])
        self.assertEqual(row["case"]["maximum_difference"]["energy_hartree"], "unknown")
        self.assertEqual(failure["maximum_difference"]["energy_hartree"], 1)

    def test_mixed_series(self):
        from openmx_archive import check_environments
        row = dict(layout=dict(ranks=1, threads=8), status="invalid", environment_id="first")
        record = dict(version="v2", set="size", cases=[row, dict(row, environment_id="second")])
        contexts = dict.fromkeys(("first", "second"), dict(hardware=dict(gpu_count=0), build=dict(libraries={})))
        with self.assertRaisesRegex(ValueError, "different environments"):
            check_environments(record, contexts)
        sample = dict(nodes=1, gpu_count=0, libraries={}, transport="unknown", ranks=1, threads=8,
                      ranks_per_node=1, cpu_masks=["ff"], affinity_width=8, gpus_per_rank=0,
                      thread_runtime="unknown")
        first = dict(row, status="passed", observed=[sample])
        other = dict(first, observed=[dict(sample, cpu_masks=["ff00"])])
        series = dict(record, cases=[first, other], scaling_checks=[])
        from openmx_report import table_groups
        def point(name, atoms, row):
            return dict(series, cases=[dict(row, atoms=atoms, name=name, kgrid=[2]*3)])

        base = point("d8-k2", 8, first)
        groups = list(table_groups([point("d16-k2", 16, first), base], contexts))
        self.assertEqual(len(groups), 1)
        self.assertEqual([row["atoms"] for row in groups[0][0]["cases"]], [8, 16])
        for second in (point("d16-k2", 16, other), dict(base, date="2026-01-02"), base):
            self.assertEqual(len(list(table_groups([base, second], contexts))), 2)
        with self.assertRaisesRegex(ValueError, "observed.cpu_masks"):
            check_environments(series, contexts)

        # A few KiB of OS memory variation need not repeat a published table.
        for key, kib in (("first", 1048576), ("second", 1048584)):
            contexts[key] = dict(contexts[key], hardware=dict(gpu_count=0, memory_kib=kib))
        def materials(*rows):
            records = [dict(series, set="materials", version="v3", cases=[case]) for case in rows]
            return list(table_groups(records, contexts, publication=True))

        salt = dict(first, name="nacl")
        copper = dict(first, name="cu", environment_id="second")
        failure = dict(row, name="cu")
        [(view, sources)] = materials(salt, failure, copper)
        self.assertEqual(view["cases"], [copper, salt])
        self.assertEqual(len(sources), 3)
        self.assertEqual(len(materials(salt, dict(other, name="cu", environment_id="second"))), 2)
        self.assertEqual(len(materials(copper, dict(copper, environment_id="first"))), 2)
        contexts["second"]["hardware"]["memory_kib"] *= 2
        self.assertEqual(len(materials(salt, copper)), 2)

    def test_case_subsets_keep_their_own_history(self):
        from openmx_report import latest, system_label
        plan, _ = catalog.plan("v2", "size")
        cases = [dict(name=name, environment_id="cpu", atoms=row["atoms"], kgrid=row["mesh"],
                      layout=plan["protocol"]["layouts"][0]) for name, row in plan["cases"].items()]
        full = dict(version="v2", set="size", reference="upstream", baseline="a"*40,
                    profile=False, cases=cases, date="2026-01-01")
        single = dict(full, cases=cases[:1], date="2026-01-02")
        self.assertEqual(latest([full, single]), [single, full])
        self.assertIn("8", system_label(cases[0]))
        self.assertNotEqual(system_label(cases[0]), system_label(cases[-1]))
