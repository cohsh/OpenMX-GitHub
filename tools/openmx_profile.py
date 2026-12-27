"""Read and summarize the optional per-rank profile in an OpenMX output."""

import math
import re

from openmx_cli import finite, number, require

TOTALS = ("Total Computational Time", "DFT")


def counter(text):
    # Preserve large byte and call counts exactly, including values above 2^53.
    require(re.fullmatch(r"[0-9]+", text), "invalid profile counter")
    return int(text)


def read_profile(lines, mpi_ranks):
    """Consume the block after the opening marker, leaving later output unread."""
    require(type(mpi_ranks) is int and mpi_ranks > 0, "missing profile rank count")
    lines = iter(lines)
    header = next(lines, "").split()
    sizes = None
    if header[:2] == ["version", "2"] and len(header) == 5:
        sizes = tuple(map(counter, header[2:]))
    else:
        require(header == ["version", "1"], "unsupported profile version")
    ranks = []
    categories = {"stage": "stages", "kernel": "kernels", "rss": "rss_kib"}
    for line in lines:
        row = line.strip()
        if row == "OpenMX.Profile>":
            break
        fields = row.split(None, 1)
        require(len(fields) == 2, "invalid profile row")
        kind, data = fields
        if kind == "rank":
            require(counter(data) == len(ranks) < mpi_ranks, "unexpected profile rank")
            ranks.append({key: {} for key in categories.values()})
            continue

        require(ranks, "profile data before first rank")
        rank = ranks[-1]
        if kind == "cache_bytes":
            require(kind not in rank, "duplicate profile cache size")
            rank[kind] = counter(data)
            continue

        require(kind in categories, "unknown profile field")
        table = rank[categories[kind]]
        fields = data.split(None, 2 if kind == "kernel" else 1)
        require(len(fields) == (3 if kind == "kernel" else 2), "missing profile value or name")
        name = fields[-1]
        require(name not in table, "duplicate profile entry")
        if kind == "rss":
            table[name] = None if fields[0] == "-1" else counter(fields[0])
        else:
            seconds = number(fields[-2])
            # Others is the remainder of a timing breakdown.
            require(seconds >= 0 or (kind == "stage" and name == "Others"),
                    "negative profile duration")
            table[name] = (dict(calls=counter(fields[0]), seconds=seconds)
                           if kind == "kernel" else seconds)
    else:
        raise ValueError("unterminated profile")

    require(len(ranks) == mpi_ranks, "missing profile rank")
    for rank in ranks:
        require("cache_bytes" in rank, "missing profile cache size")
        if sizes is not None:
            require(tuple(len(rank[key]) for key in categories.values()) == sizes,
                    "profile does not match the declared field counts")
        for key in categories.values():
            require(rank[key] and rank[key].keys() == ranks[0][key].keys(),
                    f"missing or inconsistent profile {key}")
    return dict(ranks=ranks)


def check_stage_times(profile, stages):
    """Check rank identities and rounding against the standard timing table."""
    ranks = profile["ranks"]
    require("Total Computational Time" in stages and "Others" in stages,
            "missing timing table for profile")
    for name, entry in stages.items():
        require(name in ranks[0]["stages"], "missing stage in profile")
        exact = rank_statistics([rank["stages"][name] for rank in ranks])
        for key in ("min", "max"):
            require(entry[key + "_rank"] == exact[key + "_rank"] and
                    abs(entry[key + "_seconds"] - exact[key + "_seconds"]) <= 0.000501,
                    "profile and timing table disagree")
        # Preserve the legacy table on disk and use unrounded times for comparisons.
        entry.update(exact)


def peak(values):
    """Return the first rank attaining the maximum of the available samples."""
    observed = [i for i, value in enumerate(values) if value is not None]
    if not observed:
        return None, None
    rank = max(observed, key=values.__getitem__)
    return rank, values[rank]


def rank_statistics(times):
    low = min(times)
    rank, high = peak(times)
    mean = finite(math.fsum(t/len(times) for t in times))
    return dict(max_rank=rank, max_seconds=high, min_rank=times.index(low),
                min_seconds=low, mean_seconds=mean)


def ranked(rows, top):
    keys = sorted(rows, key=lambda name: (-rows[name]["max_seconds"], name))
    return {key: rows[key] for key in keys[:top]}


def compact_profile(profile, top=None):
    """Summarize kernels across all ranks, including ranks with zero calls."""
    require(top is None or (type(top) is int and top > 0), "top must be a positive integer")
    ranks = profile["ranks"]
    require(ranks, "empty profile")
    kernels = {}
    for name in ranks[0]["kernels"]:
        entries = [rank["kernels"][name] for rank in ranks]
        times = [entry["seconds"] for entry in entries]
        calls = [entry["calls"] for entry in entries]
        kernels[name] = dict(rank_statistics(times), active_ranks=sum(n > 0 for n in calls),
                             min_calls=min(calls), max_calls=max(calls))
    stages = {name: rank_statistics([r["stages"][name] for r in ranks])
              for name in ranks[0]["stages"] if name not in TOTALS}

    rss = {}
    for name in ranks[0]["rss_kib"]:
        values = [rank["rss_kib"][name] for rank in ranks]
        rank, high = peak(values)
        rss[name] = dict(max_rank=rank, max_kib=high,
                         observed_ranks=sum(v is not None for v in values))
    rank, high = peak([r["cache_bytes"] for r in ranks])
    return dict(rank_count=len(ranks), kernels=ranked(kernels, top), stages=ranked(stages, top),
                rss_kib=rss, cache_bytes=dict(max_rank=rank, max_bytes=high))
