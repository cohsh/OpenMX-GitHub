"""Check the Krylov spin restriction independently of the XC functional."""

from check_consistency import ROOT, check_arguments, invoke
from openmx_cli import require
from openmx_input import OpenMXInput, prepare_case
from openmx_results import compare, read_run


def check(directory, exe, data, threads):
    directory.mkdir(mode=0o700)
    source = ROOT / "work" / "ml_example" / "DIA8_Krylov.dat"
    diamond = OpenMXInput.read(source).derive({
        "scf.XcType": "LSDA-PW", "MD.Type": "nomd", "scf.maxIter": "60"})
    for spin in ("off", "on"):
        folder = directory / spin
        folder.mkdir(mode=0o700)
        case = diamond.derive({"scf.SpinPolarization": spin})
        (folder / "input.dat").write_text(prepare_case(case, source, folder, data).text)
        invoke(folder, exe, ["input.dat", "-nt", str(threads)])

    # Spin-balanced diamond has the same solution in both representations.
    result = compare(read_run(directory/"off"), read_run(directory/"on"),
                     dict(energy_hartree=1e-8, force_ha_bohr=1e-7, spin_moment_muB=1e-7))
    require(result["status"] == "passed", str(result))

    source = ROOT / "work" / "force_example" / "CH_NC.dat"
    folder = directory / "nc"
    folder.mkdir(mode=0o700)
    spinor = OpenMXInput.read(source).derive({"scf.EigenvalueSolver": "Krylov"})
    (folder / "input.dat").write_text(prepare_case(spinor, source, folder, data).text)
    invoke(folder, exe, ["input.dat"], error="Krylov solver requires")


if __name__ == "__main__":
    args = check_arguments(__doc__)
    check(args.directory, args.exe.resolve(strict=True), args.data, args.threads)
