"""Plan, run and replay fixed OpenMX benchmarks."""

import argparse
from contextlib import contextmanager
from datetime import datetime, timezone
import os
from pathlib import Path
import sys

import openmx_benchmark as benchmark
import openmx_catalog as catalog
import openmx_environment as environment
import openmx_performance as performance
import openmx_results as results
from openmx_cli import actions, file_digest, json_main, require
from openmx_schema import METHOD, SHA, UNKNOWN, check, gpu_paths


REUSE_METHOD = dict(METHOD, order="candidate-only", first="candidate")
STUDY_CONDITIONS = ("version", "definition", "set", "selected", "environments", "profile")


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


def check_builds(plan, builds, kind, override):
    ref = reference_id(plan, kind, override)
    require(builds["baseline"]["revision"] == ref, "wrong baseline revision")
    require(ref != builds["candidate"]["revision"], "expected two distinct revisions")
    if kind == "upstream":
        require(builds["baseline"]["sha256"] != builds["candidate"]["sha256"],
                "the upstream and candidate binaries are identical")


def runtime_settings(plan):
    # Forward the normal execution environment. Only specific controls
    # are inspected by the metadata collector.
    return dict(os.environ, **plan["environment"])


def condition_changes(directory, old, new, current):
    """Compare saved conditions with another study or a fresh runtime probe."""
    changed = [k for k in STUDY_CONDITIONS if old[k] != new[k]]
    if old.get("launcher_sha256") != new.get("launcher_sha256"):
        changed.append("launcher")
    if "environments" in changed:
        for label in sorted(old["environments"].keys() & new["environments"].keys()):
            previous = catalog.load_environment(directory/"environments", old["environments"][label])
            changed.extend(performance.differences(previous, current(label), label))
    return changed


def check_studies(directory, old, other, new):
    """Require the same workload and measured environment across sessions."""
    def current(label):
        return catalog.load_environment(other/"environments", new["environments"][label])

    changed = condition_changes(directory, old, new, current)
    require(not changed, "incompatible measurements in "+", ".join(changed))
    require(directory.resolve() != other.resolve(), "use two distinct benchmark directories")


class Upstream:
    """Read only verified baseline measurements from a direct study."""

    def __init__(self, directory):
        self.directory = directory
        manifest = directory/"manifest.json"
        identity = file_digest(manifest)
        # No reuse argument here. An indirect source must fail before recursion.
        report, self.records, plan = load(directory)
        self.lock = report["conditions"]
        require(self.lock["reference"] == "upstream" and not self.lock["profile"]
                and report["status"] != "incomplete", "expected a complete direct upstream study")
        require(file_digest(manifest) == identity, "upstream manifest changed during replay")
        for key, _, layout in tasks(plan, self.lock["selected"]):
            if layout["ranks"] > 1:
                require(catalog.read_json(directory/key/"manifest.json").get("rank_evidence") is True,
                        "reuse requires verified per-rank measurements")
        for key in set(self.lock["environments"].values()):
            context = catalog.load_environment(directory/"environments", key)
            build = context["build"]
            require(context["hardware"]["cpu"] != UNKNOWN and
                    all(build[lang][field] != UNKNOWN for lang in ("c", "fortran")
                        for field in ("family", "version", "flags")),
                    "reuse requires a known CPU and recorded compiler versions and flags")
            require(all(lib["version"] != UNKNOWN for lib in build["libraries"].values()
                        if lib["evidence"] == "linked"), "reuse requires known linked library versions")
        self.origin = dict(date=self.lock["date"], manifest_sha256=identity)
        self.build = self.lock["builds"]["baseline"]

    def validate(self, directory, lock):
        check_studies(self.directory, self.lock, directory, lock)
        require(lock["reference"] == "upstream" and lock["reuse"] == self.origin
                and lock["builds"]["baseline"] == self.build, "different upstream evidence")

    def baseline(self, folder):
        return self.records[self.directory/folder.parent.name/folder.name]


@contextmanager
def exclusive_lock(path, *, wait):
    """Release the lock on close, including after an interrupted process."""
    import fcntl
    handle = os.open(path, os.O_RDWR | os.O_CREAT | os.O_NOFOLLOW, 0o600)
    try:
        fcntl.flock(handle, fcntl.LOCK_EX | (0 if wait else fcntl.LOCK_NB))
        yield
    finally:
        os.close(handle)


def study_lock(directory, resume):
    if not resume:
        directory.mkdir(mode=0o700)
    require(directory.is_dir() and not directory.is_symlink(), "expected a study directory")
    return exclusive_lock(directory/".study.lock", wait=False)


def run(args):
    return run_study(args)[0]


def run_study(args, *, select_upstream=None):
    directory = args.directory
    source = getattr(args, "reuse_upstream", None)
    require((source is None) != (args.baseline is None), "select one baseline source")
    if source is not None:
        require(args.reference == "upstream" and not args.profile, "reuse requires plain upstream timing")
        require(source.resolve() not in directory.resolve().parents, "keep the saved study separate")
    saved = Upstream(source) if source is not None else None
    binaries = {side: getattr(args, side) for side in benchmark.SIDES if getattr(args, side) is not None}
    builds = {side: catalog.build(path) for side, path in binaries.items()}
    for side, path in binaries.items():
        environment.verify_linkage(path, builds[side]["toolchain"])
    toolchain = builds["candidate"]["toolchain"]
    if saved:
        builds["baseline"] = saved.build
    else:
        changes = performance.differences(builds["baseline"]["toolchain"], toolchain)
        require(not changes, "build conditions differ in "+", ".join(changes))
    data = args.data.resolve(strict=True)
    family = getattr(args, "family", "all")
    plan, inputs = catalog.plan(args.version, args.set, data, family=family)
    chosen = [args.case] if args.case else plan["protocol"]["cases"]
    gpu = getattr(args, "gpu", False)
    require(gpu == ("nvblas" in toolchain["libraries"]), "select matching NVBLAS binaries and --gpu")
    paths = None
    if gpu:
        require(not args.launcher, "GPU comparisons require direct execution")
        paths = gpu_paths(args.version, args.set, args.reference, chosen, args.profile)
    check_builds(plan, builds, args.reference, args.reference_id)
    env = runtime_settings(plan)
    contexts = {}
    for key, case, layout in tasks(plan, chosen):
        if layout_id(layout) in contexts:
            continue
        prefix = performance.launcher_args(args.launcher, layout["ranks"])
        context = environment.metadata(toolchain, env, Path(prefix[0]).name if prefix else "direct",
                                       single_cuda=gpu)
        contexts[layout_id(layout)] = context
    identities = {key: catalog.checksum(value) for key, value in contexts.items()}
    lock = dict(schema=1, toolkit=catalog.benchmark_toolkit().pin, version=args.version, set=args.set, selected=chosen,
                method=METHOD, date=datetime.now(timezone.utc).date().isoformat(),
                definition=plan["definition_sha256"], reference=args.reference, profile=args.profile,
                environments=identities, manifests={},
                builds={k: dict(revision=b["revision"], sha256=b["sha256"]) for k, b in builds.items()})
    if family != "all":
        lock["family"] = family
    if args.launcher:
        lock["launcher_sha256"] = catalog.checksum(args.launcher)
    resume = getattr(args, "resume", False)
    with study_lock(directory, resume):
        previous = catalog.read_json(directory/"manifest.json") if resume else None
        if select_upstream:
            saved = select_upstream(lock, previous)
            if saved:
                source = saved.directory
                del binaries["baseline"]
        if saved:
            lock.update(method=REUSE_METHOD, reuse=saved.origin)
        store = directory/"environments"
        snapshot = directory/"inputs"
        if resume:
            lock.update(date=previous["date"], manifests=previous["manifests"])
            if previous != lock:
                changed = condition_changes(directory, previous, lock, contexts.__getitem__)
                changed.extend(key for key in ("builds", "method", "reference", "reuse", "family", "toolkit")
                               if previous.get(key) != lock.get(key))
                raise ValueError("different study conditions in "+", ".join(changed or ["manifest"]))
        else:
            for value in contexts.values():
                catalog.save_environment(store, value)
            snapshot.mkdir(mode=0o700)
            for key, raw in inputs.items():
                (snapshot/(key+".dat")).write_bytes(raw)
        if saved:
            saved.validate(directory, lock)
        if resume:
            # Replay all completed work and verify the input snapshots before any new launch.
            report = load(directory, source)[0]
            for key in report["invalid"]:
                if key in lock["manifests"]:
                    require(report["cases"][key].get("reason") in benchmark.RETRYABLE,
                            "completed measurement failed verification: "+key)
                    del lock["manifests"][key]
        if not resume or report["invalid"]:
            benchmark.save(directory, lock)
        for key, case, layout in tasks(plan, chosen):
            if key in lock["manifests"]:
                continue
            folder = directory/key
            require(not folder.is_symlink(), "unexpected case link")
            identity = identities[layout_id(layout)]
            config = settings(plan, case, layout, builds, identity, args.profile)
            benchmark.run_pair(folder, snapshot/(case["name"]+".dat"), binaries, data,
                               layout["threads"], config["pairs"], config["warmup_pairs"],
                               args.profile, config["tolerances"], config["max_ratios"],
                               state=config["state"], ranks=layout["ranks"], launcher=args.launcher,
                               environment=env, environment_id=identity, environment_dir=store,
                               saved=saved, resume=resume, gpu_paths=paths)
            lock["manifests"][key] = file_digest(folder/"manifest.json")
            benchmark.save(directory, lock)
        return load(directory, source)


def study_status(invalid, regressions):
    return "incomplete" if invalid else "regression" if regressions else "passed"


def summarize_cases(lock, cases):
    invalid = [key for key, value in cases.items() if not value.get("performance")]
    regressions = [key for key, value in cases.items() if value.get("performance")
                   and value["status"] != "passed"]
    return dict(status=study_status(invalid, regressions),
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


def load(directory, reuse_upstream=None):
    lock = catalog.read_json(directory/"manifest.json")
    benchmark.check_toolkit(lock)
    require(lock["schema"] == 1 and type(lock["profile"]) is bool, "unsupported suite record")
    require(("reuse" in lock) == (reuse_upstream is not None),
            "supply --reuse-upstream only for a saved-baseline comparison")
    check(lock["method"], REUSE_METHOD if reuse_upstream is not None else METHOD)
    saved = Upstream(reuse_upstream) if reuse_upstream is not None else None
    if saved:
        saved.validate(directory, lock)
    plan, _ = catalog.plan(lock["version"], lock["set"], saved=directory/"inputs",
                           family=lock.get("family", "all"))
    require(set(lock["environments"]) == {layout_id(row) for row in plan["protocol"]["layouts"]},
            "different measurement layouts")
    require(plan["definition_sha256"] == lock["definition"], "changed benchmark definition")
    builds = lock["builds"]
    require(set(builds) == set(benchmark.SIDES), "invalid build set")
    for item in builds.values():
        catalog.revision(item["revision"])
        check(item["sha256"], SHA)
    check_builds(plan, builds, lock["reference"], builds["baseline"]["revision"])
    cases, records = {}, {}
    store = directory/"environments"
    for key, case, layout in tasks(plan, lock["selected"]):
        folder = directory/key
        identity = lock["environments"][layout_id(layout)]
        context = catalog.load_environment(store, identity)
        device = {}
        if context["hardware"]["gpu_count"]:
            paths = gpu_paths(lock["version"], lock["set"], lock["reference"], lock["selected"], lock["profile"])
            device["gpu"] = dict(paths, dgemm={side: [] for side in benchmark.SIDES})
        if key not in lock["manifests"]:
            cases[key] = dict(status="incomplete", reason=benchmark.MISSING_MEASUREMENT, performance=None, **device)
            continue
        require(file_digest(folder/"manifest.json") == lock["manifests"][key], "changed case manifest")
        config = settings(plan, case, layout, builds, identity, lock["profile"])
        if "toolkit" in lock:
            config["toolkit"] = lock["toolkit"]
        rows = {}
        summary = benchmark.report(folder, expected=config, records=rows, environment_dir=store, saved=saved)
        if summary.get("performance"):
            records.update(rows)
            summary["observed"] = [rows[path]["observed"] for path in sorted(rows)]
            if device:
                counts = device["gpu"]["dgemm"]
                for _, index, order in benchmark.schedule(plan["protocol"]):
                    for side in order:
                        run = rows[folder / f"{index:03d}-{side}"]
                        require(run.get("cuda_backends") == paths[side].split("+")
                                and "nvblas_gpu_dgemm" in run, "unexpected GPU execution path")
                        counts[side].append(run["nvblas_gpu_dgemm"])
        cases[key] = dict(summary, **device)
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
    check_studies(directory, old, other, new)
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
    identity = commands.add_parser("source-id", help="identify the solver source tree")
    identity.add_argument("--source", type=Path, default=catalog.ROOT/"openmx4.0"/"source")
    stamp = commands.add_parser("record-build")
    stamp.add_argument("executable", type=Path)
    stamp.add_argument("--revision", required=True, help="full source commit ID")
    stamp.add_argument("--cc", default=os.environ.get("CC"))
    stamp.add_argument("--fc", default=os.environ.get("FC"))
    stamp.add_argument("--source", type=Path)
    focus = commands.add_parser("focus", help="select studies for changed source files")
    changes = focus.add_mutually_exclusive_group(required=True)
    changes.add_argument("--changed", nargs="+")
    changes.add_argument("--since", type=catalog.revision, help="compare tracked CPU files to this commit")
    analyze = commands.add_parser("analyze", help="summarize costs and diagnostics")
    analyze.add_argument("studies", type=Path, nargs="*")
    analyze.add_argument("--reuse-upstream", type=Path)
    for action in ("plan", "run", "workflow"):
        sub = commands.add_parser(action)
        sub.add_argument("set")
        sub.add_argument("--version", default="v1")
        sub.add_argument("--family", choices=("all", "openmp"), default="all",
                         help="select the complete set or its fixed single-rank scaling series")
        sub.add_argument("--data", type=Path)
        if action == "plan":
            continue
        sub.add_argument("directory", type=Path)
        sub.add_argument("--case", help="measure a single named member")
        sub.add_argument("--launcher", help="MPI launcher with one {ranks} placeholder")
        sub.add_argument("--resume", action="store_true", help="verify existing evidence and finish the study")
        if action == "workflow":
            sub.add_argument("--upstream-source", type=Path, required=True)
            sub.add_argument("--candidate-source", type=Path, default=catalog.ROOT/"openmx4.0"/"source")
            sub.add_argument("--revision", required=True, help="registered candidate commit ID")
            sub.add_argument("--store", type=Path, required=True, help="private reference and build store")
            sub.add_argument("--direct", action="store_true", help="measure both builds in this study")
            sub.add_argument("--upstream-build", type=Path, help="adopt a retained upstream executable")
            sub.add_argument("--export", type=Path, help="write a validated direct record to this archive")
            sub.set_defaults(reference="upstream", reference_id=None, profile=False)
            continue
        sub.add_argument("--gpu", action="store_true",
                         help="compare upstream NVBLAS and development CUDA on one GPU")
        baseline = sub.add_mutually_exclusive_group(required=True)
        baseline.add_argument("--baseline", type=Path)
        baseline.add_argument("--reuse-upstream", type=Path, metavar="DIR",
                              help="reuse a complete direct upstream study and run only the candidate")
        sub.add_argument("--candidate", type=Path, required=True)
        sub.add_argument("--reference", choices=("upstream", "stable", "before"), default="upstream",
                         help="baseline source revision (default: upstream)")
        sub.add_argument("--reference-id", help="pin a different stable or pre-change revision")
        sub.add_argument("--profile", action="store_true")
    for action in ("report", "compare", "profile", "rank"):
        sub = commands.add_parser(action)
        sub.add_argument("directory", type=Path)
        if action == "compare":
            sub.add_argument("other", type=Path)
        elif action != "rank":
            sub.add_argument("--reuse-upstream", type=Path, metavar="DIR",
                             help="supply the original direct study for a saved-baseline comparison")
        if action in ("profile", "rank"):
            sub.add_argument("--all", action="store_true", help="both timer families on both sides")
            sub.add_argument("--side", choices=benchmark.SIDES, help="default: candidate")
            sub.add_argument("--kernels", action="store_true", help="rank detailed kernel counters")
            sub.add_argument("--proposals", type=Path, metavar="JSON", required=action=="rank",
                             help="rank planned one-stage changes by their estimated effect")
    args = parser.parse_args()
    try:
        if args.action == "source-id":
            return dict(source_sha256=catalog.source_id(args.source)), 0
        if args.action == "record-build":
            return catalog.record_build(args.executable, args.revision, args.cc, args.fc, args.source), 0
        if args.action == "plan":
            return catalog.plan(args.version, args.set, args.data, family=args.family)[0], 0
        if args.action in ("run", "workflow"):
            args.data = args.data or catalog.ROOT/"openmx4.0"/"DFT_DATA19"
            if args.action == "workflow":
                from openmx_workflow import workflow
                report = workflow(args)
            else:
                report = run(args)
        elif args.action == "focus":
            from openmx_study import changed_sources, focus
            return dict(studies=focus(args.changed or changed_sources(args.since))), 0
        elif args.action == "analyze":
            from openmx_study import analyze
            report = analyze(args.studies, args.reuse_upstream)
        elif args.action in ("profile", "rank"):
            from openmx_study import profile_study
            report = profile_study(args.directory, args.side, args.kernels, getattr(args, "reuse_upstream", None),
                                   args.proposals, all_views=args.all, saved=args.action=="rank")
        elif args.action == "compare":
            report = compare(args.directory, args.other)
        else:
            report = load(args.directory, args.reuse_upstream)[0]
    except (KeyError, TypeError, AttributeError, IndexError) as exc:
        raise ValueError("invalid benchmark record") from exc
    return report, int(report["status"] != "passed")


if __name__ == "__main__":
    sys.exit(json_main(command, error_exit=2))
