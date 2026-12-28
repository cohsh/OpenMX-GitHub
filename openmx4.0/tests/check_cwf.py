"""Compare molecular-orbital guides for spin-balanced diamond."""

import argparse
import json
from pathlib import Path

from check_consistency import ROOT, invoke
from openmx_cli import number, require
from openmx_input import OpenMXInput, prepare_case
from openmx_results import compare, has_energy, max_delta, read_run


def populations(folder):
    rows = []
    for line in (folder / "cdia.CWF_MOs_info").read_text().splitlines():
        if line.strip() and not line.startswith("#"):
            index, energy, population = line.split()
            require(int(index) == len(rows)+1, "unexpected orbital order")
            rows.append([number(population)])
    # Two C atoms, each with two s, two p and one d radial functions.
    require(len(rows) == 26, "incomplete molecular-orbital population table")
    require(max(abs(value) for value, in rows) > 1e-4, "empty guide density")
    return rows


def check(root, names):
    paths = [root / name for name in names]
    runs = [read_run(p) for p in paths]
    require(all(abs(r["spin_moment_muB"]) <= 1e-8 for r in runs), "magnetized solution")
    result = compare(*runs, dict(energy_hartree=1e-8, force_ha_bohr=1e-8, spin_moment_muB=1e-8))
    require(result["status"] == "passed", "different electronic solutions")
    delta = max_delta(*(populations(p) for p in paths))
    require(delta <= 1e-7, "spin-dependent molecular-orbital populations")
    return dict(result, max_population_difference=delta)


def run(root, exe, data, threads):
    source = ROOT / "work" / "Cdia.dat"
    template = OpenMXInput(source.read_text()).derive({
        "scf.XcType": "LSDA-CA", "scf.Generation.Kpoint": "GCenter", "scf.Kgrid": "1 1 3",
        "scf.Ngrid": "16 16 16", "Band.dispersion": "off", "Dos.fileout": "off",
        "CWF.Calc": "on", "CWF.Guiding.Orbitals": "MO", "CWF.window.function": "Poly",
        "CWF.disentangling.Erange": "-1000 -100 100 1000"})
    groups = "\n<CWF.MO.Grouped.Atoms\n1 1\n2 1\nCWF.MO.Grouped.Atoms>\n"
    atomic = "\n<CWF.Guiding.AOs\nC 1s 1 2s 0 1p 1 2p 0 1d 0\nCWF.Guiding.AOs>\n"
    selection = "\n<CWF.MO.Selection\n1 4\nCWF.MO.Selection>\n"
    require(threads > 0, "expected a positive thread count")
    root.mkdir(mode=0o700)
    for name, spin, atoms, count, error in (
            ("ao-flag", "off", atomic.replace("1s 1", "1s 2"), None, "flags must be zero or one"),
            ("ao-empty", "off", atomic.replace(" 1 ", " 0 "), None, "at least one orbital"),
            ("ao-missing", "off", "", None, "Missing CWF.Guiding.AOs"),
            ("ao", "off", atomic, None, None),
            ("cluster-off", "off", groups, 4, None), ("cluster-on", "on", groups, 4, None),
            ("optimized", "on", groups, 4, "CWF.Calc requires orbitalOpt.Method Off"),
            ("missing", "on", "", 4, "Missing CWF.MO.Grouped.Atoms"),
            ("high", "on", groups.replace("1 1", "1 3"), 4, "Invalid atom or group"),
            ("zero", "on", groups.replace("1 1", "1 0"), 4, "Invalid atom or group"),
            ("gap", "on", groups.replace("1 1", "1 2").replace("2 1", "2 2"), 4, "consecutive"),
            ("excess", "on", groups, 27, "available orbital space"),
            ("empty", "on", groups, 0, "at least one orbital"),
            ("negative", "on", groups, -1, "Invalid group or orbital count"),
            ("invalid", "on", groups, "invalid", "Invalid group or orbital count"),
            ("nonspin", "off", groups, 4, None), ("cwf", "on", groups, 4, None)):
        folder = root / name
        folder.mkdir(mode=0o700)
        doc = template.derive({"scf.SpinPolarization": spin})
        if count is None:
            doc = doc.derive({"CWF.Guiding.Orbitals": "AO"})
        if name.startswith("cluster-"):
            doc = doc.derive({"scf.EigenvalueSolver": "Cluster", "scf.Kgrid": "1 1 1"})
        if name == "optimized":
            doc = doc.derive({"orbitalOpt.Method": "Atoms", "scf.Mixing.Type": "Simple"},
                             bases={"C": "C5.0-s2>1p2>1d1>1"})
        text = prepare_case(doc, source, folder, data).text
        guides = atoms if count is None else atoms+selection.replace("1 4", f"1 {count}")
        (folder / "input.dat").write_text(text+guides)
        invoke(folder, exe.resolve(strict=True), ["input.dat", "-nt", str(threads)], error)
    require(has_energy(read_run(root/"ao")), "unconverged AO calculation")
    return dict(cluster=check(root, ("cluster-off", "cluster-on")), band=check(root, ("nonspin", "cwf")))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=Path)
    parser.add_argument("--exe", type=Path, required=True)
    parser.add_argument("--data", type=Path, default=ROOT / "DFT_DATA19")
    parser.add_argument("--threads", type=int, default=1)
    args = parser.parse_args()
    print(json.dumps(run(args.directory, args.exe, args.data, args.threads), allow_nan=False))
