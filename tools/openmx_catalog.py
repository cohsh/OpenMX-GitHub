"""Resolve versioned OpenMX CPU workloads and portable build records."""

from decimal import Decimal
from functools import lru_cache
from itertools import product
import json
import os
from pathlib import Path
from types import SimpleNamespace
import re

from openmx_cli import digest, file_digest, require
from openmx_environment import toolchain
from openmx_schema import BUILD_RECORD, SHA, check, check_environment, strict_json
from openmx_input import ATOMS, CELL, SPECIES, OpenMXInput, database_names, logical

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


@lru_cache(maxsize=1)
def benchmark_toolkit():
    """Check the installed release once, before benchmark work or replay."""
    try:
        import speedup_toolkit
        pin = read_json(Path(__file__).with_name("speedup-toolkit.json"))
        speedup_toolkit.require_pin(pin)
    except (ImportError, OSError, ValueError, AttributeError) as exc:
        raise ValueError("prepare the pinned speedup-toolkit release as described in docs/benchmarks.md") from exc
    return SimpleNamespace(api=speedup_toolkit, pin=pin)


def save_json(path, value):
    with path.open("x", encoding="utf-8") as stream:
        json.dump(value, stream, indent=2, allow_nan=False)
        stream.write("\n")


def source_files(source):
    """Select solver sources and build rules without including build products."""
    require(not source.is_symlink(), "expected a source directory")
    for path in source.rglob("*"):
        require(not path.is_symlink(), "expected a source tree without symbolic links")
        if path.name.lower() == "makefile" or path.suffix.lower() in {
                ".c", ".cc", ".cpp", ".cu", ".h", ".hpp", ".f", ".f90", ".inc", ".mk"}:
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
    if version in ("v2", "v3"):
        parent = definition("v1")
        if version == "v2":
            extend_diamond(spec, parent)
        else:
            extend_materials(spec, parent)
    return spec


def inherit_protocol(spec, parent):
    """Resolve sampling and execution controls from the pinned parent."""
    require(checksum(parent) == spec["parent_sha256"], "changed parent catalog")
    for key in ("references", "environment", "ceilings"):
        spec[key] = parent[key]
    for item in spec["sets"].values():
        sampling = parent["sets"][item.pop("protocol")]
        item.update(sampling, cases=item["cases"],
                    layouts=sampling["layouts"] + item.pop("additional_layouts", []))


def extend_diamond(spec, parent):
    inherit_protocol(spec, parent)
    control = parent["cases"]["diamond-64"]
    limit = control["tolerances"]
    spec["tolerances"] = {limit: parent["tolerances"][limit]}
    spec["database"] = {k: parent["database"][k] for k in ("PAO/C5.0.pao", "VPS/C_CA19.vps")}
    for name, recipe in spec["cases"].items():
        match = re.fullmatch(r"d([1-9][0-9]*)-k([1-9][0-9]*)", name)
        require(match and match[1] in spec["cells"] and int(match[2]) > 1, "invalid diamond case")
        repeats = spec["cells"][match[1]]
        require(len(repeats) == 3 and all(type(n) is int and n > 0 for n in repeats)
                and 8*repeats[0]*repeats[1]*repeats[2] == int(match[1]), "invalid cell dimensions")
        settings = dict(spec["settings"])
        settings["scf.Kgrid"] = " ".join([match[2]]*3)
        settings["scf.Ngrid"] = " ".join(str(spec["grid_per_cell"]*n) for n in repeats)
        recipe.update(template=spec["template"], source_sha256=spec["source_sha256"],
                      repeats=repeats, settings=settings, tolerances=limit, spin_range=control["spin_range"])


def extend_materials(spec, parent):
    """Expand fixed-geometry Band inputs without changing the example files."""
    group = spec["sets"]["materials"]
    group["cases"] = list(spec["cases"])
    inherit_protocol(spec, parent)
    spec["tolerances"] = parent["tolerances"]
    spec["stress_ha_bohr3"] = parent["stress_ha_bohr3"]
    require(not spec["database"].keys() & parent["database"].keys(), "repeated database entry")
    spec["database"].update(parent["database"])
    for name, recipe in spec["cases"].items():
        require(re.fullmatch(r"[A-Za-z0-9₀-₉() +·,.-]{1,32}", recipe["label"]), "invalid material label")
        recipe["settings"] = {**spec["settings"], "System.Name": name, **recipe["settings"]}
        recipe.setdefault("spin_range", parent["cases"]["diamond"]["spin_range"])
        recipe.setdefault("tolerances", "cell")


def occupied_sites(doc):
    """Drop empty basis centers from the five-layer metal slab templates."""
    lines = doc.lines.copy()
    empty = {row[0] for _, row in doc.blocks[SPECIES] if row[2] == "E"}
    require(empty, "missing empty sites")
    sizes = {}
    for key, field, column in ((SPECIES, "Species.Number", 0), (ATOMS, "Atoms.Number", 1)):
        size = 0
        for index, row in doc.blocks[key]:
            if row[column] in empty:
                lines[index] = ""
                continue
            size += 1
            if key == ATOMS:
                lines[index] = " ".join([str(size), *row[1:]]) + "\n"
        sizes[field] = str(size)
    return OpenMXInput("".join(lines)).derive(sizes)


def repeat_cell(doc, repeats):
    """Translate the fixed Cartesian motif with exact decimal lattice vectors."""
    require(doc.value("Atoms.SpeciesAndCoordinates.Unit").lower() == "ang"
            and doc.value("Atoms.UnitVectors.Unit").lower() == "ang", "expected Cartesian angstroms")
    lines = doc.lines.copy()
    cell = doc.blocks[CELL]
    axes = [[Decimal(x) for x in row] for _, row in cell]
    for (index, _), vector, n in zip(cell, axes, repeats):
        lines[index] = " ".join(str(n*x) for x in vector) + "\n"
    atoms = doc.blocks[ATOMS]
    rows = []
    for tile in product(*(range(n) for n in repeats)):
        shift = [sum(n*x for n, x in zip(tile, column)) for column in zip(*axes)]
        for _, atom in atoms:
            xyz = [str(Decimal(x)+d) for x, d in zip(atom[2:5], shift)]
            rows.append(" ".join([str(len(rows)+1), atom[1], *xyz, *atom[5:]]) + "\n")
    lines[atoms[0][0]:atoms[-1][0]+1] = rows
    return OpenMXInput("".join(lines)).derive({"Atoms.Number": str(len(rows))})


def generate_input(recipe):
    """Derive a single case from the pinned template, before checking its own digest."""
    source = WORK / recipe["template"]
    require(WORK.resolve() in source.resolve().parents and file_digest(source) == recipe["source_sha256"],
            "changed input template for " + recipe["template"])
    doc = OpenMXInput.read(source)
    if "repeats" in recipe:
        doc = repeat_cell(doc, recipe["repeats"])
    if recipe.get("occupied_only"):
        doc = occupied_sites(doc)
    if "spin_columns" in recipe:
        lines = doc.lines.copy()
        for index, row in doc.blocks[ATOMS]:
            lines[index] = " ".join([*row[:7], *recipe["spin_columns"]]) + "\n"
        doc = OpenMXInput("".join(lines))
    return doc.derive(recipe["settings"])


def normalized_input(doc):
    """Ignore only the two locations managed by prepare_case."""
    return digest(doc.derive({"System.CurrentDirectory": "./", "DATA.PATH": "./"}).text.encode())


def case_definition(spec, name, data=None, saved=None):
    recipe = spec["cases"][name]
    if saved is None:
        doc = generate_input(recipe)
        raw = doc.text.encode("utf-8")
    else:
        raw = (saved / (name+".dat")).read_bytes()
        doc = OpenMXInput(raw)
    require(digest(raw) == recipe["generated_sha256"], "generated input changed for " + name)
    info = doc.check()
    species = [tokens[1] for _, tokens in doc.blocks[ATOMS]]
    basis = info["species"]
    orbitals = sum(sum((2*"spdfg".index(l)+1)*n for l, n in basis[label]["channels"].items())
                   for label in species)
    database = {key: spec["database"][key] for key in database_names(basis)}
    if data is not None:
        doc.check(data, require_soc=spec.get("version") == "v3")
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
    if "opposite_sites" in recipe:
        state["opposite_sites"] = recipe["opposite_sites"]
    if spec.get("version") == "v3":
        require(info["solver"] == "band" and max(info["requested_kgrid"]) > 1 and mode == "nomd",
                "expected a fixed periodic Band calculation")
    if mode == "ef":
        state["geometry"] = float(doc.value("MD.Opt.criterion"))
    conditions = dict(name=name, template=recipe["template"], sha256=digest(raw),
                      normalized=normalized_input(doc), database=database, basis=basis,
                      atoms=len(species), orbitals=orbitals, solver=info["solver"],
                      mesh=info["requested_kgrid"], spin=info["spin"], soc=info["spin_orbit"],
                      md=mode, stress=stress, state=state, tolerances=limits)
    return conditions, raw


def layout_subset(protocol, family):
    """Select an ordered slice of the fixed layouts without changing a case."""
    layouts = protocol["layouts"]
    if family == "all":
        return layouts
    require(family == "openmp", "unknown layout family")
    subset = [layout for layout in layouts if layout["ranks"] == 1]
    require(len(subset) >= 2 and subset[0]["threads"] == 1, "no OpenMP scaling series")
    return subset


def plan(version, name, data=None, saved=None, *, family="all"):
    spec = definition(version)
    require(name in spec["sets"], "unknown benchmark set")
    protocol = spec["sets"][name]
    selected = dict(protocol, layouts=layout_subset(protocol, family))
    cases, inputs = {}, {}
    for case in selected["cases"]:
        require(re.fullmatch(r"[a-z0-9-]+", case) and case not in cases, "invalid or repeated case")
        cases[case], inputs[case] = case_definition(spec, case, data, saved)
    require(cases and selected["layouts"], "empty set")
    return dict(version=version, set=name, definition_sha256=checksum(spec),
                references=spec["references"], environment=spec["environment"],
                ceilings=spec["ceilings"], protocol=selected, cases=cases), inputs
