"""Exercise the OpenMX force and stress diagnostics on isolated H2 inputs."""

import argparse
import json
import os
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT.parent / "tools"))
from openmx_cli import require
from openmx_input import OpenMXInput, prepare_case
from openmx_results import consistency, max_delta


def check_arguments(description, *, baseline=None):
    parser = argparse.ArgumentParser(description=description)
    parser.add_argument("directory", type=Path)
    parser.add_argument("--exe", type=Path, required=True)
    if baseline is not None:
        parser.add_argument("--baseline", type=Path, required=baseline)
    parser.add_argument("--data", type=Path, default=ROOT / "DFT_DATA19")
    parser.add_argument("--threads", type=int, default=1)
    args = parser.parse_args()
    require(args.threads > 0, "expected a positive thread count")
    return args


def invoke(folder, exe, argv, error=None):
    with (folder / "run.std").open("xb") as log:
        run = subprocess.run([str(exe)] + argv, cwd=str(folder), stdout=log, stderr=log)
    if error is None:
        require(run.returncode == 0, f"diagnostic failed in {folder}")
    else:
        require(run.returncode != 0 and error in (folder / "run.std").read_text(),
                f"missing diagnostic for {folder}")


def example(folder, kind, data, iterations):
    subdir = kind + "_example"
    original = ROOT / "work" / subdir / "H2_GGA.dat"
    doc = OpenMXInput(original.read_text()).derive({"MD.Type": "nomd", "scf.maxIter": str(iterations)})
    case = prepare_case(doc, original, folder, data)
    target = Path(subdir) / "H2 sample.dat"
    (folder / subdir).mkdir(parents=True)
    (folder / target).write_text(case.text)
    return str(target)


def check(args):
    exe = args.exe.resolve(strict=True)
    require(not any(ch.isspace() for ch in str(exe)), "use a single-word executable path for the launcher")
    root = args.directory
    root.mkdir(mode=0o700)
    for kind in ("force", "stress"):
        switch = "-" + kind + "test"
        for suffix, argv, message in (
                ("bad-flag", ["input.dat", switch+"2", "9"], "Expected one consistency test"),
                ("bad-suite", [switch, "x"], "Invalid arguments"),
                ("empty", [switch, "0"], "No inputs")):
            folder = root / (kind+"-"+suffix)
            (folder / (kind+"_example")).mkdir(parents=True)
            invoke(folder, exe, argv, message)

        folder = root / kind
        example(folder, kind, args.data, 100)
        invoke(folder, exe, [switch, "0", f"{exe} -nt {args.threads}"])
        result = consistency(folder)
        require(result["flag"] == 0 and len(result["scf_samples"]) == (7 if kind == "force" else 19),
                "unexpected diagnostic work")
        if args.baseline:
            other = root / (kind+"-reference")
            source = example(other, kind, args.data, 100)
            invoke(other, args.baseline.resolve(strict=True), [source, switch+"2", "0", "-nt", str(args.threads)])
            ref = consistency(other)
            require(ref["flag"] == result["flag"] and ref["step"] == result["step"],
                    "different derivative settings")
            result["baseline_scf_samples"] = ref["scf_samples"]
            result["baseline_delta"] = {key: max_delta(ref[key], result[key])
                                        for key in ("analytic", "numerical")}
        print(json.dumps(result, allow_nan=False), flush=True)
        if args.baseline:
            require(result["baseline_delta"]["analytic"] <= 1e-9
                    and result["baseline_delta"]["numerical"] <= 1e-7,
                    "changed analytic or finite-difference derivative")

    failed = root / "unconverged"
    source = example(failed, "force", args.data, 1)
    invoke(failed, exe, [source, "-forcetest2", "0"], "Unconverged consistency calculation")
    require(not (failed / "forcetest.result").exists(), "unexpected force record")


if __name__ == "__main__":
    os.environ.setdefault("MKL_NUM_THREADS", "1")
    check(check_arguments(__doc__, baseline=False))
