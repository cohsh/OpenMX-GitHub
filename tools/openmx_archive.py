"""Export compact, validated benchmark observations for documentation."""

import argparse
from pathlib import Path
import sys

import openmx_catalog as catalog
import openmx_performance as performance
from openmx_benchmark import SIDES, cost_checks
from openmx_cli import json_main, require
from openmx_schema import (CLOCKS, OBSERVABLES, STAGES, UNKNOWN, check_record,
                           strict_json)

ARCHIVE = catalog.ROOT/"benchmarks"/"history"
ENVIRONMENTS = catalog.ROOT/"benchmarks"/"environments"


def measure_series(row, name, *, second=None):
    """Use the same estimator for saved records and fresh measurements."""
    if second is None:
        left, right = row["baseline"], row["candidate"]
    else:
        left, right = row["candidate"], second["candidate"]
    require(len(left[name]) == len(right[name]) and left[name], "missing or unmatched observations")
    pairs = list(zip(left[name], right[name]))
    return performance.metric(pairs, lambda value: value)


def scaling_pairs(record):
    """Use the first layout of each workload as the strong-scaling reference."""
    if record["set"] != "scaling":
        return
    refs = {}
    for row in record["cases"]:
        name = row["name"]
        if name in refs:
            yield refs[name], row
        else:
            refs[name] = row


def scaling_series(record):
    for (first, row), test in zip(scaling_pairs(record), record.get("scaling_checks", [])):
        cost = None
        if test["valid"]:
            cost = {key: measure_series(first, key, second=row)
                    for key in ("elapsed_seconds", "wall_seconds")}
            sizes = [r["layout"]["ranks"]*r["layout"]["threads"] for r in (first, row)]
            cost.update(performance.scaling_costs(cost, *sizes))
        yield first, row, cost


def differences(values):
    return {key: values[key] if values.get(key) is not None else UNKNOWN for key in OBSERVABLES}


def verify_limits(row, case):
    for key, limit in case["tolerances"].items():
        value = row["maximum_difference"][key]
        require(value != UNKNOWN and value <= limit, "outside published tolerance")


def verified(record):
    spec = catalog.definition("v1")
    ids = strict_json((catalog.ROOT/"benchmarks"/"published.json").read_text(encoding="utf-8"))
    require(isinstance(ids, list), "expected public revision IDs")
    revisions = {catalog.revision(x) for x in ids} | set(spec["references"].values())
    check_record(record, revisions, set(spec["cases"]))
    if record["reference"] == "upstream":
        require(record["baseline"] == spec["references"]["upstream"], "wrong upstream source")
    if record["version"] == "pilot":
        require(record["set"] == "projectors" and record["reference"] == "before",
                "unexpected pilot series")
        return record
    require(record["definition_sha256"] == catalog.checksum(spec), "different catalog version")
    protocol = spec["sets"][record["set"]]
    for key in ("pairs", "warmup_pairs"):
        require(record[key] == protocol[key], "unexpected sampling protocol")
    expected = [(name, layout) for name in protocol["cases"] for layout in protocol["layouts"]]
    require([(row["name"], row["layout"]) for row in record["cases"]] == expected,
            "expected a complete ordered suite")
    for row in record["cases"]:
        case, _ = catalog.case_definition(spec, row["name"])
        require(row["input_sha256"] == case["sha256"] and row["atoms"] == case["atoms"]
                and row["kgrid"] == case["mesh"] and row["orbitals"] == case["orbitals"],
                "different workload")
        if row["status"] == "invalid":
            continue
        require(not case["state"]["grid"] or case["state"]["grid"] == row["grid"], "different FFT grid")
        verify_limits(row, case)
        for field in ("energy_hartree", "spin_moment_muB"):
            values = zip(row["baseline"][field], row["candidate"][field])
            require(max(abs(a-b) for a, b in values) == row["maximum_difference"][field],
                    "inconsistent observable difference")
        for side in SIDES:
            require(all(case["state"]["spin_min"] <= value <= case["state"]["spin_max"]
                        for value in row[side]["spin_moment_muB"]), "unexpected spin branch")
        metrics = {k: measure_series(row, k) for k in spec["ceilings"]}
        checks = cost_checks(metrics, spec["ceilings"])
        require(sorted(k for k, v in checks.items() if not v["passed"]) == row["regressions"],
                "inconsistent regression flags")
    layouts = list(scaling_pairs(record))
    require(len(record["scaling_checks"]) == len(layouts), "missing scaling validation")
    for (first, row), test in zip(layouts, record["scaling_checks"]):
        require(test["name"] == row["name"] and test["baseline"] == first["layout"]
                and test["candidate"] == row["layout"], "different scaling controls")
        if test["valid"]:
            require("invalid" not in (row["status"], first["status"]) and first["grid"] == row["grid"],
                    "invalid scaling reference")
            verify_limits(test, catalog.case_definition(spec, row["name"])[0])
    return record


def median_value(entry, side):
    return entry[side]["median"] if entry and entry.get(side) else UNKNOWN


def measurement(summary, side):
    perf = summary.get("performance") or {}
    values = {key: perf[key]["samples"][side] if perf else [] for key in CLOCKS}
    stages = dict(perf.get("max_rank_stage_seconds", {}))
    stages.update(perf.get("max_rank_kernel_seconds", {}))
    values["stages"] = {k: median_value(stages.get(k), side) for k in STAGES}
    values["dft_seconds_per_scf_sample"] = median_value(perf.get("dft_seconds_per_scf_sample"), side)
    values["scf_samples"] = [pair[SIDES.index(side)] for pair in perf.get("scf_samples_by_pair", [])]
    for key in ("energy_hartree", "spin_moment_muB"):
        values[key] = [row[key] for row in summary.get("observables", {}).get(side, [])]
    return values


def observation(name, case, layout, identity, result):
    perf = result.get("performance")
    regressions = sorted(k for k, value in result.get("cost_checks", {}).items() if not value["passed"])
    reason = "valid"
    if not perf:
        why = result.get("reason", "")
        if "converged" in why:
            reason = "unconverged"
        elif result.get("failed_checks") or result["status"] == "failed":
            reason = "accuracy"
        else:
            reason = "mismatch" if why else "incomplete"
    status = "invalid" if not perf else "regression" if regressions else "passed"
    delta = (perf["max_abs_delta"] if perf else
             result.get("failed_checks", {}).get("absolute_differences", {}))
    return dict(name=name, environment_id=identity, input_sha256=case["sha256"],
                layout=layout, status=status, reason=reason, regressions=regressions,
                atoms=case["atoms"], orbitals=case["orbitals"], kgrid=case["mesh"],
                grid=perf["grid"] if perf else [], observed=result.get("observed", []),
                maximum_difference=differences(delta),
                **{side: measurement(result, side) for side in SIDES})


def record_name(record):
    return "{}-{}-{}.json".format(record["date"], record["set"], catalog.checksum(record)[:12])


def store_record(record, contexts, destination):
    verified(record)
    needed = {row["environment_id"] for row in record["cases"]}
    require(needed == set(contexts), "inconsistent environment references")
    for key in needed:
        require(catalog.checksum(contexts[key]) == key, "environment identifier mismatch")
        catalog.check_environment(contexts[key])
    folder = destination/"history"
    folder.mkdir(mode=0o700, parents=True, exist_ok=True)
    for key in sorted(needed):
        catalog.save_environment(destination/"environments", contexts[key])
    key = catalog.checksum(record)
    path = folder/record_name(record)
    if path.exists():
        require(catalog.read_json(path) == record, "conflicting historical record")
    else:
        catalog.save_json(path, record)
    return dict(status="saved", record=key, file=path.name)


def export(directory, destination):
    from openmx_suite import layout_id, load, tasks
    output, _, plan = load(directory)
    lock = output["conditions"]
    contexts = {key: catalog.load_environment(directory/"environments", key)
                for key in set(lock["environments"].values())}
    record = dict(schema=1, date=lock["date"], set=lock["set"], version=lock["version"],
                  reference=lock["reference"], profile=lock["profile"],
                  pairs=plan["protocol"]["pairs"], warmup_pairs=plan["protocol"]["warmup_pairs"],
                  definition_sha256=plan["definition_sha256"], cases=[], method=lock["method"],
                  scaling_checks=[])
    for side in SIDES:
        record[side] = lock["builds"][side]["revision"]
        record[side+"_sha256"] = lock["builds"][side]["sha256"]
    for key, case, layout in tasks(plan, lock["selected"]):
        identity = lock["environments"][layout_id(layout)]
        record["cases"].append(observation(case["name"], case, layout, identity, output["cases"][key]))
    for first, row in scaling_pairs(record):
        key = row["name"]+"-"+layout_id(row["layout"])
        paired = output["scaling"][key].get("performance")
        record["scaling_checks"].append(dict(name=row["name"], baseline=first["layout"],
            candidate=row["layout"], valid=bool(paired),
            maximum_difference=differences(paired["max_abs_delta"] if paired else {})))
    return store_record(record, contexts, destination)


def history():
    records, contexts = [], {}
    for path in sorted(ARCHIVE.glob("*.json")):
        record = verified(catalog.read_json(path))
        require(path.name == record_name(record), "historical record does not match its identifier")
        for case in record["cases"]:
            key = case["environment_id"]
            if key not in contexts:
                contexts[key] = catalog.load_environment(ENVIRONMENTS, key)
        records.append(record)
    require(records, "no public measurements")
    return records, contexts


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=Path)
    parser.add_argument("--destination", type=Path, default=ARCHIVE.parent)
    args = parser.parse_args()
    try:
        return export(args.directory, args.destination), 0
    except (KeyError, TypeError, AttributeError, IndexError) as exc:
        raise ValueError("invalid benchmark report") from exc


if __name__ == "__main__":
    sys.exit(json_main(main, error_exit=2))
