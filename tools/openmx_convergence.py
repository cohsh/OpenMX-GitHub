"""Prepare fixed-geometry OpenMX sweeps and compare runs with the final case."""

import argparse
import hashlib
import json
import sys
from pathlib import Path

from openmx_input import OpenMXInput, assignments, grid, prepare_case, real, require
from openmx_scf import finite


def case_name(index):
    return f"case-{index:03d}"


def digest(data):
    return hashlib.sha256(data).hexdigest()


def variant(doc, axis, value):
    if axis == "basis":
        updates = assignments([value])
        return doc.derive(bases=updates), value
    if axis == "kgrid":
        dims = grid(value, "scf.Kgrid")
        return doc.derive({"scf.Kgrid": " ".join(map(str, dims))}), dims
    require(axis == "cutoff", "expected cutoff, kgrid or basis")
    return doc.derive({"scf.energycutoff": value}), real(value, "scf.energycutoff")


def plan(source, destination, axis, values, data=None):
    require(len(values) >= 2, "supply at least two settings, with the reference last")
    raw = source.read_bytes()
    doc = OpenMXInput(raw.decode("utf-8"))
    template = prepare_case(doc, source, destination / case_name(1), data)
    require(doc.value("MD.Type", "nomd").lower() == "nomd", "use a fixed geometry with MD.Type Nomd")
    if axis == "basis":
        require(len({x.partition("=")[0] for x in values}) == 1, "vary one species at a time")

    cases = []
    inputs = []
    for index, value in enumerate(values, 1):
        candidate, setting = variant(template, axis, value)
        checked = candidate.check(data)
        if axis == "kgrid":
            require(checked["solver"] == "band", "k-point sweeps require the Band solver")
        if axis == "cutoff":
            require(not checked["fixed_grid"], "fixed scf.Ngrid overrides scf.energycutoff")
        require(all(row["setting"] != setting for row in cases), "duplicate sweep setting")
        content = candidate.text.encode("utf-8")
        inputs.append(content)
        cases.append(dict(case=case_name(index), setting=setting, sha256=digest(content),
                          warnings=checked["warnings"]))

    manifest = dict(version=1, axis=axis, source_sha256=digest(raw),
                    reference=cases[-1]["case"], cases=cases)
    destination.mkdir()
    for case, content in zip(cases, inputs):
        directory = destination / case["case"]
        directory.mkdir()
        with (directory / "input.dat").open("xb") as stream:
            stream.write(content)
    with (destination / "plan.json").open("x", encoding="utf-8") as stream:
        json.dump(manifest, stream, indent=2, allow_nan=False)
        stream.write("\n")
    return manifest


def compare(directory, energy_tol=None, force_tol=None):
    from openmx_results import differences, read_run, same_structure

    for tol in (energy_tol, force_tol):
        if tol is not None:
            require(finite(tol) >= 0, "tolerances must be nonnegative")
    manifest = json.loads((directory / "plan.json").read_text(encoding="utf-8"))
    cases = manifest["cases"]
    require(manifest["version"] == 1 and len(cases) >= 2
            and manifest["reference"] == case_name(len(cases)), "invalid sweep manifest")
    rows = []
    records = []
    for index, case in enumerate(cases, 1):
        name = case_name(index)
        require(case["case"] == name, "unexpected case order")
        folder = directory / name
        raw = (folder / "input.dat").read_bytes()
        require(digest(raw) == case["sha256"], f"{name} input has changed")
        row = dict(case=name, setting=case["setting"])
        rows.append(row)
        try:
            record = read_run(folder)
            row["status"] = record["status"]
            row["grid"] = record["grid"]
            if not record["finished"] or record["status"] != "converged":
                records.append(None)
                continue
            require(record["energy_hartree"] is not None, "missing energy")
            row["energy_hartree"] = finite(record["energy_hartree"])
            records.append(record)
        except (OSError, ValueError) as exc:
            row.update(status="unavailable", reason=str(exc))
            records.append(None)

    reference = records[-1]
    comparable = reference is not None
    for row, record in zip(rows, records):
        if record is None or reference is None:
            comparable = False
            continue
        if not same_structure(record, reference):
            row.update(status="incompatible", reason="check species order and coordinates")
            comparable = False
            continue
        errors = differences(reference, record)
        energy = finite(errors["energy_hartree"])
        row["abs_delta_energy_hartree"] = energy
        delta = errors["force_ha_bohr"]
        if delta is not None:
            row["max_delta_force_ha_bohr"] = finite(delta)
        elif force_tol is not None:
            row.update(status="unavailable", reason="missing forces")
            comparable = False
            continue
        if energy_tol is not None or force_tol is not None:
            row["within_tolerance"] = ((energy_tol is None or energy <= energy_tol)
                                       and (force_tol is None or delta <= force_tol))

    result = dict(status="compared" if comparable else "incomplete",
                  axis=manifest["axis"], reference=manifest["reference"],
                  energy_tolerance_hartree=energy_tol, force_tolerance_ha_bohr=force_tol,
                  cases=rows)
    if comparable and (energy_tol is not None or force_tol is not None):
        # A lone agreement with the reference can be accidental.
        earliest = None
        for row in reversed(rows[:-1]):
            if not row["within_tolerance"]:
                break
            earliest = row["case"]
        result["first_consistent_case"] = earliest
        if earliest is None:
            result["status"] = "outside_tolerance"
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest="action")
    commands.required = True
    prepare = commands.add_parser("plan")
    prepare.add_argument("input", type=Path)
    prepare.add_argument("destination", type=Path)
    prepare.add_argument("--data", type=Path, help="database location for generated inputs")
    choice = prepare.add_mutually_exclusive_group(required=True)
    choice.add_argument("--cutoff", nargs="+", metavar="RY")
    choice.add_argument("--kgrid", nargs="+", metavar="MESH")
    choice.add_argument("--basis", nargs="+", metavar="SPECIES=BASIS")
    evaluate = commands.add_parser("compare")
    evaluate.add_argument("directory", type=Path)
    evaluate.add_argument("--energy-tol", type=float, help="absolute total energy tolerance in Hartree")
    evaluate.add_argument("--force-tol", type=float, help="absolute force component tolerance in Ha/Bohr")
    args = parser.parse_args()
    try:
        if args.action == "plan":
            axis = next(key for key in ("cutoff", "kgrid", "basis") if getattr(args, key))
            result = plan(args.input, args.destination, axis, getattr(args, axis), args.data)
        else:
            result = compare(args.directory, args.energy_tol, args.force_tol)
        print(json.dumps(result, allow_nan=False))
    except (KeyError, TypeError, ValueError, OSError) as exc:
        print(json.dumps(dict(status="invalid", error=str(exc))))
        return 1
    return int(result.get("status", "compared") != "compared")


if __name__ == "__main__":
    sys.exit(main())
