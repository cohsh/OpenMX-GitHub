"""Extract and compare final observables from isolated OpenMX calculations."""

import argparse
import json
import math
import re
import sys
from pathlib import Path

from openmx_cli import actions, digest, finite, json_main, number, require
from openmx_scf import FINISH, summarize
from openmx_schema import SHA, TIMING, check, check_observed
from openmx_profile import check_stage_times, read_profile


def vector(row):
    fields = row.split()
    require(len(fields) == 3, "expected a three-component vector")
    return list(map(number, fields))


def forces(lines):
    count = int(next(lines, ""))
    require(count > 0, "empty force block")
    species, positions, values = [], [], []
    for index in range(1, count + 1):
        fields = next(lines, "").split()
        require(len(fields) == 8 and int(fields[0]) == index, "invalid atom in force block")
        species.append(fields[1])
        positions.append(list(map(number, fields[2:5])))
        values.append(list(map(number, fields[5:])))
    require(next(lines, "").strip() == "coordinates.forces>", "incomplete force block")
    return dict(species=species, positions_angstrom=positions, forces_ha_bohr=values)


def timing(row):
    name, _, tail = row.partition("=")
    fields = tail.split()
    require(len(fields) == 4, "invalid timing row")
    low, high = number(fields[1]), number(fields[3])
    # The remainder reported as Others can include negative rounding errors.
    require(low <= high, "inverted rank timing range")
    return name.strip(), dict(min_rank=int(fields[0]), min_seconds=low,
                              max_rank=int(fields[2]), max_seconds=high)


def atomic_moments(lines, noncollinear):
    """Return ordered Mulliken spin vectors in Bohr magnetons."""
    labels, vectors = [], []
    for line in lines:
        row = line.split()
        if not row or line.lstrip().startswith("Sum of MulP:"):
            break
        require(len(row) == (8 if noncollinear else 6) and int(row[0]) == len(labels)+1,
                "invalid Mulliken atom order")
        spin = number(row[5])
        if noncollinear:
            theta, phi = (math.radians(number(x)) for x in row[6:])
            radial = spin*math.sin(theta)
            vector = [radial*math.cos(phi), radial*math.sin(phi), spin*math.cos(theta)]
        else:
            vector = [0.0, 0.0, spin]
        labels.append(row[1])
        vectors.append(vector)
    require(vectors, "empty Mulliken atom table")
    return labels, vectors


def atomic_core_hartree(lines):
    """Read the combined core and atomic Hartree energy in the merged atom table."""
    header = next((line.split() for line in lines if line.strip()), [])
    require(len(header) in (6, 11) and header[0] == "Utot" and header[-2:] == ["Ucore+UH0", "Uvdw"],
            "unexpected atomic energy columns")
    labels, values = [], []
    for line in lines:
        fields = line.split()
        if not fields:
            break
        require(len(fields) == len(header)+2 and int(fields[0]) == len(labels)+1,
                "invalid atomic energy row")
        labels.append(fields[1])
        values.append([number(fields[-2])])
    require(values, "empty atomic energy table")
    return labels, values


def read_output(path, expected_input=None):
    """Read a merged .out file. The SCF outcome requires separate stdout."""
    report = dict(energy_hartree=None, grid=None, forces_ha_bohr=None, species=None,
                  positions_angstrom=None, cell_bohr=None, stress_ha_bohr3=None, elapsed_seconds=None,
                  mpi_ranks=None, omp_threads=None, stages={})
    energy_species = None
    in_table = mulliken = False
    copied_input = False
    if expected_input is not None:
        require(expected_input.strip(), "empty input.dat")
    with Path(path).open(encoding="utf-8") as lines:
        for line in lines:
            row = line.strip()
            if not row:
                continue
            if copied_input:
                require(row.startswith(("***", "Num.Grid1.", "Required cutoff energy")),
                        "unexpected data after embedded input.dat")
                copied_input = False
            if row == "<OpenMX.Profile":
                require("profile" not in report, "multiple profile blocks")
                report["profile"] = read_profile(lines, report["mpi_ranks"])
            elif row.startswith("using ") and "MPI processes and" in row:
                require(report["mpi_ranks"] is None, "multiple calculations in one output")
                match = re.fullmatch(r"using (\d+) MPI processes and (\d+) OpenMP threads\.", row)
                require(match, "invalid parallel layout")
                report["mpi_ranks"], report["omp_threads"] = map(int, match.groups())
                require(report["mpi_ranks"] and report["omp_threads"], "empty parallel layout")
                if expected_input is not None:
                    copied_input = True
                    # Merge_LogFile.c writes the date and two separators before the exact input.
                    for _ in range(6):
                        next(lines, "")
                    for original in expected_input.splitlines(keepends=True):
                        require(next(lines, "").rstrip("\n") == original.rstrip("\n"), "output does not match input.dat")
            elif row.startswith("Num.Grid1."):
                dims = []
                for index, item in enumerate((row, next(lines, ""), next(lines, "")), 1):
                    fields = item.split()
                    require(len(fields) == 2 and fields[0] == f"Num.Grid{index}.", "invalid grid")
                    dims.append(int(fields[1]))
                require(min(dims) > 0, "invalid grid dimensions")
                report.update(grid=dims, cell_bohr=None)
            elif row.startswith("gtv_a "):
                require(report["grid"], "missing grid dimensions")
                cell = []
                for axis, item, n in zip("abc", (row, next(lines, ""), next(lines, "")), report["grid"]):
                    label, _, tail = item.partition("=")
                    require(label.strip() == "gtv_" + axis, "incomplete grid cell")
                    cell.append([finite(x * n) for x in vector(tail.replace(",", " "))])
                report["cell_bohr"] = cell
            elif row == "Decomposed.energies.(Hartree).with.respect.to.atom":
                require(energy_species is None, "duplicate atomic energy table")
                energy_species, report["atomic_ucore_uh0_hartree"] = atomic_core_hartree(lines)
            elif row.startswith("Utot."):
                report["energy_hartree"] = number(row[5:].strip())
            elif row == "Mulliken populations":
                mulliken = True
            elif mulliken is True and row.startswith("Total spin moment (muB)"):
                mulliken = "atoms"
                tokens = row.split()
                require(len(tokens) >= 5, "missing spin moment")
                report["spin_moment_muB"] = number(tokens[4])
                report.pop("atomic_moments_muB", None)
                report.pop("moment_species", None)
            elif mulliken == "atoms" and row.split() in (["Up", "spin", "Down", "spin", "Sum", "Diff"],
                                                        ["Up", "Down", "Sum", "Diff", "theta", "phi"]):
                labels, moments = atomic_moments(lines, "theta" in row)
                report.update(moment_species=labels, atomic_moments_muB=moments)
                mulliken = False
            elif row.startswith("Chemical potential (Hartree)"):
                report["chemical_potential_hartree"] = number(row.split()[-1])
            elif row == "<coordinates.forces":
                report.update(forces(lines))
            elif row.startswith("Elapsed.Time."):
                report["elapsed_seconds"] = number(row.split()[-1])
                require(report["elapsed_seconds"] >= 0, "negative elapsed time")
                in_table = True
            elif in_table and "=" in row:
                name, entry = timing(row)
                require(name not in report["stages"], "duplicate timing row")
                report["stages"][name] = entry
                if name == "Others":
                    in_table = False
    if energy_species is not None:
        require(energy_species == report["species"], "atomic energy and force rows differ")
    require(expected_input is None or report["mpi_ranks"], "missing OpenMX header")
    if "profile" in report:
        check_stage_times(report["profile"], report["stages"])
        precise = report["stages"]["Total Computational Time"]["max_seconds"]
        require(report["elapsed_seconds"] is not None and
                abs(report["elapsed_seconds"] - precise) <= 0.000501,
                "elapsed time and profile disagree")
        report["elapsed_seconds"] = precise
    return report


def with_stress(lines, report):
    for line in lines:
        if line.strip() == "The geometry optimization was achieved.":
            report["geometry_converged"] = True
        elif line.strip() == "Stress tensor (Hartree/bohr^3)":
            require(next(lines, "").strip().startswith("***"), "missing stress header")
            require(not next(lines, "").strip(), "unexpected stress format")
            report["stress_ha_bohr3"] = [vector(next(lines, "")) for _ in range(3)]
        else:
            yield line


def unique(folder, pattern):
    options = list(folder.glob(pattern))
    require(len(options) == 1, f"expected one {pattern} file in the run directory")
    return options[0]


def read_history(result, lines):
    scf = summarize(with_stress(lines, result))
    result.update(status=scf["status"], finished=scf["finished"],
                  scf_samples=[s["samples"] for s in scf["steps"]])
    energy = scf["last_energy_hartree"]
    if energy is not None:
        require(result["energy_hartree"] == energy, "stdout and merged energies disagree")


def read_run(path):
    path = Path(path)
    if path.suffix == ".out" and path.is_file():
        return dict(read_output(path), status="unknown", finished=None, scf_samples=None,
                    wall_seconds=None, peak_rss_kib=None)
    stdout = unique(path, "*.std") if path.is_dir() else path
    folder = stdout.parent
    original = folder / "input.dat"
    expected = original.read_text(encoding="utf-8") if original.exists() else None
    result = read_output(unique(folder, "*.out"), expected)
    result.update(wall_seconds=None, peak_rss_kib=None)
    if expected is not None:
        result["input_sha256"] = digest(expected.encode("utf-8"))
    with stdout.open(encoding="utf-8") as lines:
        read_history(result, lines)
    metrics = folder / "metrics.json"
    if metrics.exists():
        meta = json.loads(metrics.read_text(encoding="utf-8"))
        require(isinstance(meta, dict) and meta.get("returncode") == 0, "unsuccessful measurement")
        if "cuda_backends" in meta:
            from openmx_performance import CUDA_BACKENDS, confirmed_cuda, gpu_dgemm
            enabled = meta["cuda_backends"]
            dispatch = enabled == ["nvblas"]
            require(dispatch or (isinstance(enabled, list) and enabled and
                    enabled == [name for name in CUDA_BACKENDS if name in enabled] and
                    confirmed_cuda(stdout, enabled)), "unconfirmed CUDA backend selection")
            if dispatch or "nvblas_gpu_dgemm" in meta:
                count = meta.get("nvblas_gpu_dgemm")
                require(type(count) is int and count == gpu_dgemm(folder) and (count or not dispatch),
                        "missing or inconsistent GPU DGEMM evidence")
                result["nvblas_gpu_dgemm"] = count
            result["cuda_backends"] = enabled
        scope = meta.get("rss_scope", "direct_process")
        if scope == "max_rank_process":
            from openmx_performance import rank_peaks
            require(result["mpi_ranks"] and result["mpi_ranks"] > 1, "expected multiple MPI ranks")
            peaks = rank_peaks(folder, result["mpi_ranks"])
            require(meta.get("rank_peak_rss_kib") == peaks and max(peaks) == meta.get("peak_rss_kib"),
                    "inconsistent rank memory records")
        else:
            require(scope == "direct_process", "incompatible peak RSS measurement scope")
        result["rss_scope"] = scope
        if "environment_id" in meta:
            result["environment_id"] = check(meta["environment_id"], SHA)
            if "timing" in meta:
                result["timing"] = check(meta["timing"], TIMING)
            sample = check_observed(meta.get("observed"))
            require(sample["ranks"] == result["mpi_ranks"] and sample["threads"] == result["omp_threads"],
                    "observed parallel layout mismatch")
            result["observed"] = sample
            if sample["gpu_count"] and "cuda_backends" not in result:
                result["cuda_backends"] = "unknown"
        if "cuda_backends" in meta:
            require(result.get("observed", {}).get("gpu_count") == 1,
                    "missing device observation for CUDA measurement")
        wall, rss = meta.get("wall_seconds"), meta.get("peak_rss_kib")
        require(type(wall) in (float, int) and finite(wall) > 0
                and type(rss) is int and rss > 0, "invalid wall time or peak RSS")
        for key in ("mpi_ranks", "omp_threads"):
            require(key not in meta or meta[key] == result[key], "measurement layout mismatch")
        if "executable_sha256" in meta:
            identity = meta["executable_sha256"]
            require(isinstance(identity, str) and re.fullmatch("[0-9a-f]{64}", identity),
                    "invalid executable checksum")
            result["executable_sha256"] = identity
        result.update(wall_seconds=wall, peak_rss_kib=rss)
    return result


def has_energy(record):
    """Require explicit electronic convergence and a final total energy."""
    return (record["finished"] and record["status"] == "converged"
            and record["energy_hartree"] is not None)


def check_state(row, state):
    """Require the intended physical branch in each independently converged run."""
    require(has_energy(row) and row["elapsed_seconds"] and row["stages"].get("DFT"),
            "missing final energy or DFT timing")
    require(row["scf_samples"] and all(n > 0 for n in row["scf_samples"]),
            "missing SCF samples")
    expected = state["species"]
    require(row["species"] == expected and row.get("moment_species") == expected,
            "different ordered atoms or incomplete magnetic state")
    require(row["grid"] and (not state.get("grid") or row["grid"] == state["grid"]),
            "unexpected FFT grid")
    spin = row.get("spin_moment_muB")
    require(spin is not None and state["spin_min"] <= spin <= state["spin_max"],
            "outside the target spin branch")
    if "opposite_sites" in state:
        first, second, minimum = state["opposite_sites"]
        moments = row.get("atomic_moments_muB") or []
        require(1 <= first <= len(moments) and 1 <= second <= len(moments)
                and moments[first-1][2] >= minimum and moments[second-1][2] <= -minimum,
                "outside the target antiferromagnetic branch")
    if state.get("geometry"):
        require(row.get("geometry_converged") and row["forces_ha_bohr"],
                "geometry optimization did not converge")
        peak = max(math.sqrt(sum(x*x for x in f)) for f in row["forces_ha_bohr"])
        require(peak <= state["geometry"], "residual force exceeds the optimization criterion")
    else:
        require(len(row["scf_samples"]) == 1, "expected one electronic ground state")


def max_delta(left, right):
    if (not left or not right or len(left) != len(right)
            or any(not a or len(a) != len(b) for a, b in zip(left, right))):
        return None
    return max(finite(abs(a - b)) for row, other in zip(left, right) for a, b in zip(row, other))


def same_structure(a, b, position_tol=0.0):
    """Compare the ordered final atoms and cell to their printed precision."""
    distance = max_delta(a.get("positions_angstrom"), b.get("positions_angstrom"))
    if not a.get("species") or a["species"] != b.get("species") or distance is None or distance > position_tol:
        return False
    if not a.get("cell_bohr") and not b.get("cell_bohr"):
        return True
    if not a.get("grid") or not b.get("grid"):
        return False
    delta = max_delta(a.get("cell_bohr"), b.get("cell_bohr"))
    # The printed grid vectors are rounded to twelve places before scaling.
    return delta is not None and delta <= max(a["grid"] + b["grid"]) * 1.01e-12


def differences(a, b):
    result = {}
    for key in ("energy_hartree", "spin_moment_muB", "chemical_potential_hartree"):
        result[key] = (finite(abs(a[key] - b[key]))
                       if a.get(key) is not None and b.get(key) is not None else None)
    result["force_ha_bohr"] = max_delta(a["forces_ha_bohr"], b["forces_ha_bohr"])
    result["stress_ha_bohr3"] = max_delta(a["stress_ha_bohr3"], b["stress_ha_bohr3"])
    result["position_angstrom"] = max_delta(a.get("positions_angstrom"), b.get("positions_angstrom"))
    result["atomic_moment_muB"] = max_delta(a.get("atomic_moments_muB"), b.get("atomic_moments_muB"))
    return result


def validate_tolerances(limits):
    require(any(value is not None for value in limits.values()), "specify an absolute tolerance")
    for value in limits.values():
        if value is not None:
            require(type(value) in (int, float) and finite(value) >= 0, "invalid tolerance")
    return limits


def compare(a, b, tolerances):
    validate_tolerances(tolerances)
    require(has_energy(a) and has_energy(b), "both runs need converged SCF histories and energies")
    require(same_structure(a, b, tolerances.get("position_angstrom") or 0), "structures differ or are missing")
    require(a["grid"] and a["grid"] == b["grid"], "different or missing grids")
    delta = differences(a, b)
    key = "atomic_ucore_uh0_hartree"
    if key in tolerances:
        delta[key] = max_delta(a.get(key), b.get(key))
    checks = {}
    for key, tol in tolerances.items():
        if tol is not None:
            require(delta[key] is not None, f"missing {key}")
            checks[key] = delta[key] <= tol
    return dict(status="passed" if all(checks.values()) else "failed",
                absolute_differences=delta, checks=checks, grid=a["grid"],
                scf_samples=[r["scf_samples"] for r in (a, b)])


def consistency(directory, tolerance=None):
    """Read one finite-difference record and check all SCF outcomes in order."""
    if tolerance is not None:
        validate_tolerances(dict(component=tolerance))
    path = unique(directory, "*test.result")
    require(path.name in ("forcetest.result", "stresstest.result"), "expected a derivative test")
    stress = path.name == "stresstest.result"
    rows = [line.strip() for line in path.read_text(encoding="utf-8").splitlines() if line.strip()]
    indices = [i for i, row in enumerate(rows) if row.startswith("flag=")]
    require(len(indices) == 1 and indices[0] > 0, "expected exactly one derivative record")
    start = indices[0]
    flag = rows[start][5:].strip()
    require(re.fullmatch("[0-8]", flag), "invalid derivative flag")
    lines = iter(rows[start+1:])
    require(next(lines, "").startswith("Numerical stress tensor" if stress else "Numerical force"),
            "wrong derivative header")
    label, _, raw = next(lines, "").partition("=")
    require(label.strip() == ("dep" if stress else "ds"), "missing difference step")
    step = number(raw)
    require(step > 0, "nonpositive difference step")
    if stress:
        require(next(lines, "") == "Stress tensor", "missing strain derivative tensor")
    else:
        require(next(lines, "") == "Forces (Hartree/Bohr) on atom 1"
                and next(lines, "").split() == list("xyz"), "wrong force units, atom or axes")

    def read_values(name):
        row = next(lines, "")
        if stress:
            require(row == name, "missing stress matrix")
            return [vector(next(lines, "")) for _ in range(3)]
        require(row.startswith(name + " "), "missing force vector")
        return [vector(row[len(name):])]

    field = "stress" if stress else "force"
    analytic = read_values("Analytic " + field)
    numerical = read_values("Numerical " + field)
    delta = read_values("Diff" if stress else "diff")
    require(next(lines, None) is None, "unexpected trailing derivative data")
    for a, b, diff in zip(analytic, numerical, delta):
        for x, y, z in zip(a, b, diff):
            # Three independently rounded fields with twelve decimal places.
            error = 1.5e-12 + 4*sys.float_info.epsilon*max(1, abs(x), abs(y), abs(z))
            require(abs(finite(x-y)-z) <= error, "inconsistent derivative difference")

    with unique(directory, "*.std").open(encoding="utf-8") as stream:
        scf = summarize(stream, diagnose=True)
    history = scf["steps"]
    sequence = [s["md"] for s in history]
    expected = [1] + [2, 3]*(9 if stress else 3)
    # Older force drivers recompute the reference geometry for each axis.
    require(sequence == expected or (not stress and sequence == [1, 2, 3]*3),
            "missing, extra or reordered derivative samples")
    require(not scf.get("pending") and not scf.get("unreported_steps")
            and all(s["converged"] for s in history), "unconfirmed electronic convergence")
    largest = max(abs(v) for row in delta for v in row)
    status = "checked" if tolerance is None else "passed" if largest <= tolerance else "failed"
    return dict(status=status, observable="strain_derivative_ha" if stress else "atom_1_force_ha_bohr",
                flag=int(flag), step=step, step_unit="strain" if stress else "Bohr",
                scf_samples=[s["samples"] for s in history], analytic=analytic, numerical=numerical,
                difference=delta, max_abs_difference=largest, tolerance=tolerance)


def replay_sample(lines, observation):
    """Consume exactly one complete case from the host rank's output."""
    for line in lines:
        row = line.strip()
        if row.startswith("Force replay "):
            match = re.fullmatch(r"Force replay (.+) reverse=([01]) max_delta=(\S+) base=(\S+) candidate=(\S+)", row)
            require(match and not observation, "invalid or duplicate replay record")
            delta, baseline, candidate = map(number, match.groups()[2:])
            require(min(delta, baseline, candidate) >= 0, "negative replay result")
            observation.update(system=match.group(1), candidate_first=bool(int(match.group(2))),
                               max_delta_ha_bohr=delta, baseline_seconds=baseline,
                               candidate_seconds=candidate)
        yield line
        if row == FINISH:
            return


def replay(stdout, tolerance):
    """Associate each force comparison with its input, SCF history and final energy."""
    from openmx_input import OpenMXInput

    validate_tolerances(dict(force_ha_bohr=tolerance))
    directory = stdout.parent / "input_example"
    sources = sorted(directory.glob("*.dat"), key=lambda p: p.name.encode("utf-8"))
    outputs = {path.stem: path for path in directory.glob("*.out")}
    require(sources and len(sources) == len(outputs), "expected matching inputs and outputs")
    cases = []
    with stdout.open(encoding="utf-8") as lines:
        for index, source in enumerate(sources):
            text = source.read_text(encoding="utf-8")
            system = OpenMXInput(text).value("System.Name", "default")
            require(system in outputs, "missing output or repeated system name")
            row = {}
            run = read_output(outputs.pop(system), text)
            read_history(run, replay_sample(lines, row))
            require(has_energy(run) and run["forces_ha_bohr"] and len(run["scf_samples"]) == 1,
                    "expected a converged single point with final forces")
            require(row.get("system") == system and row["candidate_first"] == bool(index%2),
                    "missing or misordered force replay record")
            row.update(scf_samples=run["scf_samples"][0], energy_hartree=run["energy_hartree"],
                       mpi_ranks=run["mpi_ranks"], omp_threads=run["omp_threads"],
                       passed=row["max_delta_ha_bohr"] <= tolerance)
            cases.append(row)
        require([line.strip() for line in lines if line.strip()] ==
                ["Generated out files are stored in the directory 'input_example'."],
                "unexpected trailing output or incomplete test suite")
    largest = max(row["max_delta_ha_bohr"] for row in cases)
    return dict(status="passed" if largest <= tolerance else "failed",
                max_delta_ha_bohr=largest, tolerance_ha_bohr=tolerance, cases=cases)


def add_tolerances(check):
    check.add_argument("--energy-tol", type=float, required=True, help="total energy in Ha")
    check.add_argument("--force-tol", type=float, help="force component in Ha/Bohr")
    check.add_argument("--stress-tol", type=float, help="stress component in Ha/Bohr^3")
    check.add_argument("--spin-tol", type=float, help="total spin moment in Bohr magnetons")


def tolerances(args):
    limits = dict(energy_hartree=args.energy_tol, force_ha_bohr=args.force_tol,
                  stress_ha_bohr3=args.stress_tol, spin_moment_muB=args.spin_tol)
    return validate_tolerances(limits)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    commands = actions(parser)
    commands.add_parser("show").add_argument("run", type=Path,
        help="run directory, standard output or a merged .out without convergence evidence")
    check = commands.add_parser("compare")
    check.add_argument("reference", type=Path)
    check.add_argument("candidate", type=Path)
    add_tolerances(check)
    check.add_argument("--ucore-uh0-tol", type=float,
                       help="absolute tolerance in Ha per atom for the printed Ucore+UH0 column")
    derivative = commands.add_parser("consistency", help="check a single force or stress diagnostic")
    derivative.add_argument("directory", type=Path)
    derivative.add_argument("--tol", type=float, help="absolute limit in Ha/Bohr (force) or Ha (strain derivative)")
    replay_check = commands.add_parser("replay", help="check a force replay suite")
    replay_check.add_argument("stdout", type=Path, help="host rank stdout next to input_example")
    replay_check.add_argument("--force-tol", required=True, type=float, help="absolute limit in Ha/Bohr")
    args = parser.parse_args()
    if args.action == "show":
        result = read_run(args.run)
        ok = has_energy(result)
    elif args.action == "replay":
        result = replay(args.stdout, args.force_tol)
        ok = result["status"] == "passed"
    elif args.action == "consistency":
        result = consistency(args.directory, args.tol)
        ok = result["status"] != "failed"
    else:
        limits = tolerances(args)
        if args.ucore_uh0_tol is not None:
            limits["atomic_ucore_uh0_hartree"] = args.ucore_uh0_tol
        result = compare(read_run(args.reference), read_run(args.candidate), limits)
        ok = result["status"] == "passed"
    return result, int(not ok)


if __name__ == "__main__":
    sys.exit(json_main(main))
