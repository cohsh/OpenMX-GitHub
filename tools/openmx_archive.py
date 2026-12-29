"""Export compact, validated benchmark observations for documentation."""

import argparse
from pathlib import Path
import sys

import openmx_catalog as catalog
import openmx_performance as performance
from openmx_benchmark import MISSING_MEASUREMENT, SIDES, cost_checks
from openmx_cli import json_main, require
from openmx_schema import CLOCKS, OBSERVABLES, STAGES, UNKNOWN, archive_version, check_record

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


def verify_limits(row, case, left, right):
    for key, limit in case["tolerances"].items():
        value = row["maximum_difference"][key]
        require(value != UNKNOWN and value <= limit, "outside published tolerance")
    for field in ("energy_hartree", "spin_moment_muB"):
        values = zip(left[field], right[field])
        require(max(abs(a-b) for a, b in values) == row["maximum_difference"][field],
                "inconsistent observable difference")


def is_partial(record):
    """Identify a verified selection without adding fields to historical records."""
    if record["version"] == "pilot":
        return False
    protocol = catalog.definition(record["version"])["sets"][record["set"]]
    return len(record["cases"]) != len(protocol["cases"])*len(protocol["layouts"])


def verify_selection(record, protocol):
    """Allow one workload or the full set, always with a fixed layout series."""
    for key in ("pairs", "warmup_pairs"):
        require(record[key] == protocol[key], "unexpected sampling protocol")
    names = protocol["cases"]
    layouts = protocol["layouts"]
    rows = record["cases"]
    # GPU records have one case with a verified backend for that solver.
    single = "gpu" in record or record["set"] not in ("standard", "smoke")
    if single and all(r["name"] == rows[0]["name"] for r in rows):
        require(rows[0]["name"] in names, "workload outside the selected set")
        names = [rows[0]["name"]]
    if record["set"] == "scaling" and len(rows) < len(names)*len(layouts):
        layouts = catalog.layout_subset(protocol, "openmp")
    expected = [(name, layout) for name in names for layout in layouts]
    require([(r["name"], r["layout"]) for r in rows] == expected, "unexpected workload or layout series")
    return names


def verified(record):
    version = archive_version(record)
    spec = catalog.definition("v1" if version == "pilot" else version)
    revisions = set(catalog.published_sources()) | set(spec["references"].values())
    check_record(record, revisions, set(spec["cases"]))
    if record["reference"] == "upstream":
        require(record["baseline"] == spec["references"]["upstream"], "wrong upstream source")
    if version == "pilot":
        require(record["reference"] == "before", "unexpected pilot series")
        return record
    require(record["definition_sha256"] == catalog.checksum(spec), "different catalog version")
    require(record["set"] in spec["sets"], "unknown benchmark set")
    names = verify_selection(record, spec["sets"][record["set"]])
    cases = {name: catalog.case_definition(spec, name)[0] for name in names}
    for row in record["cases"]:
        case = cases[row["name"]]
        require(row["input_sha256"] == case["sha256"] and row["atoms"] == case["atoms"]
                and row["kgrid"] == case["mesh"] and row["orbitals"] == case["orbitals"],
                "different workload")
        if row["status"] == "invalid":
            continue
        require(not case["state"]["grid"] or case["state"]["grid"] == row["grid"], "different FFT grid")
        verify_limits(row, case, row["baseline"], row["candidate"])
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
            verify_limits(test, cases[row["name"]], first["candidate"], row["candidate"])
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
            reason = "incomplete" if why in ("", MISSING_MEASUREMENT) else "mismatch"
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


def check_environments(record, contexts):
    """Enforce one environment per layout and replay placement checks."""
    if record["version"] == "pilot":
        return

    def run(row):
        identity = row["environment_id"]
        return dict(environment_id=identity, context=contexts[identity], observed=row["observed"][0])

    by_layout, observed = {}, {}
    for row in record["cases"]:
        layout = row["layout"]
        identity = row["environment_id"]
        key = (layout["ranks"], layout["threads"])
        context = contexts[identity]
        device = "gpu" in record
        require(context["hardware"]["gpu_count"] == int(device)
                and ("nvblas" in context["build"]["libraries"]) == device,
                "inconsistent GPU environment")
        if device and row["status"] != "invalid":
            require(all("nvblas" in s["libraries"] for s in row["observed"]),
                    "unverified NVBLAS comparison")
        require(by_layout.setdefault(key, identity) == identity,
                "different environments for the same layout")
        if row["status"] == "invalid":
            continue
        reference = observed.setdefault(key, run(row))
        for sample in row["observed"]:
            performance.check_conditions(reference, dict(reference, observed=sample))
    for (first, row), test in zip(scaling_pairs(record), record["scaling_checks"]):
        if test["valid"]:
            initial, final = run(first), run(row)
            require(initial["context"]["hardware"]["cpu"] != UNKNOWN, "unknown processor for scaling")
            performance.check_conditions(initial, final, scaling=True)


def store_record(record, contexts, destination):
    verified(record)
    needed = {row["environment_id"] for row in record["cases"]}
    require(needed == set(contexts), "inconsistent environment references")
    for key in needed:
        require(catalog.checksum(contexts[key]) == key, "environment identifier mismatch")
        catalog.check_environment(contexts[key])
    check_environments(record, contexts)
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


def record_from_report(output, plan):
    """Share the projection of a replayed suite with local performance analysis."""
    from openmx_suite import layout_id, tasks
    lock = output["conditions"]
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
        result = output["cases"][key]
        if "gpu" in result:
            record["gpu"] = result["gpu"]
        record["cases"].append(observation(case["name"], case, layout, identity, result))
    for first, row in scaling_pairs(record):
        key = row["name"]+"-"+layout_id(row["layout"])
        paired = output["scaling"][key].get("performance")
        record["scaling_checks"].append(dict(name=row["name"], baseline=first["layout"],
            candidate=row["layout"], valid=bool(paired),
            maximum_difference=differences(paired["max_abs_delta"] if paired else {})))
    return record


def report_contexts(folder, lock):
    return {key: catalog.load_environment(folder, key) for key in set(lock["environments"].values())}


def export(directory, destination):
    from openmx_suite import load
    output, _, plan = load(directory)
    lock = output["conditions"]
    require("reuse" not in lock, "a saved baseline is for development comparisons only")
    contexts = report_contexts(directory/"environments", lock)
    record = record_from_report(output, plan)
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
        check_environments(record, contexts)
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
