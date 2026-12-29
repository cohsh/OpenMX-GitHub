"""Retain a direct upstream benchmark and its build in a private directory."""

import argparse
from contextlib import contextmanager
import os
from pathlib import Path
import shutil
import sys
import tempfile

import openmx_benchmark as benchmark
import openmx_catalog as catalog
from openmx_cli import file_digest, json_main, require
import openmx_suite as suite


@contextmanager
def snapshot(root, *key):
    """Serialize creation of each immutable object across concurrent studies."""
    target = root.joinpath(*key)
    locks = root / ".locks"
    require(locks.resolve() == locks, "unexpected link in the reference store")
    locks.mkdir(mode=0o700, parents=True, exist_ok=True)
    with suite.exclusive_lock(locks / catalog.checksum(key), wait=True):
        # Another process may have installed the object while we waited.
        require(target.resolve() == target, "unexpected link in the reference store")
        if target.exists():
            yield target, False
            return
        target.parent.mkdir(mode=0o700, parents=True, exist_ok=True)
        with tempfile.TemporaryDirectory(dir=target.parent) as staging:
            yield Path(staging), True
            Path(staging).rename(target)


def copy_member(original, target):
    require(original.is_file() and not original.is_symlink(), "expected a regular file")
    target.parent.mkdir(mode=0o700, parents=True, exist_ok=True)
    shutil.copyfile(original, target)


def study_files(study, lock, plan):
    """Select only the inputs and measurements needed for a full suite replay."""
    yield study / "manifest.json"
    protocol = plan["protocol"]
    for name in protocol["cases"]:
        yield study / "inputs" / (name + ".dat")
    for layout in protocol["layouts"]:
        identity = lock["environments"][suite.layout_id(layout)]
        yield study / "environments" / (identity + ".json")
    for key, _, layout in suite.tasks(plan, lock["selected"]):
        if key not in lock["manifests"]:
            continue
        manifest = study / key / "manifest.json"
        yield manifest
        runs = catalog.read_json(manifest)["runs"]
        for _, index, order in benchmark.schedule(protocol):
            for side in order:
                folder = study / key / f"{index:03d}-{side}"
                if runs.get(folder.name, {}).get("status") != "recorded":
                    continue
                yield from benchmark.evidence_files(folder, layout["ranks"]).values()


def conditions_id(lock):
    """Identify direct upstream evidence independently of the candidate."""
    conditions = {key: lock[key] for key in suite.STUDY_CONDITIONS}
    return catalog.checksum(dict(conditions, baseline=lock["builds"]["baseline"]))


def verified_source(source, revision):
    identity = catalog.source_id(source)
    require(catalog.published_sources().get(revision) == identity,
            "source tree differs from the registered revision")
    return identity


def private_root(destination, *origins):
    root = destination.resolve()
    for path in origins:
        origin = path.resolve()
        require(origin != root and origin not in root.parents, "keep the store outside the inputs")
    destination.mkdir(mode=0o700, exist_ok=True)
    info = destination.stat()
    require(not destination.is_symlink() and info.st_uid == os.getuid() and not info.st_mode & 0o077,
            "use an owner-only destination")
    return root


def stage_source(source, folder, identity):
    """Copy only the files covered by the source checksum."""
    if source is not None:
        for path in catalog.source_files(source):
            copy_member(path, folder / path.relative_to(source))
    require(catalog.source_id(folder) == identity, "staged source differs from the verified revision")


def store_build(root, source_id, baseline, build):
    with snapshot(root, "builds", build["sha256"]) as (folder, new):
        executable = folder / "openmx"
        binding = folder / "source.json"
        if new:
            copy_member(baseline, executable)
            executable.chmod(0o700)
            copy_member(catalog.build_path(baseline), catalog.build_path(executable))
            catalog.save_json(binding, dict(source_id=source_id))
        require(catalog.read_json(binding) == dict(source_id=source_id)
                and catalog.build(executable) == build and os.access(executable, os.X_OK),
                "conflicting build or source")

    return root / "builds" / build["sha256"] / "openmx"


def retain(study, source, baseline, destination):
    identity = file_digest(study / "manifest.json")
    report, _, plan = suite.load(study)
    lock = report["conditions"]
    require(lock["reference"] == "upstream" and not lock["profile"], "expected direct upstream timing")
    build = catalog.build(baseline)
    expected = lock["builds"]["baseline"]
    require(expected == {key: build[key] for key in ("revision", "sha256")}
            and os.access(baseline, os.X_OK), "wrong upstream executable")
    for layout in plan["protocol"]["layouts"]:
        context = catalog.load_environment(study / "environments", lock["environments"][suite.layout_id(layout)])
        expected_build = build["toolchain"]
        if context["hardware"]["gpu_count"]:
            # The device driver is observed at launch, outside the build.
            runtime = context["build"]["libraries"]["gpu_driver"]
            expected_build = dict(expected_build, libraries=dict(expected_build["libraries"], gpu_driver=runtime))
        require(context["build"] == expected_build, "upstream build conditions differ")
    key = conditions_id(lock)
    source_id = verified_source(source, expected["revision"])
    root = private_root(destination, study, source)
    store_build(root, source_id, baseline, build)
    with snapshot(root, "sources", source_id) as (folder, new):
        stage_source(source if new else None, folder, source_id)
    with snapshot(root, "studies", key, identity) as (folder, new):
        if new:
            for path in study_files(study, lock, plan):
                copy_member(path, folder / path.relative_to(study))
        require(file_digest(folder / "manifest.json") == identity and suite.load(folder)[0] == report,
                "retained study differs from the original")
    return dict(status=report["status"], source_id=source_id, binary_sha256=build["sha256"],
                conditions_sha256=key, manifest_sha256=identity)


def command():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("study", type=Path)
    for name in ("source", "baseline", "destination"):
        parser.add_argument("--" + name, type=Path, required=True)
    args = parser.parse_args()
    try:
        result = retain(**vars(args))
        return result, int(result["status"] == "incomplete")
    except (OSError, ValueError, OverflowError, KeyError, TypeError) as exc:
        raise ValueError("could not verify or retain the upstream reference") from exc


if __name__ == "__main__":
    sys.exit(json_main(command, error_exit=2))
