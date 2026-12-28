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
def snapshot(target):
    """Verify an existing object or install a new one only after validation."""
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
                yield from benchmark.evidence_files(folder).values()
                if layout["ranks"] > 1:
                    for rank in range(layout["ranks"]):
                        yield folder / f"worker-{rank}.json"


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
        require(context["build"] == build["toolchain"], "upstream build conditions differ")
    conditions = {key: lock[key] for key in suite.STUDY_CONDITIONS}
    conditions_id = catalog.checksum(dict(conditions, baseline=expected))
    source_id = catalog.source_id(source)
    require(catalog.published_sources().get(expected["revision"]) == source_id,
            "source tree differs from the upstream revision")
    destination.mkdir(mode=0o700, exist_ok=True)
    info = destination.stat()
    require(not destination.is_symlink() and info.st_uid == os.getuid() and not info.st_mode & 0o077,
            "use an owner-only destination")
    root = destination.resolve()
    for origin in (study.resolve(), source.resolve()):
        require(origin != root and origin not in root.parents, "keep the store outside the inputs")

    with snapshot(root / "builds" / build["sha256"]) as (folder, new):
        executable = folder / "openmx"
        binding = folder / "source.json"
        if new:
            copy_member(baseline, executable)
            executable.chmod(0o700)
            copy_member(catalog.build_path(baseline), catalog.build_path(executable))
            catalog.save_json(binding, dict(source_id=source_id))
        require(catalog.read_json(binding) == dict(source_id=source_id)
                and catalog.build(executable) == build and os.access(executable, os.X_OK),
                "conflicting upstream build or source")
    with snapshot(root / "sources" / source_id) as (folder, new):
        if new:
            for path in catalog.source_files(source):
                copy_member(path, folder / path.relative_to(source))
        require(catalog.source_id(folder) == source_id, "conflicting upstream source")
    with snapshot(root / "studies" / conditions_id / identity) as (folder, new):
        if new:
            for path in study_files(study, lock, plan):
                copy_member(path, folder / path.relative_to(study))
        require(file_digest(folder / "manifest.json") == identity and suite.load(folder)[0] == report,
                "retained study differs from the original")
    return dict(status=report["status"], source_id=source_id, binary_sha256=build["sha256"],
                conditions_sha256=conditions_id, manifest_sha256=identity)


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
