"""Generate benchmark tables from verified observations."""

import argparse
import re
from pathlib import Path
import sys

from openmx_archive import history, measure_series, record_name, scaling_series
from openmx_catalog import ROOT, published_sources, source_id
from openmx_cli import digest, require
from openmx_markup import check_page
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


def observations(record):
    for case in record["cases"]:
        name = LABELS[case["name"]]
        if case["status"] == "invalid":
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
            tuple(sorted({case["environment_id"] for case in rec["cases"]})))


def latest(records):
    # Keep distinct workloads, controls and machines separate.
    groups = {}
    for rec in records:
        if rec["profile"]:
            continue
        key = study_key(rec)
        # The archive records dates only. Show every study tied for the latest day.
        if key not in groups or rec["date"] > groups[key][0]["date"]:
            groups[key] = [rec]
        elif rec["date"] == groups[key][0]["date"]:
            groups[key].append(rec)
    # Lead with the direct upstream comparison even after a newer incremental study.
    studies = [row for group in groups.values() for row in group]
    return sorted(studies, key=lambda row: (row["version"] == "v1", row["set"] == "standard",
                  row["reference"] == "upstream", row["date"]), reverse=True)


def mesh(grid):
    return "×".join(map(str, grid)) or "—"


def model(context):
    hw = context["hardware"]
    if hw["gpu_count"]:
        return "GPU · "+", ".join(sorted({device["model"] for device in hw["gpus"]}) or [UNKNOWN])
    return hw["cpu"] if hw["cpu"] != UNKNOWN else "CPU model unknown"


def configuration(context, identity):
    hw, build = context["hardware"], context["build"]
    ram = hw["memory_kib"]
    memory = f"{ram/2**20:.1f} GiB" if ram != UNKNOWN else "memory unknown"
    fields = [f'{hw["sockets"]} sockets, {hw["physical_cores"]} physical cores, {memory}']
    if hw["gpu_count"]:
        fields.append(f'{hw["gpu_count"]} GPUs, host {hw["cpu"]}')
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
        prefix = {"openmp": "OpenMP", "scalapack": "ScaLAPACK"}.get(key, key.upper())
        label = provider if prefix.lower() in provider.lower() else prefix+" "+provider
        fields.append(label+" "+entry["version"])
    fields.append(f"[Environment](benchmarks/environments/{identity}.json)")
    return " · ".join(fields)


def report_table(record, contexts, *, previous=False):
    label = "Pre-suite study" if record["version"] == "pilot" else record["set"]+" "+record["version"]
    title = (f'**{label}** · {REFERENCES[record["reference"]]} '
             f'{commit(record["baseline"])} → Development {commit(record["candidate"])} · {record["date"]}'
             f' · [Record](benchmarks/history/{record_name(record)})')
    lines = []
    for identity in study_key(record)[-1]:
        context = contexts[identity]
        if not upstream_standard(record):
            lines.extend([f'**{model(context)}**', ""])
        lines.extend([configuration(context, identity), ""])
    if previous:
        lines.extend(["**Earlier development revision.** Current CPU sources unmeasured in this environment.", ""])
    reference = "Upstream" if record["reference"] == "upstream" else "Reference"
    lines.extend([title, "",
                  f"| System | {reference} (s) | Dev. (s) | Speedup | RSS ref. (MiB) | RSS dev. (MiB) | "
                  "Atoms | Orbitals | MPI ranks | OpenMP threads | k grid | FFT grid | ΔE (Ha) | ΔF (Ha/Bohr) | Checks |",
                  "| --- |"+" ---: |"*13+" --- |"])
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
            if case["regressions"]:
                checks += ", cost alert"
        columns = [row["name"], *timing, str(case["atoms"]), str(case["orbitals"]),
                   str(case["layout"]["ranks"]), str(case["layout"]["threads"]),
                   mesh(case["kgrid"]), mesh(case["grid"]), display(diff["energy_hartree"], ".3g"),
                   display(diff["force_ha_bohr"], ".3g"), checks]
        lines.append("| "+" | ".join(columns)+" |")
    return lines


def comparison(record, contexts, *, previous=False):
    lines = report_table(record, contexts, previous=previous)
    lines.extend(["", f'{record["warmup_pairs"]} warm-up and {record["pairs"]} measured pairs.', "",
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
    if record["version"] == "pilot":
        lines.extend(["", "This study used a 15³ diamond grid and no discarded warm-up. "
                      "See [force measurements](docs/force-performance.md) for the oneAPI 2025.2 build, "
                      "slower kernels, eight-rank replay, finite differences and an out-of-tolerance GaAs run. "
                      "The fixed standard suite uses a different diamond grid."])
    return "\n".join(lines)


def parallel_table(records):
    lines = []
    for record in records:
        if record["set"] != "scaling":
            continue
        lines.extend([f'Candidate {commit(record["candidate"])} · {record["date"]}', "",
                      "| Case | MPI × threads | Wall (s) | Speedup | Efficiency |",
                      "| --- | --- | ---: | ---: | ---: |"])
        for first, row, cost in scaling_series(record):
            name = LABELS[row["name"]]
            pair = layout(first)+" → "+layout(row)
            if cost:
                wall = cost["wall_seconds"]
                lines.append(f'| {name} | {pair} | {wall["baseline"]["median"]:.3f} → '
                             f'{wall["candidate"]["median"]:.3f} | {ratio_label(wall["baseline_over_candidate"])}'
                             f' | {cost["parallel_efficiency"]["wall_seconds"]:.1%} |')
            else:
                lines.append(f'| {name} | {pair} | — | — | — |')
        lines.append("")
    return lines or ["No validated whole-run scaling series is available yet.", ""]


def upstream_standard(record):
    return record["set"] == "standard" and record["reference"] == "upstream"


def current_comparisons(records, sources, identity):
    """Match sources before selecting the latest direct study for each environment."""
    return latest(r for r in records if upstream_standard(r)
                  and sources.get(r["candidate"]) == identity)


UNMEASURED = "No direct standard measurement is available for the current CPU sources."


def standard_groups(records, environments, current):
    """Retain the last direct comparison on machines without a current measurement."""
    measured = {study_key(row) for row in current}
    studies = [(r, False) for r in current]
    studies.extend((r, True) for r in latest(records) if upstream_standard(r) and study_key(r) not in measured)
    groups = {}
    for record, previous in studies:
        identities = study_key(record)[-1]
        require(len(identities) == 1, "a standard table requires one environment")
        heading = model(environments[identities[0]])
        groups.setdefault(heading, []).append((record, previous))
    return groups


def standard_tables(groups, environments, *, page):
    for heading, studies in groups.items():
        yield "### "+heading
        yield ""
        for record, previous in studies:
            if page:
                lines = report_table(record, environments, previous=previous)
                table = next(i for i, line in enumerate(lines) if line.startswith("|"))
                yield from lines[:table]
                yield '<div tabindex="0" markdown="1">'
                yield ""
                yield from lines[table:]
                yield ""
                yield "</div>"
            else:
                yield comparison(record, environments, previous=previous)
            yield ""


def index(records, environments, groups):
    featured = latest(records)
    require(featured, "a benchmark index needs an unprofiled study")
    lines = ["# Latest Benchmark Results", "",
             "CPU measurements for this unofficial fork of [OpenMX](https://www.openmx-square.org/). "
             "Speedup divides the reference median by the candidate median for the same case. "
             "Peak RSS is per process, using the largest rank peak for MPI. "
             "A positive RSS change means more memory. A dash marks missing or inapplicable data.", ""]
    lines.extend(["## Standard · Upstream 4.0.1", ""])
    if not groups:
        lines.extend([UNMEASURED, ""])
    lines.extend(standard_tables(groups, environments, page=False))
    supplementary = [r for r in featured if not upstream_standard(r)]
    if supplementary:
        lines.extend(["## Supplementary comparisons", ""])
    for record in supplementary:
        reference = REFERENCES[record["reference"]]
        heading = f'### {record["set"].capitalize()} · {reference} · {record["candidate"][:7]}'
        lines.extend([heading, "", comparison(record, environments), ""])
    for kind, label in REFERENCES.items():
        if kind != "upstream" and not any(r["reference"] == kind and r["set"] == "standard" for r in featured):
            lines.extend([f"**{label}.** No standard comparison is available for this reference.", ""])
    lines.extend(["## Parallel performance", "",
                  "Strong scaling requires the same executable, workload and hardware. "
                  "Efficiency divides elapsed-time speedup by the increase in MPI ranks times OpenMP threads. "
                  "Separate the [eight-rank force checks](docs/force-performance.md#eight-rank-force-replay) "
                  "from whole-run scaling.", "",
                  *parallel_table(featured),
                  "## Reproduction and scope", "",
                  "Use the [fixed suite protocol](docs/benchmarks.md), the "
                  "[versioned catalog](benchmarks/v1.json) and the [numerical checks](openmx4.0/tests/README.md). "
                  "SCF convergence, parameter convergence and physical accuracy are distinct. "
                  "Agreement of two builds alone cannot establish the latter two.", "",
                  "## Measurement history", "",
                  "The [earlier comparison with unmodified 4.0.1](docs/cpu-comparison.md) "
                  "and [band measurements](docs/band-performance.md) predate the fixed suites.", ""])
    for rec in reversed(records):
        mode = "diagnostic counters" if rec["profile"] else "ordinary timing"
        lines.append(f'- [{rec["date"]} · {rec["set"]} · {rec["version"]} · {mode} · '
                     f'{rec["baseline"][:7]} → {rec["candidate"][:7]}](benchmarks/history/{record_name(rec)})')
    lines.extend(["", "Regenerate these tables with `python3 tools/openmx_report.py`.", ""])
    return "\n".join(lines)


# Limit the site to reviewed prose, the standard tables and repository links.
HIGHLIGHTS = "cacbe4970d28e98d9028723f7dec57d69079a93acce6d4c4f922f541796a0762"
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
table { border-collapse: collapse; font-variant-numeric: tabular-nums; }
th, td { border: 1px solid #aaa; padding: 0.3em 0.4em; text-align: left; }
td { white-space: nowrap; }
</style></head><body>
{:/nomarkdown}

## Benchmark results
"""


def site(groups, contexts):
    highlights = (ROOT/"HIGHLIGHTS.md").read_bytes()
    require(digest(highlights) == HIGHLIGHTS, "review the updated highlights before publishing")
    bullets = [line for line in highlights.decode().splitlines() if line.startswith("- ")]
    lines = [PAGE]
    if not groups:
        lines.extend(["| Reference | Status |", "| --- | --- |",
                      f'| {REFERENCES["upstream"]} | Not measured |', "", UNMEASURED, ""])
    lines.extend(standard_tables(groups, contexts, page=True))
    if groups:
        lines.extend(["Medians of wall time and peak process RSS. ΔE and ΔF are the largest absolute differences.", ""])
    lines.extend(["[Methods](docs/benchmarks.md) · [Full results and history](BENCHMARKS.md)",
                  "", "## Key changes from upstream", "", *bullets, "",
                  f'[Unofficial fork]({REPO}) of [OpenMX](https://www.openmx-square.org/).', "",
                  "{::nomarkdown}", "</body></html>", "{:/nomarkdown}", ""])
    return re.sub(r"\]\((?!https://)", "]("+REPO+"/blob/develop/", "\n".join(lines))


def generate(check_only=False, rendered=None, require_upstream=False):
    records, environments = history()
    current = current_comparisons(records, published_sources(), source_id(ROOT/"openmx4.0"/"source"))
    if require_upstream:
        require(current and all(case["status"] != "invalid" for row in current for case in row["cases"]),
                "a complete direct comparison against upstream is required")
    page = ROOT/"docs"/"index.md"
    groups = standard_groups(records, environments, current)
    files = {ROOT/"BENCHMARKS.md": index(records, environments, groups), page: site(groups, environments)}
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
