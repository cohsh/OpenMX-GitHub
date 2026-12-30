"""Generate benchmark tables from verified observations."""

import argparse
from functools import lru_cache
import re
from pathlib import Path
import sys

from openmx_archive import check_environments, history, is_partial, measure_series, record_name, scaling_series
from openmx_catalog import ROOT, checksum, definition, published_sources, source_id
from openmx_cli import digest, require
from openmx_markup import check_page
from openmx_performance import check_conditions
from openmx_scatter import scatter
from openmx_schema import UNKNOWN

LABELS = {"hydrogen": "H₂", "methane": "Methane", "diamond": "Cdia", "gaas-soc": "GaAs · SOC",
          "bcc-fe": "BCC Fe", "fe-bcc-16": "FeBCC · 16", "zrb2": "ZrB₂ · 76",
          "diamond-dc": "C · DC", "silicon-lno": "Si · DC-LNO", "diamond-krylov": "C · Krylov",
          "methane-ef": "Methane · EF", "diamond-64": "C · 64"}
REFERENCES = {"upstream": "Upstream 4.0.1", "stable": "Previous stable", "before": "Before change"}
REPO = "https://github.com/cohsh/OpenMX-GitHub"


def commit(sha):
    return f"[{sha[:7]}]({REPO}/commit/{sha})"


def display(value, fmt=".3f"):
    return "—" if value is None or value == UNKNOWN else format(value, fmt)


def layout(row):
    return "{ranks} × {threads}".format(**row["layout"])


def ratio_label(value):
    return "—" if value is None else f"{value:.3f}×"


@lru_cache(maxsize=1)
def material_labels():
    """Load labels in protocol order only when a material is requested."""
    spec = definition("v3")
    return {name: spec["cases"][name]["label"] for name in spec["sets"]["materials"]["cases"]}


def system_label(row):
    name = row["name"]
    if re.fullmatch(r"d[0-9]+-k[0-9]+", name):
        return f'Diamond · {row["atoms"]} · {mesh(row["kgrid"])}'
    return LABELS[name] if name in LABELS else material_labels()[name]


def observations(record):
    for case in record["cases"]:
        name = system_label(case)
        if case["status"] == "invalid":
            # Diagnostics can compare two attempts of the same build.
            case = dict(case, maximum_difference=dict.fromkeys(case["maximum_difference"], UNKNOWN))
            yield dict(name=name, layout=layout(case), status=case["reason"], ratio=None,
                       case=case, baseline=None, candidate=None)
            continue
        wall = measure_series(case, "wall_seconds")
        rss = measure_series(case, "peak_rss_kib")
        reversals = wall["paired_ratios"]["min"] < 1 < wall["paired_ratios"]["max"]
        speed = wall["baseline_over_candidate"]
        status = "mixed order" if reversals else "faster" if speed > 1 else "slower" if speed < 1 else "equal"
        if case["regressions"]:
            status += " · regression"
        yield dict(name=name, layout=layout(case), status=status, case=case, ratio=speed,
                   baseline=wall["baseline"]["median"], candidate=wall["candidate"]["median"],
                   rss_base=rss["baseline"]["median"], rss_new=rss["candidate"]["median"],
                   rss_percent=100*(rss["candidate"]["median"]/rss["baseline"]["median"]-1))


def study_key(rec):
    return (rec["version"], rec["set"], rec["reference"], rec["baseline"],
            tuple((case.get("name"), layout(case) if "layout" in case else None, case["environment_id"]) for case in rec["cases"]),
            tuple(sorted({case["environment_id"] for case in rec["cases"]})))


def latest(records, *, revisions=None, environments=None):
    """Prefer matching sources, then the latest date. Never rank results by speed."""
    def priority(row):
        if revisions is None:
            return (True, row["date"], 0)
        current, order = revisions[row["candidate"]]
        return current, row["date"], order

    ordered = sorted(records, key=lambda row: (priority(row)[0], row["version"] == "v1",
                     row["set"] == "standard", row["reference"] == "upstream", priority(row)), reverse=True)
    dates = {}
    studies = []
    for rec in ordered:
        if rec["profile"]:
            continue
        # Scaling checks belong to their entire series.
        independent = rec["set"] == "materials" or (revisions is not None and
                      rec["set"] not in ("scaling", "standard", "smoke"))
        selections = ([case] for case in rec["cases"]) if independent else [rec["cases"]]
        visible = []
        for cases in selections:
            keyed = cases
            if environments is not None:
                keyed = [dict(c, environment_id=display_id(c, environments)) for c in cases]
            key = study_key(dict(rec, cases=keyed))
            if dates.setdefault(key, priority(rec)) == priority(rec):
                visible.extend(cases)
        if len(visible) == len(rec["cases"]):
            studies.append(rec)
        elif visible:
            # Link a partial view to the complete, unchanged archive.
            studies.append(dict(rec, cases=visible, source_record=rec))
    return studies


def mesh(grid):
    return "×".join(map(str, grid)) or "—"


def model(context):
    hw = context["hardware"]
    if hw["gpu_count"]:
        return "GPU · "+", ".join(sorted({device["model"] for device in hw["gpus"]}) or [UNKNOWN])
    return hw["cpu"] if hw["cpu"] != UNKNOWN else "CPU model unknown"


def configuration(context, identity, local=False, related=()):
    hw, build = context["hardware"], context["build"]
    ram = hw["memory_kib"]
    memory = f"{ram/2**20:.1f} GiB" if ram != UNKNOWN else "memory unknown"
    sockets = "socket" if hw["sockets"] == 1 else "sockets"
    fields = [f'{hw["sockets"]} {sockets}, {hw["physical_cores"]} physical cores, {memory}']
    if hw["gpu_count"]:
        devices = ", ".join(UNKNOWN if d["vram_mib"] == UNKNOWN else f'{d["vram_mib"]} MiB'
                            for d in hw["gpus"])
        fields.append(f'Host {hw["cpu"]}, GPU count {hw["gpu_count"]}, VRAM {devices}')
    cc, fc = build["c"], build["fortran"]

    def compiler(c):
        return c["family"]+" "+c["version"]

    if compiler(cc) == compiler(fc):
        fields.append("C and Fortran "+compiler(cc))
    else:
        fields.extend(["C "+compiler(cc), "Fortran "+compiler(fc)])
    libs = build["libraries"]
    for key, entry in libs.items():
        provider = entry["provider"]
        if provider == UNKNOWN and key != "mpi":
            continue
        prefix = {"openmp": "OpenMP", "scalapack": "ScaLAPACK", "gpu_driver": "GPU driver"}.get(key, key.upper())
        label = provider if prefix.lower() in provider.lower() else prefix+" "+provider
        fields.append(label+" "+entry["version"])
    folder = "environments" if local else "benchmarks/environments"
    if related:
        fields.append("Environments "+" · ".join(
            f"[{key[:8]}]({folder}/{key}.json)" for key in (identity, *related)))
    else:
        fields.append(f"[Environment]({folder}/{identity}.json)")
    return " · ".join(fields)


def report_table(record, contexts, *, records=None, local=False, previous=False):
    label = "Pre-suite study" if record["version"] == "pilot" else record["set"]+" "+record["version"]
    if records or is_partial(record):
        label += " · subset"
    if previous:
        label += " · Previous build (current version unmeasured)"
    sources = {}
    if local:
        links = "[Manifest](manifest.json)"
        if "reuse" in record:
            links += " · Saved upstream measurements from "+record["reuse"]["date"]
    elif records:
        links = ""
        for item in records:
            sources.setdefault(item["cases"][0]["name"], []).append(item)
    else:
        source = record.get("source_record", record)
        links = f'[Record](benchmarks/history/{record_name(source)})'
    title = (f'**{label}** · {REFERENCES[record["reference"]]} '
             f'{commit(record["baseline"])} → Fork {commit(record["candidate"])} · {record["date"]}'
             + (f' · {links}' if links else ""))
    lines = []
    identities = study_key(record)[-1]
    related = ()
    if records and record["set"] == "materials":
        identities = sorted({r["cases"][0]["environment_id"] for r in records})
        identities, related = identities[:1], identities[1:]
    for identity in identities:
        context = contexts[identity]
        if local or record["reference"] != "upstream":
            lines.extend([f'**{model(context)}**', ""])
        lines.extend([configuration(context, identity, local, related), ""])
    reference = "Upstream" if record["reference"] == "upstream" else "Reference"
    candidate = "Earlier build" if previous else "Dev."
    if "gpu" in record:
        reference += " + NVBLAS"
        candidate += " + CUDA"
        solver = "cuSOLVER and " if "lno" in record["gpu"]["candidate"].split("+") else ""
        lines.extend([f"Both builds link NVBLAS. The fork also uses {solver}CUDA grid kernels. "
                      "Each record lists GPU DGEMM calls through NVBLAS for both builds. "
                      "The ratio includes all solver changes. Peak RSS covers host memory only.", ""])
    lines.extend([title, "",
                  f"| System | {reference} (s) | {candidate} (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | "
                  "Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |",
                  "| --- |"+" ---: |"*13+" --- |"])
    parallel = {}
    if record["set"] == "scaling":
        lines[-2] += " Dev. efficiency |"
        lines[-1] += " ---: |"
        for _, sample, cost in scaling_series(record):
            parallel[sample["name"], layout(sample)] = (
                display(cost["parallel_efficiency"]["wall_seconds"], ".1%") if cost else "Incomparable")
    for row in observations(record):
        case = row["case"]
        diff = case["maximum_difference"]
        checks = case["reason"]
        timing = ["—"]*5
        if row["ratio"] is not None:
            timing = [display(row["baseline"]), display(row["candidate"]), ratio_label(row["ratio"]),
                      display(row["rss_base"]/1024, ".2f"), display(row["rss_new"]/1024, ".2f")]
            checks = "Pass"
            if row["status"].startswith("mixed"):
                checks += ", mixed timing"
            if "wall_seconds" in case["regressions"]:
                checks += ", time regression"
            if "peak_rss_kib" in case["regressions"]:
                checks += f', RSS regression ({row["rss_percent"]:+.2f}%)'
        name = row["name"]
        for item in sources.get(case["name"], []):
            path = "benchmarks/history/"+record_name(item)
            attempt = item["cases"][0]
            if attempt["status"] == case["status"]:
                name = f"[{name}]({path})"
            else:
                require(attempt["status"] == "invalid", "unreported measurement")
                checks += f' · [rejected run ({attempt["reason"]})]({path})'
        columns = [name, *timing, str(case["atoms"]), str(case["orbitals"]),
                   str(case["layout"]["ranks"]), str(case["layout"]["threads"]),
                   mesh(case["kgrid"]), mesh(case["grid"]), display(diff["energy_hartree"], ".3g"),
                   display(diff["force_ha_bohr"], ".3g"), checks]
        if record["set"] == "scaling":
            columns.append(parallel.get((case["name"], row["layout"]), "—"))
        lines.append("| "+" | ".join(columns)+" |")
    return lines


def stage_table(record):
    """Summarize stage maxima without treating overlapping timers as additive."""
    stages = {"DFT": "DFT", "Diagonalization": "Diagonalization", "Set_Hamiltonian": "Hamiltonian",
              "FFT(2D)_Density": "Density FFT", "Poisson": "Poisson", "Force": "Force", "Stress": "Stress"}
    used = [key for key in stages if any(row[side]["stages"][key] != UNKNOWN
            for row in record["cases"] for side in ("baseline", "candidate"))]
    if not used:
        return []
    labels = ["DFT / SCF sample", *(stages[key] for key in used)]
    lines = ["", "Median seconds, reference → development. Stage maxima can overlap.", "",
             "| System | MPI × OMP | "+" | ".join(labels)+" |", "| --- |"+" ---: |"*(len(labels)+1)]
    for result in observations(record):
        row = result["case"]
        values = [[display(row[side]["dft_seconds_per_scf_sample"]),
                   *(display(row[side]["stages"][key]) for key in used)] for side in ("baseline", "candidate")]
        lines.append("| "+" | ".join([result["name"], result["layout"],
                                      *(" → ".join(pair) for pair in zip(*values))])+" |")
    return lines


def comparison(record, contexts, *, records=None, local=False, previous=False):
    lines = report_table(record, contexts, records=records, local=local, previous=previous)
    if not local:
        lines.extend(["", "<details>", "<summary>SCF iterations, numerical checks and timings</summary>"])
    prefix = "Planned sampling of " if any(row["status"] == "invalid" for row in record["cases"]) else ""
    lines.extend(["", f'{prefix}{record["warmup_pairs"]} warm-up and {record["pairs"]} measured pairs.', "",
                  "| System | MPI × OMP | SCF samples per pair | RSS change | Max Δσ (Ha/Bohr³) | "
                  "Max ΔM (μB) | Max site ΔM (μB) | Timing |",
                  "| --- | ---: | --- | ---: | ---: | ---: | ---: | --- |"])
    for r in observations(record):
        item = r["case"]
        diff = item["maximum_difference"]
        samples = ", ".join(f"{sum(a)}/{sum(b)}" for a, b in zip(item["baseline"]["scf_samples"],
                                                                  item["candidate"]["scf_samples"]))
        values = [display(diff[k], ".3g") for k in
                  ("stress_ha_bohr3", "spin_moment_muB", "atomic_moment_muB")]
        rss = f'{r["rss_percent"]:+.2f}%' if r["ratio"] is not None else "—"
        lines.append("| "+" | ".join([r["name"], r["layout"], samples or "—", rss, *values, r["status"]])+" |")
    if record["version"] != "pilot":
        lines.extend(stage_table(record))
    if record["version"] == "pilot":
        lines.extend(["", "This study used a 15³ diamond grid and no discarded warm-up. "
                      "See [force measurements](docs/force-performance.md) for the oneAPI 2025.2 build, "
                      "slower kernels, eight-rank replay, finite differences and an out-of-tolerance GaAs run. "
                      "The fixed standard suite uses a different diamond grid."])
    if not local:
        lines.extend(["", "</details>"])
    return "\n".join(lines)


def parallel_table(records, environments, previous=()):
    lines = []
    for record in records:
        if record["set"] != "scaling":
            continue
        cpu = model(environments[record["cases"][0]["environment_id"]])
        build = "Previous build" if record["candidate"] in previous else "Candidate"
        lines.extend([f'**{cpu}** · {record["version"]} · {build} {commit(record["candidate"])} · '
                      f'{record["date"]} · [Record](benchmarks/history/{record_name(record)})', "",
                      "| Case | MPI × threads | Wall (s) | Speedup | Efficiency |",
                      "| --- | --- | ---: | ---: | ---: |"])
        for first, row, cost in scaling_series(record):
            name = system_label(row)
            pair = layout(first)+" → "+layout(row)
            if cost:
                wall = cost["wall_seconds"]
                lines.append(f'| {name} | {pair} | {wall["baseline"]["median"]:.3f} → '
                             f'{wall["candidate"]["median"]:.3f} | {ratio_label(wall["baseline_over_candidate"])}'
                             f' | {cost["parallel_efficiency"]["wall_seconds"]:.1%} |')
            else:
                lines.append(f'| {name} | {pair} | — | — | — |')
        lines.append("")
    return lines


def current_comparisons(records, sources, identity):
    """Filter by source before selecting the latest direct study of each workload."""
    return latest(r for r in records if r["reference"] == "upstream"
                  and sources.get(r["candidate"]) == identity)


UNMEASURED = "No direct standard measurement is available for the current CPU sources."


def cpu_standard(record):
    return record["set"] == "standard" and "gpu" not in record


def model_groups(records, environments):
    groups = {}
    for record in records:
        identities = study_key(record)[-1]
        models = {model(environments[key]) for key in identities}
        require(len(models) == 1 and (len(identities) == 1 or record["set"] == "scaling"),
                "a fixed-layout table requires one environment")
        heading = models.pop()
        groups.setdefault(heading, []).append(record)
    return groups


def display_context(context):
    """Round OS memory to the nearest MiB solely for grouping published rows."""
    hardware = context["hardware"]
    ram = hardware["memory_kib"]
    if ram == UNKNOWN or hardware["gpu_count"]:
        return context
    return dict(context, hardware=dict(hardware, memory_kib=((ram+512)//1024)*1024))


def check_material_placement(cases, environments):
    """Check placement between rows after history() has verified each pair."""
    first = None
    for case in cases:
        if case["status"] == "invalid":
            continue
        key = case["environment_id"]
        run = dict(environment_id=key, context=display_context(environments[key]),
                   observed=case["observed"][0])
        if first is None:
            first = run
        else:
            check_conditions(first, run)


def display_id(case, environments):
    return checksum(display_context(environments[case["environment_id"]]))


def published_comparisons(records, sources, identity, environments):
    """Select one measured revision per workload without changing any timing pair."""
    revisions = {sha: (source == identity, i) for i, (sha, source) in enumerate(sources.items())}
    eligible = (r for r in records if r["reference"] == "upstream" and r["candidate"] in revisions)
    selected = latest(eligible, revisions=revisions, environments=environments)
    previous = {r["candidate"] for r in selected if not revisions[r["candidate"]][0]}
    return selected, previous


def table_groups(studies, environments, *, publication=False):
    """Present compatible, independently archived sweep points in one table."""
    groups = {}
    for study in studies:
        cases = study["cases"]
        gpu = publication and "gpu" in study
        grouped = gpu or study["set"] in ("size", "kmesh", "materials")
        if grouped and len(cases) == 1 and "source_record" not in study:
            metadata = {k: v for k, v in study.items() if k != "cases"}
            if gpu:
                # Dispatch counts belong to the individual measurements.
                metadata["gpu"] = {k: v for k, v in study["gpu"].items() if k != "dgemm"}
            key = checksum(metadata)
            identity = cases[0]["environment_id"]
            if publication and study["set"] == "materials":
                identity = display_id(cases[0], environments)
            groups.setdefault((key, identity), []).append(study)
        else:
            yield study, None
    for points in groups.values():
        if points[0]["set"] == "materials":
            order = {name: i for i, name in enumerate(material_labels())}
            points.sort(key=lambda r: order[r["cases"][0]["name"]])
        else:
            points.sort(key=lambda r: (r["cases"][0]["atoms"], r["cases"][0]["kgrid"]))
        # Link rejected attempts to the one eligible result, if unambiguous.
        materials = publication and points[0]["set"] == "materials"
        by_name = {}
        for point in points:
            by_name.setdefault(point["cases"][0]["name"], []).append(point)
        cases, sources = [], []
        for attempts in by_name.values():
            rows = [p["cases"][0] for p in attempts]
            if materials and len(rows) > 1:
                rows = [row for row in rows if row["status"] != "invalid"]
            if len(rows) == 1:
                cases.extend(rows)
                sources.extend(attempts)
            else:
                for point in attempts:
                    yield point, None
        if len(sources) > 1:
            view = dict(sources[0], cases=cases)
            try:
                if materials:
                    check_material_placement(cases, environments)
                else:
                    check_environments(view, environments)
            except ValueError:
                pass  # Report valid direct pairs separately if placement changed.
            else:
                yield view, sources
                continue
        for point in sources:
            yield point, None


def plot_label(row):
    case = row["case"]
    labels = {"methane": "CH₄", "methane-ef": "CH₄, EF", "diamond": "C, diamond",
              "diamond-64": "C, diamond", "gaas-soc": "GaAs, zinc blende, SOC",
              "silicon-lno": "Si, diamond, LNO"}
    label = labels.get(case["name"], row["name"])
    if row["name"].startswith("Diamond ·"):
        label = f'C, diamond, {mesh(case["kgrid"])}'
    return f'{label} · N={case["atoms"]} · {row["layout"]} · {ratio_label(row["ratio"])}'


def plotted_tables(studies, environments):
    """Keep same-day comparisons of a binary pair together on each machine."""
    groups = {}
    for record, records in table_groups(studies, environments, publication=True):
        key = (record["baseline"], record["candidate"], record["baseline_sha256"],
               record["candidate_sha256"], record["date"], study_key(record)[-1])
        groups.setdefault(key, []).append((record, records))
    for tables in groups.values():
        series = {}
        for report, _ in tables:
            for row in observations(report):
                if row["ratio"] is not None:
                    identity = row["case"]["environment_id"]
                    if report["set"] == "materials":
                        identity = report["cases"][0]["environment_id"]
                    series.setdefault(identity, []).append((row, plot_label(row)))
        plots = {key: points for key, points in series.items() if len(points) > 1}
        for index, table in enumerate(tables):
            yield table, (plots if not index else {})


def direct_tables(groups, environments, *, page, previous=(), supplemental=False):
    if not supplemental and not any(cpu_standard(r) and r["candidate"] not in previous
               for studies in groups.values() for r in studies):
        if page and not groups:
            yield "| Reference | Status |"
            yield "| --- | --- |"
            yield f'| {REFERENCES["upstream"]} | Not measured |'
            yield ""
        yield UNMEASURED
        yield ""
    for heading, studies in groups.items():
        yield "### "+heading
        yield ""
        for (record, records), series in plotted_tables(studies, environments):
            earlier = record["candidate"] in previous
            if page:
                lines = report_table(record, environments, records=records, previous=earlier)
                table = next(i for i, line in enumerate(lines) if line.startswith("|"))
                yield from lines[:table]
                for identity, points in series.items():
                    if len(series) > 1:
                        yield f'Environment `{identity[:12]}`'
                        yield ""
                    yield '<div tabindex="0" markdown="1">'
                    yield ""
                    yield "{::nomarkdown}"
                    yield scatter(points)
                    yield "{:/nomarkdown}"
                    yield ""
                    yield "</div>"
                    yield ""
                yield '<div tabindex="0" markdown="1">'
                yield ""
                yield from lines[table:]
                yield ""
                yield "</div>"
            else:
                yield comparison(record, environments, records=records, previous=earlier)
            yield ""


ARCHIVE_LINK = "[Measurement history](benchmarks/history/README.md)"


def index(records, environments, groups, previous=()):
    scope = "Measurements" if any("gpu" in r for r in records) else "CPU measurements"
    lines = ["# Latest Benchmark Results", "",
             f"{scope} for this unofficial fork of [OpenMX](https://www.openmx-square.org/). "
             "Tables marked as subsets cover only the cases and layouts shown. "
             "Speedup divides the reference median by the candidate median for the same case. "
             "Peak RSS is per process, using the largest rank peak for MPI. "
             "A positive RSS change means more memory. A dash marks missing or inapplicable data.", ""]
    lines.extend(["## Direct comparisons with upstream 4.0.1", ""])
    lines.extend(direct_tables(groups, environments, page=False, previous=previous))
    series = [record for record in records if is_series(record)]
    if series:
        lines.extend(["## Controlled series", "",
                      "<details>", "<summary>System size, k-point sampling and parallel layouts</summary>", ""])
        lines.extend(direct_tables(model_groups(series, environments), environments, page=False,
                                   previous=previous, supplemental=True))
        lines.extend(["</details>", ""])
    if any(r["set"] == "scaling" for r in records):
        lines.extend(["## Parallel performance", "",
                      "Efficiency divides the development version's wall-time speedup "
                      "by the increase in MPI ranks times OpenMP threads.", "",
                      *parallel_table(records, environments, previous)])
    versions = ["v1", "v2"]
    if any(r["version"] == "v3" for r in records):
        versions.append("v3")
    links = [f"[{version}](benchmarks/{version}.json)" for version in versions]
    catalogs = ", ".join(links[:-1])+" and "+links[-1]
    lines.extend(["## Reproduction and scope", "",
                  "Use the [fixed suite protocol](docs/benchmarks.md), the "
                  f"{catalogs} catalogs and the [numerical checks](openmx4.0/tests/README.md). "
                  "SCF convergence, parameter convergence and physical accuracy are distinct. "
                  "Agreement of two builds alone cannot establish the latter two.", "",
                  ARCHIVE_LINK, ""])
    return "\n".join(lines)


def archive_index(records):
    lines = ["# Benchmark measurement history", "", "[Latest results](../../BENCHMARKS.md)", "",
             "The [early comparison with 4.0.1](../../docs/cpu-comparison.md) and "
             "[band measurements](../../docs/band-performance.md) predate the fixed suites.", ""]
    for rec in reversed(records):
        mode = "diagnostic counters" if rec["profile"] else "ordinary timing"
        if "gpu" in rec:
            mode += " · GPU"
        if is_partial(rec):
            mode += " · subset"
            if rec["set"] == "materials":
                mode += " · "+system_label(rec["cases"][0])
        lines.append(f'- [{rec["date"]} · {rec["set"]} · {rec["version"]} · {mode} · '
                     f'{rec["baseline"][:7]} → {rec["candidate"][:7]}]({record_name(rec)})')
    lines.extend(["", "Regenerate these tables with `python3 tools/openmx_report.py`.", ""])
    return "\n".join(lines)


# Limit the site to reviewed prose, direct comparisons and repository links.
HIGHLIGHTS = "a039ecbd987c6ad039d7a71c3214bd38f88db7ffd5abbb8e1fff26c122d92ad1"
PAGE = """---
layout: null
permalink: /index.html
---
{::nomarkdown}
<!DOCTYPE html>
<html lang="en"><head>
<meta charset="utf-8" />
<meta name="viewport" content="width=device-width, initial-scale=1" />
<title>OpenMX benchmark results</title>
<style>
body { max-width: 82rem; margin: 1rem auto; padding: 0 1rem; background: white; color: black; font: 1rem/1.5 system-ui, sans-serif; }
h2 { font-size: 1.125rem; margin: 1em 0 0.5em; }
h3 { font-size: 1rem; margin: 1em 0 0; }
p { margin: 0.5em 0; }
div { overflow-x: auto; }
svg { display: block; width: 44rem; max-width: 100%; min-width: 38rem; font-size: 14px; }
table { border-collapse: collapse; font-variant-numeric: tabular-nums; }
th, td { border: 1px solid #aaa; padding: 0.3em 0.4em; text-align: left; }
td { white-space: nowrap; }
</style></head><body>
{:/nomarkdown}

## Benchmark results
"""


def is_series(record):
    return record["set"] in ("size", "kmesh", "scaling")


def site(groups, contexts, previous=(), has_series=False):
    highlights = (ROOT/"HIGHLIGHTS.md").read_bytes()
    require(digest(highlights) == HIGHLIGHTS, "review the updated highlights before publishing")
    _, introduction, changes = highlights.decode().split("\n\n", 2)
    introduction = " ".join(introduction.splitlines())
    bullets = [line for line in changes.splitlines() if line.startswith("- ")]
    lines = [PAGE]
    lines.extend(direct_tables(groups, contexts, page=True, previous=previous))
    if groups:
        lines.extend(["The axes use the same log scale. Points below the diagonal are faster. N counts atoms. Layouts are MPI ranks × threads. Times and peak process RSS are medians. ΔE and ΔF are the largest absolute differences.", ""])
    if has_series:
        lines.extend(["[Size, k-point and parallel series](BENCHMARKS.md#controlled-series)", ""])
    lines.extend(["[Methods](docs/benchmarks.md) · [Details](BENCHMARKS.md) · "+ARCHIVE_LINK,
                  "", "## Key changes from upstream", "", introduction, "", *bullets, "",
                  f'[Source code]({REPO})', "",
                  "{::nomarkdown}", "</body></html>", "{:/nomarkdown}", ""])
    return re.sub(r"\]\((?!https://)", "]("+REPO+"/blob/develop/", "\n".join(lines))


def generate(check_only=False, rendered=None, require_upstream=False):
    records, environments = history()
    identity = source_id(ROOT/"openmx4.0"/"source")
    sources = published_sources()
    if require_upstream:
        standard = [r for r in current_comparisons(records, sources, identity) if cpu_standard(r)]
        require(standard and all(case["status"] != "invalid" for row in standard for case in row["cases"]),
                "a complete direct comparison against upstream is required")
    page = ROOT/"docs"/"index.md"
    selected, previous = published_comparisons(records, sources, identity, environments)
    overview = [record for record in selected if not is_series(record)]
    groups = model_groups(overview, environments)
    files = {ROOT/"BENCHMARKS.md": index(selected, environments, groups, previous),
             ROOT/"benchmarks"/"history"/"README.md": archive_index(records),
             page: site(groups, environments, previous, len(overview) != len(selected))}
    if rendered:
        check_page(rendered.read_text(encoding="utf-8"), files[page])
    for path, text in files.items():
        if check_only or rendered:
            require(path.read_text(encoding="utf-8") == text, "stale benchmark tables")
        else:
            path.write_text(text, encoding="utf-8")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="check that generated files are current")
    parser.add_argument("--check-html", type=Path, help="also verify a rendered copy of the page")
    parser.add_argument("--require-upstream", action="store_true",
                        help="check the tables and require a complete direct standard comparison")
    args = parser.parse_args()
    try:
        generate(args.check or args.require_upstream, args.check_html, args.require_upstream)
    except (OSError, ValueError, KeyError, TypeError, IndexError) as exc:
        if args.require_upstream:
            sys.exit("Verify the current tables and a complete direct standard comparison against upstream.")
        sys.exit("Cannot generate the benchmark index. Check the records and environment identifiers.")
