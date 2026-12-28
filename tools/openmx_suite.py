"""Plan, run and replay fixed OpenMX CPU benchmarks."""

import argparse
from datetime import datetime, timezone
import json
import os
from pathlib import Path
import sys

import openmx_benchmark as benchmark
import openmx_catalog as catalog
import openmx_environment as environment
import openmx_performance as performance
import openmx_results as results
from openmx_cli import actions, file_digest, json_main, require
from openmx_schema import SHA, check


def differences(left, right, prefix=""):
    """Return changed field names without disclosing arbitrary values."""
    if isinstance(left, dict) and isinstance(right, dict):
        changes = []
        for name in sorted(left.keys() | right.keys()):
            path = prefix+"."+name if prefix else name
            if name not in left or name not in right:
                changes.append(path)
            else:
                changes.extend(differences(left[name], right[name], path))
        return changes
    return [] if type(left) is type(right) and left == right else [prefix]


def layout_id(layout):
    return "{ranks}x{threads}".format(**layout)


def tasks(plan, selected):
    ordered = plan["protocol"]["cases"]
    require(selected and len(set(selected)) == len(selected)
            and selected == [name for name in ordered if name in selected], "invalid case selection")
    for name in selected:
        for layout in plan["protocol"]["layouts"]:
            yield name+"-"+layout_id(layout), plan["cases"][name], layout


def settings(plan, case, layout, builds, identity, profile):
    protocol = plan["protocol"]
    state = dict(case["state"], normalized=case["normalized"])
    hashes = dict(template=case["sha256"], database=[case["database"][k] for k in sorted(case["database"])],
                  **{side: record["sha256"] for side, record in builds.items()})
    return dict(version=1, pairs=protocol["pairs"], warmup_pairs=protocol["warmup_pairs"],
                profile=profile, top=None, state=state, max_ratios=plan["ceilings"],
                sha256=hashes, tolerances=case["tolerances"], environment_id=identity, **layout)


def reference_id(plan, kind, override):
    require(kind in plan["references"], "unknown reference type")
    expected = plan["references"][kind]
    if override:
        require(kind != "upstream" or override == expected, "the upstream reference is fixed")
        expected = catalog.revision(override)
    return expected


def runtime_settings(plan):
    # Forward the normal execution environment. Only specific controls
    # are inspected by the metadata collector.
    return dict(os.environ, **plan["environment"])


def run(args):
    directory = args.directory
    binaries = {side: getattr(args, side) for side in benchmark.SIDES}
    builds = {side: catalog.build(path) for side, path in binaries.items()}
    data = args.data.resolve(strict=True)
    plan, inputs = catalog.plan(args.version, args.set, data)
    chosen = [args.case] if args.case else plan["protocol"]["cases"]
    ref = reference_id(plan, args.reference, args.reference_id)
    require(builds["baseline"]["revision"] == ref, "wrong baseline revision")
    require(ref != builds["candidate"]["revision"], "expected two distinct revisions")
    changes = differences(builds["baseline"]["toolchain"], builds["candidate"]["toolchain"])
    require(not changes, "build conditions differ in "+", ".join(changes))
    toolchain = builds["baseline"]["toolchain"]
    env = runtime_settings(plan)
    contexts = {}
    for key, case, layout in tasks(plan, chosen):
        prefix = performance.launcher_args(args.launcher, layout["ranks"])
        context = environment.metadata(toolchain, env, Path(prefix[0]).name if prefix else "direct")
        contexts[layout_id(layout)] = context
    directory.mkdir(mode=0o700)
    store = directory/"environments"
    identities = {key: catalog.save_environment(store, value) for key, value in contexts.items()}
    snapshot = directory/"inputs"
    snapshot.mkdir(mode=0o700)
    for key, raw in inputs.items():
        (snapshot/(key+".dat")).write_bytes(raw)
    lock = dict(schema=1, version=args.version, set=args.set, selected=chosen,
                date=datetime.now(timezone.utc).date().isoformat(), definition=plan["definition_sha256"],
                reference=args.reference, profile=args.profile, environments=identities,
                builds={k: dict(revision=b["revision"], sha256=b["sha256"]) for k, b in builds.items()},
                manifests={})
    benchmark.save(directory, lock)
    for key, case, layout in tasks(plan, chosen):
        folder = directory/key
        identity = identities[layout_id(layout)]
        config = settings(plan, case, layout, builds, identity, args.profile)
        benchmark.run_pair(folder, snapshot/(case["name"]+".dat"), binaries, data,
                           layout["threads"], config["pairs"], config["warmup_pairs"],
                           args.profile, config["tolerances"], config["max_ratios"],
                           state=config["state"], ranks=layout["ranks"], launcher=args.launcher,
                           environment=env, environment_id=identity, environment_dir=store)
        lock["manifests"][key] = file_digest(folder/"manifest.json")
        benchmark.save(directory, lock)
    return load(directory)[0]


def summarize_cases(lock, cases):
    invalid = [key for key, value in cases.items() if not value.get("performance")]
    regressions = [key for key, value in cases.items() if value.get("performance")
                   and value["status"] != "passed"]
    return dict(status="incomplete" if invalid else "regression" if regressions else "passed",
                invalid=invalid, regressions=regressions, conditions=lock, cases=cases)


def measured_folders(folder, protocol, side):
    return [folder/f"{index:03d}-{side}" for phase, index, _ in benchmark.schedule(protocol)
            if phase == "measured"]


def cross_check(left, right, records, limits, ceilings, scaling=False):
    """Check each physical pair before forming any timing ratios."""
    require(len(left) == len(right) and left, "unmatched run counts")
    pairs = list(zip(left, right))
    result = dict(status="incomplete", performance=None, measured=[])
    try:
        for a, b in pairs:
            outcome = results.compare(records[a], records[b], limits)
            result["measured"].append(outcome)
            if outcome["status"] != "passed":
                return result
        result["performance"] = performance.compare(pairs, reader=records.__getitem__, scaling=scaling,
                                                     position_tol=limits.get("position_angstrom", 0))
    except ValueError as error:
        return dict(result, reason=str(error))
    result["cost_checks"] = benchmark.cost_checks(result["performance"], ceilings)
    result["status"] = "passed" if all(c["passed"] for c in result["cost_checks"].values()) else "failed"
    return result


def load(directory):
    lock = catalog.read_json(directory/"manifest.json")
    require(lock["schema"] == 1 and type(lock["profile"]) is bool, "unsupported suite record")
    plan, _ = catalog.plan(lock["version"], lock["set"], saved=directory/"inputs")
    require(plan["definition_sha256"] == lock["definition"], "changed benchmark definition")
    builds = lock["builds"]
    require(set(builds) == set(benchmark.SIDES), "invalid build set")
    for item in builds.values():
        catalog.revision(item["revision"])
        check(item["sha256"], SHA)
    reference_id(plan, lock["reference"], builds["baseline"]["revision"])
    require(builds["baseline"]["revision"] != builds["candidate"]["revision"], "same source revision")
    cases, records = {}, {}
    store = directory/"environments"
    for key, case, layout in tasks(plan, lock["selected"]):
        folder = directory/key
        identity = lock["environments"][layout_id(layout)]
        catalog.load_environment(store, identity)
        if key not in lock["manifests"]:
            cases[key] = dict(status="incomplete", reason="missing measurement", performance=None)
            continue
        require(file_digest(folder/"manifest.json") == lock["manifests"][key], "changed case manifest")
        config = settings(plan, case, layout, builds, identity, lock["profile"])
        rows = {}
        summary = benchmark.report(folder, expected=config, records=rows, environment_dir=store)
        if summary.get("performance"):
            for row in rows.values():
                row["input_sha256"] = case["normalized"]
            records.update(rows)
            summary["observed"] = [rows[path]["observed"] for path in sorted(rows)]
        cases[key] = summary
    require(set(lock["manifests"]) <= set(cases), "unexpected measurement")
    output = summarize_cases(lock, cases)
    layouts = plan["protocol"]["layouts"]
    if len(layouts) > 1:
        scaling = {}
        for name in lock["selected"]:
            base = name+"-"+layout_id(layouts[0])
            for layout in layouts[1:]:
                key = name+"-"+layout_id(layout)
                if cases[base].get("performance") and cases[key].get("performance"):
                    left, right = (measured_folders(directory/k, plan["protocol"], "candidate")
                                   for k in (base, key))
                    scaling[key] = cross_check(left, right, records, plan["cases"][name]["tolerances"],
                                                {}, scaling=True)
                else:
                    scaling[key] = dict(status="incomplete", performance=None)
                if not scaling[key]["performance"]:
                    output["status"] = "incomplete"
        output["scaling"] = scaling
    return output, records, plan


def compare(directory, other):
    first, a, plan = load(directory)
    second, b, _ = load(other)
    old, new = first["conditions"], second["conditions"]
    keys = ("version", "definition", "set", "selected", "environments", "profile")
    changed = [k for k in keys if old[k] != new[k]]
    if "environments" in changed:
        for label in sorted(old["environments"].keys() & new["environments"].keys()):
            x, y = (catalog.load_environment(root/"environments", record["environments"][label])
                    for root, record in ((directory, old), (other, new)))
            changed.extend(differences(x, y, label))
    require(not changed, "incompatible measurements in "+", ".join(changed))
    require(directory.resolve() != other.resolve(), "use two distinct benchmark directories")
    record = dict(new, reference="historical", builds=dict(baseline=old["builds"]["candidate"],
                                                            candidate=new["builds"]["candidate"]))
    cases = {}
    for key, case, _ in tasks(plan, old["selected"]):
        if key in first["invalid"] or key in second["invalid"]:
            cases[key] = dict(status="incomplete", performance=None)
        else:
            left, right = (measured_folders(root/key, plan["protocol"], "candidate")
                           for root in (directory, other))
            cases[key] = cross_check(left, right, {**a, **b}, case["tolerances"], plan["ceilings"])
    return summarize_cases(record, cases)


def command():
    parser = argparse.ArgumentParser(description=__doc__)
    commands = actions(parser)
    stamp = commands.add_parser("record-build")
    stamp.add_argument("executable", type=Path)
    stamp.add_argument("--revision", required=True, help="full source commit ID")
    stamp.add_argument("--cc", default=os.environ.get("CC"))
    stamp.add_argument("--fc", default=os.environ.get("FC"))
    stamp.add_argument("--source", type=Path)
    for action in ("plan", "run"):
        sub = commands.add_parser(action)
        sub.add_argument("set")
        sub.add_argument("--version", default="v1")
        sub.add_argument("--data", type=Path)
        if action == "plan":
            continue
        sub.add_argument("directory", type=Path)
        for side in benchmark.SIDES:
            sub.add_argument("--"+side, type=Path, required=True)
        sub.add_argument("--case", help="measure a single named member")
        sub.add_argument("--reference", choices=("upstream", "stable", "before"), required=True)
        sub.add_argument("--reference-id", help="pin a different stable or pre-change revision")
        sub.add_argument("--launcher", help="MPI launcher with one {ranks} placeholder")
        sub.add_argument("--profile", action="store_true")
    for action in ("report", "compare"):
        sub = commands.add_parser(action)
        sub.add_argument("directory", type=Path)
        if action == "compare":
            sub.add_argument("other", type=Path)
    args = parser.parse_args()
    try:
        if args.action == "record-build":
            return catalog.record_build(args.executable, args.revision, args.cc, args.fc, args.source), 0
        if args.action == "plan":
            return catalog.plan(args.version, args.set, args.data)[0], 0
        if args.action == "run":
            args.data = args.data or catalog.ROOT/"openmx4.0"/"DFT_DATA19"
            report = run(args)
        elif args.action == "compare":
            report = compare(args.directory, args.other)
        else:
            report = load(args.directory)[0]
    except (KeyError, TypeError, AttributeError, IndexError) as exc:
        raise ValueError("invalid benchmark record") from exc
    return report, int(report["status"] != "passed")


if __name__ == "__main__":
    sys.exit(json_main(command, error_exit=2))
