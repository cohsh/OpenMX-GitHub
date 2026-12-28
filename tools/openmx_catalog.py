"""Resolve versioned OpenMX CPU workloads and portable build records."""

import json
import os
from pathlib import Path
import re

from openmx_cli import digest, file_digest, require
from openmx_environment import toolchain
from openmx_schema import BUILD_RECORD, SHA, check, check_environment, strict_json
from openmx_input import ATOMS, OpenMXInput, database_names, logical

ROOT = Path(__file__).resolve().parents[1]
WORK = ROOT / "openmx4.0" / "work"


def checksum(value):
    return digest(json.dumps(value, sort_keys=True, allow_nan=False, separators=(",", ":")).encode())


def revision(value):
    require(isinstance(value, str) and re.fullmatch("[0-9a-f]{40}", value) and int(value, 16),
            "expected a full Git commit ID")
    return value


def read_json(path):
    value = strict_json(path.read_text(encoding="utf-8"))
    require(isinstance(value, dict), "expected a JSON object")
    return value


def save_json(path, value):
    with path.open("x", encoding="utf-8") as stream:
        json.dump(value, stream, indent=2, allow_nan=False)
        stream.write("\n")


def source_files(source):
    """Select CPU sources and build rules without including build products."""
    require(not source.is_symlink(), "expected a source directory")
    for path in source.rglob("*"):
        require(not path.is_symlink(), "expected a source tree without symbolic links")
        if path.name.lower() == "makefile" or path.suffix.lower() in {
                ".c", ".cc", ".cpp", ".h", ".hpp", ".f", ".f90", ".inc", ".mk"}:
            yield path


def source_id(source):
    """Identify the solver independently of documentation commits."""
    files = {path.relative_to(source).as_posix(): file_digest(path) for path in source_files(source)}
    require({"makefile", "openmx.c"} <= files.keys(), "incomplete CPU source tree")
    return checksum(files)


def published_sources():
    """Map public revisions to the CPU inputs of the corresponding builds."""
    records = read_json(ROOT / "benchmarks" / "published.json")
    return {revision(key): check(value, SHA) for key, value in records.items()}


def build_path(executable):
    return executable.with_name(executable.name + ".build.json")


def validate_build(record):
    check(record, BUILD_RECORD)
    revision(record["revision"])
    return record


def record_build(executable, commit, cc, fc, source):
    require(executable.is_file() and os.access(executable, os.X_OK), "expected an executable")
    record = validate_build(dict(revision=commit, sha256=file_digest(executable),
                                 toolchain=toolchain(executable, cc, fc, source)))
    save_json(build_path(executable), record)
    return record


def build(executable):
    record = validate_build(read_json(build_path(executable)))
    require(file_digest(executable) == record["sha256"], "executable differs from its build record")
    return record


def load_environment(folder, identity):
    check(identity, SHA)
    record = check_environment(read_json(folder / (identity + ".json")))
    require(checksum(record) == identity, "environment record changed")
    return record


def save_environment(folder, record):
    identity = checksum(check_environment(record))
    folder.mkdir(mode=0o700, exist_ok=True)
    path = folder / (identity + ".json")
    if path.exists():
        load_environment(folder, identity)
    else:
        save_json(path, record)
    return identity


def definition(version):
    require(re.fullmatch(r"v[1-9][0-9]*", version), "invalid suite version")
    spec = read_json(ROOT / "benchmarks" / (version + ".json"))
    require(spec["version"] == version, "suite version mismatch")
    return spec


def normalized_input(doc):
    """Ignore only the two locations managed by prepare_case."""
    return digest(doc.derive({"System.CurrentDirectory": "./", "DATA.PATH": "./"}).text.encode())


def case_definition(spec, name, data=None, saved=None):
    recipe = spec["cases"][name]
    if saved is None:
        source = WORK / recipe["template"]
        require(WORK.resolve() in source.resolve().parents and file_digest(source) == recipe["source_sha256"],
                "changed input template for " + name)
        doc = OpenMXInput(source.read_bytes().decode("utf-8")).derive(recipe["settings"])
        raw = doc.text.encode("utf-8")
    else:
        raw = (saved / (name+".dat")).read_bytes()
        doc = OpenMXInput(raw.decode("utf-8"))
    require(digest(raw) == recipe["generated_sha256"], "generated input changed for " + name)
    info = doc.check()
    species = [tokens[1] for _, tokens in doc.blocks[ATOMS]]
    basis = info["species"]
    orbitals = sum(sum((2*"spdfg".index(l)+1)*n for l, n in basis[label]["channels"].items())
                   for label in species)
    database = {key: spec["database"][key] for key in database_names(basis)}
    if data is not None:
        doc.check(data)
        for key, expected in database.items():
            require(file_digest(data / key) == expected, "database mismatch for " + key)

    mode = doc.value("MD.Type", "nomd").lower()
    require(mode in ("nomd", "ef"), "unsupported benchmark mode")
    stress = logical(doc.value("scf.stress.tensor", "off"), "scf.stress.tensor")
    limits = dict(spec["tolerances"][recipe["tolerances"]])
    if stress:
        limits["stress_ha_bohr3"] = spec["stress_ha_bohr3"]
    state = dict(species=species, grid=recipe.get("grid", info["fixed_grid"]),
                 spin_min=recipe["spin_range"][0], spin_max=recipe["spin_range"][1])
    if mode == "ef":
        state["geometry"] = float(doc.value("MD.Opt.criterion"))
    conditions = dict(name=name, template=recipe["template"], sha256=digest(raw),
                      normalized=normalized_input(doc), database=database, basis=basis,
                      atoms=len(species), orbitals=orbitals, solver=info["solver"],
                      mesh=info["requested_kgrid"], spin=info["spin"], soc=info["spin_orbit"],
                      md=mode, stress=stress, state=state, tolerances=limits)
    return conditions, raw


def plan(version, name, data=None, saved=None):
    spec = definition(version)
    require(name in spec["sets"], "unknown benchmark set")
    selected = spec["sets"][name]
    cases, inputs = {}, {}
    for case in selected["cases"]:
        require(re.fullmatch(r"[a-z0-9-]+", case) and case not in cases, "invalid or repeated case")
        cases[case], inputs[case] = case_definition(spec, case, data, saved)
    require(cases and selected["layouts"], "empty set")
    return dict(version=version, set=name, definition_sha256=checksum(spec),
                references=spec["references"], environment=spec["environment"],
                ceilings=spec["ceilings"], protocol=selected, cases=cases), inputs
