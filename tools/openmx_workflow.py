"""Build verified OpenMX CPU sources and run a fixed benchmark study."""

import os
from pathlib import Path
import re
import subprocess
import tempfile

import openmx_build
import openmx_catalog as catalog
import openmx_environment as environment
import openmx_reference as reference
import openmx_suite as suite
from openmx_cli import file_digest, require
from openmx_schema import SHA, check


def build_settings():
    """Pass the same explicit make variables to each source tree."""
    config = {key: os.environ[key] for key in openmx_build.OVERRIDES if os.environ.get(key)}
    require({"CC", "FC"} <= config.keys(), "set CC and FC for both builds")
    for value in config.values():
        require(re.fullmatch(r"[-+./,:=@%_ A-Za-z0-9]+", value),
                "use expanded compiler and library options without shell syntax")
    return config


def compile_solver(source, config):
    """Build in a fresh source-only copy. Send compiler diagnostics to stderr."""
    command = ["make", *[k+"="+v for k, v in config.items()], "openmx"]
    env = dict(os.environ)
    for key in ("MAKEFLAGS", "MFLAGS", "MAKEFILES", "GNUMAKEFLAGS"):
        env.pop(key, None)
    result = subprocess.run(command, cwd=source, env=env, stdout=2)
    require(result.returncode == 0, "OpenMX build failed")


def build_key(config, identity, revision):
    """Identify private build settings without recording command lines or paths."""
    drivers = [environment.compiler(config[key])[0] for key in ("CC", "FC")]
    wrappers = {k: os.environ.get(k) for k in ("I_MPI_CC", "I_MPI_F90", "I_MPI_F77", "OMPI_CC", "OMPI_FC")}
    return catalog.checksum(dict(source=identity, revision=revision, variables=config, wrappers=wrappers,
                                 compilers=drivers, cpu=environment.topology()[0]["cpu"],
                                 architecture=os.uname().machine))


def check_binary(executable, revision, config, source):
    build = catalog.build(executable)
    require(build["revision"] == revision and os.access(executable, os.X_OK),
            "executable does not match the requested revision")
    require(build["toolchain"] == environment.toolchain(executable, config["CC"], config["FC"], source),
            "build environment changed")
    return build


def build(root, source, identity, revision, config, retained=None):
    """Bind one private recipe to an executable only after checking the build."""
    key = build_key(config, identity, revision)
    with reference.snapshot(root, "recipes", key) as (folder, new):
        index = folder/"artifact.json"
        if new:
            if retained:
                require(retained.resolve() == root/"builds"/file_digest(retained)/"openmx",
                        "expected a retained build from this store")
                record = check_binary(retained, revision, config, source)
                executable = reference.store_build(root, identity, retained, record)
            else:
                with tempfile.TemporaryDirectory(dir=folder) as temporary:
                    work = Path(temporary)
                    reference.stage_source(source, work, identity)
                    compile_solver(work, config)
                    binary = work/"openmx"
                    record = catalog.record_build(binary, revision, config["CC"], config["FC"], work)
                    executable = reference.store_build(root, identity, binary, record)
            catalog.save_json(index, dict(sha256=record["sha256"]))
        else:
            fingerprint = check(catalog.read_json(index)["sha256"], SHA)
            executable = root/"builds"/fingerprint/"openmx"
            require(executable.resolve() == executable, "unexpected build link")
            record = check_binary(executable, revision, config, source)
            require(record["sha256"] == fingerprint, "changed build artifact")
            reference.store_build(root, identity, executable, record)
        if retained:
            require(retained.resolve() == executable, "another build is bound to this recipe")
    return executable, not new or retained is not None


def matching_study(store, lock, previous):
    """Resume with the original baseline or choose the latest eligible direct study."""
    if previous is not None and "reuse" not in previous:
        return None
    folder = store/"studies"/reference.conditions_id(lock)
    require(folder.resolve() == folder, "unexpected study link")
    if previous:
        names = [check(previous["reuse"]["manifest_sha256"], SHA)]
    else:
        names = [p.name for p in folder.glob("*") if SHA.fullmatch(p.name)]
    candidates = []
    for name in names:
        study = folder/name
        manifest = study/"manifest.json"
        require(study.resolve() == study and file_digest(manifest) == name, "changed reference manifest")
        header = catalog.read_json(manifest)
        if header.get("launcher_sha256") == lock.get("launcher_sha256"):
            candidates.append((header["date"], manifest.stat().st_mtime_ns, study))
    for _, _, study in sorted(candidates, reverse=True):
        try:
            return suite.Upstream(study)
        except ValueError:
            if previous:
                raise
            # Incomplete and ineligible studies are retained for diagnosis.
    require(previous is None, "could not verify the original baseline")
    return None


def workflow(args):
    from openmx_study import summarize

    catalog.benchmark_toolkit()
    require(not args.export or args.direct, "export requires --direct")
    require(args.resume or not args.directory.exists(), "use a new study directory or --resume")
    # Reject missing or changed data before compiling either solver. The
    # suite checks again at launch in case files changed during the build.
    plan, _ = catalog.plan(args.version, args.set, args.data, family=args.family)
    require(not args.case or args.case in plan["cases"], "invalid case selection")
    upstream = plan["references"]["upstream"]
    revision = catalog.revision(args.revision)
    require(upstream != revision, "expected two distinct revisions")
    reference_id = reference.verified_source(args.upstream_source, upstream)
    candidate_id = reference.verified_source(args.candidate_source, revision)
    root = reference.private_root(args.store, args.upstream_source, args.candidate_source, args.directory)
    config = build_settings()
    args.baseline, baseline = build(root, args.upstream_source, reference_id, upstream, config, args.upstream_build)
    args.candidate, candidate = build(root, args.candidate_source, candidate_id, revision, config)

    def select(lock, previous):
        return matching_study(root, lock, previous)

    report, _, plan = suite.run_study(args, select_upstream=None if args.direct else select)
    report["build_reuse"] = dict(baseline=baseline, candidate=candidate)
    report["analysis"] = summarize(report, plan, args.directory)
    if "reuse" not in report["conditions"]:
        report["retained"] = reference.retain(args.directory, args.upstream_source, args.baseline, root)
    if args.export:
        from openmx_archive import export
        report["archive"] = export(args.directory, args.export)
    return report
