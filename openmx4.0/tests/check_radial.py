"""Cross-read the five radial transform tables with a second CPU build."""

import argparse
import json
from pathlib import Path

from check_consistency import ROOT, invoke
from openmx_catalog import case_definition, definition
from openmx_cli import file_digest, require
from openmx_input import OpenMXInput, prepare_case
from openmx_results import check_state, compare, read_run


def check(args):
    require(args.threads > 0, "expected a positive thread count")
    current = args.exe.resolve(strict=True)
    previous = args.baseline.resolve(strict=True)
    require(file_digest(current) != file_digest(previous), "use two different builds")
    spec = definition("v1")
    case, raw = case_definition(spec, "gaas-soc", args.data)
    template = ROOT / "work" / spec["cases"]["gaas-soc"]["template"]
    doc = OpenMXInput(raw.decode())
    name = doc.check()["system"]
    args.directory.mkdir(mode=0o700)
    suffixes = ("ftpao", "ftnlp", "ftPEvna", "ftCvna", "ftProPAO")

    def run(label, exe, tables=None, mode="off", invalid=None):
        folder = args.directory / label
        folder.mkdir(mode=0o700)
        restart = folder / (name + "_rst")
        paths = {s: restart / (name + "." + s) for s in suffixes}
        # Supply only the radial tables. Reusing a density matrix would
        # change the starting state of the SCF comparison.
        if tables is not None:
            restart.mkdir(mode=0o700)
            for s, path in paths.items():
                path.write_bytes(tables[s])
        case_input = prepare_case(doc, template, folder, args.data)
        settings = {"scf.restart": mode}
        if invalid:
            settings[invalid[0]] = invalid[1]
        (folder / "input.dat").write_text(case_input.derive(settings).text)
        invoke(folder, exe, ["input.dat", "-nt", str(args.threads)],
               error=invalid[0] if invalid else None)
        if invalid:
            print(json.dumps(dict(test=label, status="passed")), flush=True)
            return
        result = read_run(folder / "run.std")
        check_state(result, case["state"])
        require(result["mpi_ranks"] == 1 and result["omp_threads"] == args.threads,
                "unexpected execution layout")
        values = {s: path.read_bytes() for s, path in paths.items()}
        require(all(values.values()), "empty transform table")
        return result, values

    for key, value in (("NumGridK", "2"), ("NumGridR", "0"), ("EnergyCutoff", "-1")):
        run("invalid-" + key, current, invalid=("1DFFT." + key, value))

    reference, old = run("baseline", previous)
    fresh, new = run("candidate", current)
    require(all(len(old[s]) == len(new[s]) for s in suffixes), "restart layout changed")
    for s in ("ftpao", "ftnlp"):
        # Default uniform grid in this fixed case has 900 points and two
        # padding slots in each native double record.
        stride = 902 * 8
        require(len(new[s]) % stride == 0 and
                all(new[s][end-16:end] == bytes(16) for end in range(stride, len(new[s])+1, stride)),
                "unexpected uniform grid padding")

    def verify(label, result):
        delta = compare(reference, result, case["tolerances"])
        print(json.dumps(dict(test=label, **delta), allow_nan=False), flush=True)
        require(delta["status"] == "passed", "radial transform comparison failed")

    verify("candidate", fresh)
    for label, exe, seed in (("read-old", current, old), ("read-new", previous, new)):
        result, saved = run(label, exe, seed, "on")
        verify(label, result)
        require(saved == seed, "a complete restart was replaced")

    damaged = dict(old, ftnlp=old["ftnlp"][:-1])
    result, saved = run("short", current, damaged, "on")
    verify("short", result)
    require(saved == dict(old, ftnlp=new["ftnlp"]), "expected only the truncated table to be rebuilt")
    result, saved = run("disabled", current, damaged, "alloff")
    verify("disabled", result)
    require(saved == damaged, "disabled restart modified a table")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=Path)
    parser.add_argument("--exe", type=Path, required=True)
    parser.add_argument("--baseline", type=Path, required=True)
    parser.add_argument("--data", type=Path, default=ROOT / "DFT_DATA19")
    parser.add_argument("--threads", type=int, default=1)
    check(parser.parse_args())
