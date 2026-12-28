"""Render the benchmark index and accessible charts from verified observations."""

import argparse
from pathlib import Path
import sys

from openmx_archive import history, measure_series, record_name, scaling_series
from openmx_catalog import ROOT
from openmx_cli import require
from openmx_schema import UNKNOWN

LABELS = {"hydrogen": "H₂", "methane": "Methane", "diamond": "Cdia", "gaas-soc": "GaAs · SOC",
          "bcc-fe": "BCC Fe", "fe-bcc-16": "FeBCC · 16", "zrb2": "ZrB₂ · 76",
          "diamond-dc": "C · DC", "silicon-lno": "Si · DC-LNO", "diamond-krylov": "C · Krylov",
          "methane-ef": "Methane · EF", "diamond-64": "C · 64"}
REFERENCES = {"upstream": "Upstream 4.0.1", "stable": "Previous stable", "before": "Before change"}
REPO = "https://github.com/cohsh/OpenMX-GitHub"


def commit(sha):
    return f"[`{sha[:7]}`]({REPO}/commit/{sha})"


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


def latest(records):
    # Keep distinct workloads, controls and machines separate.
    groups = {}
    for rec in records:
        if rec["profile"]:
            continue
        key = (rec["version"], rec["set"], rec["reference"], rec["baseline"],
               tuple(sorted({case["environment_id"] for case in rec["cases"]})))
        if key not in groups or rec["date"] >= groups[key]["date"]:
            groups[key] = rec
    return sorted(groups.values(), key=lambda row: (row["version"] == "v1", row["set"] == "standard",
                  row["date"], row["reference"] == "upstream"), reverse=True)


def chart(record):
    """A proportional text chart also works in a plain Markdown reader."""
    rows = list(observations(record))
    sides = ("baseline", "candidate")
    scale = max([r[s] or 0 for r in rows for s in sides]+[0.001])
    lines = ["```text", "Median wall time (s)   Reference ░   Candidate █"]
    for row in rows:
        lines.append(f'{row["name"]}   {row["layout"]}   {ratio_label(row["ratio"])}   {row["status"]}')
        if row["ratio"] is not None:
            for side, symbol in zip(sides, "░█"):
                bars = max(1, round(30*row[side]/scale))
                lines.append(f'  {record[side][:7]} {symbol*bars:<30} {row[side]:8.3f}')
    lines.append("```")
    return "\n".join(lines)


def report_table(lines, rows):
    lines.extend(["| Case | MPI × threads | Wall (s) | Ratio | Peak RSS (KiB) | RSS change | Result |",
                  "| --- | ---: | ---: | ---: | ---: | ---: | --- |"])
    for row in rows:
        label = row["name"]
        if row["ratio"] is None:
            lines.append(f'| {label} | {row["layout"]} | — | — | — | — | {row["status"]} |')
        else:
            lines.append('| {} | {} | {:.3f} → {:.3f} | {} | {:.0f} → {:.0f} | {:+.2f}% | {} |'.format(
                label, row["layout"], row["baseline"], row["candidate"], ratio_label(row["ratio"]),
                row["rss_base"], row["rss_new"], row["rss_percent"], row["status"]))


def comparison(record, contexts):
    tag = "Pre-suite study" if record["version"] == "pilot" else record["version"]
    lines = [f'## {REFERENCES[record["reference"]]} · {record["set"]} · {tag}', "",
             f'{record["date"]} · {commit(record["baseline"])} → {commit(record["candidate"])} · '
             f'{record["warmup_pairs"]} warm-up and {record["pairs"]} measured pairs · '
             f'[Measurement record](benchmarks/history/{record_name(record)})', ""]
    rows = list(observations(record))
    report_table(lines, rows)
    lines.extend(["", "| Case | FFT grid | SCF samples per pair | Max ΔE (Ha) | Max ΔF (Ha/Bohr) | Max Δσ (Ha/Bohr³) | Max ΔM (μB) |",
                  "| --- | --- | --- | ---: | ---: | ---: | ---: |"])
    for r in rows:
        item = r["case"]
        diff = item["maximum_difference"]
        samples = ", ".join(f"{sum(a)}/{sum(b)}" for a, b in zip(item["baseline"]["scf_samples"],
                                                                  item["candidate"]["scf_samples"]))
        grid = " × ".join(map(str, item["grid"]))
        values = [display(diff[k], ".3g") for k in
                  ("energy_hartree", "force_ha_bohr", "stress_ha_bohr3", "spin_moment_muB")]
        lines.append("| "+" | ".join([r["name"], grid or "—", samples or "—"]+values)+" |")
    for identity in sorted({r["environment_id"] for r in record["cases"]}):
        context = contexts[identity]
        system, hw, build = context["platform"], context["hardware"], context["build"]
        lines.extend(["", f'{hw["cpu"]}, {hw["sockets"]} sockets, {hw["physical_cores"]} physical cores, '
                      f'{system["os"]} {system["architecture"]}. '
                      f'C compiler {build["c"]["family"]} {build["c"]["version"]}. '
                      f'[Environment {identity[:8]}](benchmarks/environments/{identity}.json)'])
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


def index(records, environments):
    featured = latest(records)
    require(featured, "a benchmark index needs an unprofiled study")
    lines = ["# Latest Benchmark Results", "",
             "CPU measurements for this unofficial fork of [OpenMX](https://www.openmx-square.org/). "
             "Each ratio divides the reference median by the candidate median for the same case. "
             "Peak RSS is per process, using the largest rank peak for MPI. "
             "A positive RSS change means more memory. A dash marks missing or inapplicable data.", "",
             chart(featured[0]), ""]
    for kind in ("upstream", "stable"):
        if not any(r["reference"] == kind for r in featured):
            label = REFERENCES[kind]
            lines.extend([f"**{label}.** No comparable fixed-suite result has been published for this reference. "
                          "Ratios from different experiments cannot be chained.", ""])
    for record in featured:
        lines.extend([comparison(record, environments), ""])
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
    lines.extend(["", "Regenerate this page and its chart with `python3 tools/openmx_report.py`.", ""])
    return "\n".join(lines)


def generate(check_only=False):
    records, environments = history()
    markdown = index(records, environments)
    path = ROOT/"BENCHMARKS.md"
    if check_only:
        require(path.read_text(encoding="utf-8") == markdown, "stale benchmark index")
    else:
        path.write_text(markdown, encoding="utf-8")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="check that generated files are current")
    try:
        generate(parser.parse_args().check)
    except (OSError, ValueError, KeyError, TypeError, IndexError) as exc:
        sys.exit("Cannot generate the benchmark index. Check the records and environment identifiers.")
