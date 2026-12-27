"""Inspect an OpenMX CPU build configuration without running build tools."""

import argparse
import json
import os
import re
import shlex
import shutil
import sys
from pathlib import Path

OVERRIDES = ("CC", "FC", "LIB", "MKLROOT")
SOURCE = Path(__file__).resolve().parents[1] / "openmx4.0" / "source"
ASSIGNMENT = re.compile(r" *(CC|FC|LIB|MKLROOT|LIBELPADIR)\s*(\+?=)\s*(.*)")
VARIABLE = re.compile(r"\$\((MKLROOT|LIBELPADIR)\)|\$\{(MKLROOT|LIBELPADIR)\}")
MPI_NAMES = {
    "Open MPI": ("openmpi", "open-mpi", "ompi", "opal_wrapper"),
    "Intel MPI": ("intelmpi", "mpiicc", "mpiicx", "mpiifort", "mpiifx"),
    "MPICH": ("mpich",),
}


def settings(text, overrides):
    """Read simple make assignments. Leave computed or conditional values unknown."""
    values = {}
    for line in re.sub(r"\\\r?\n", " ", text).splitlines():
        if line.startswith("\t"):
            continue
        line = line.partition("#")[0]
        if re.match(r"\s*(?:ifn?(?:def|eq)|-?include|sinclude|define|override)\b", line):
            values.clear()
            break
        match = ASSIGNMENT.fullmatch(line)
        if match:
            name, op, rhs = match.groups()
            prefix = values.get(name, "") + " " if op == "+=" else ""
            values[name] = prefix + rhs.strip()
    values.update({key: value for key, value in overrides.items() if value is not None})
    for key in list(values):
        value = VARIABLE.sub(lambda m: values.get(m.group(1) or m.group(2), m.group()),
                             values[key])
        if "$" in value or "`" in value:
            del values[key]
        else:
            values[key] = value
    return values


def arguments(args, flag):
    """Yield the values of both '-I dir' and '-Idir' style options."""
    options = iter(args)
    for option in options:
        if option == flag:
            yield next(options, "")
        elif option.startswith(flag):
            yield option[len(flag):]


def search_dirs(source, args, flag, variables, system):
    paths = list(arguments(args, flag))
    for name in variables:
        paths.extend(os.environ.get(name, "").split(os.pathsep))
    paths = [source / p for p in paths if p]
    suffix = "include" if flag == "-I" else "lib"
    if system == "Linux":
        for base in (Path("/usr"), Path("/usr/local")):
            paths.append(base / suffix)
            arch = getattr(sys.implementation, "_multiarch", "")
            if arch:
                paths.append(base / suffix / arch)
        if flag == "-L":
            paths.extend([Path("/usr/lib64"), Path("/lib"), Path("/lib64")])
    elif system == "Darwin":
        paths.extend([Path("/usr/local") / suffix, Path("/opt/homebrew") / suffix])
        sdk = os.environ.get("SDKROOT")
        if sdk:
            paths.append(Path(sdk) / "usr" / suffix)
    return paths


def mpi_family(name):
    name = name.lower()
    for family, markers in MPI_NAMES.items():
        if any(re.search(r"(?:^|[_.-])" + marker + r"(?:[_.-]|$)", name)
               for marker in markers):
            return family
    return None


def diagnose(source, overrides=None, launcher=None):
    """Report positive observations, unresolved checks and definite conflicts."""
    checks = []
    host = os.uname() if hasattr(os, "uname") else None
    system = host.sysname if host else sys.platform

    def record(item, status, detail):
        checks.append(dict(item=item, status=status, detail=detail))

    def result():
        level = next(s for s in ("error", "review", "observed")
                     if any(c["status"] == s for c in checks))
        return dict(system=system, architecture=host.machine if host else "unknown",
                    status=level, checks=checks)

    makefile = next((source / f for f in ("makefile", "Makefile")
                     if (source / f).is_file()), None)
    if not makefile:
        record("source", "error", "Point --source to the directory containing the OpenMX makefile.")
        return result()
    try:
        config = settings(makefile.read_text(encoding="utf-8"), overrides or {})
        args = {key: shlex.split(config.get(key, "")) for key in ("CC", "FC", "LIB")}
    except (OSError, UnicodeError, ValueError):
        record("configuration", "error", "Check makefile readability and quoting.")
        return result()
    for filename in ("openmx.c", "openmx_common.h", "lapack_prototypes.h"):
        if not (source / filename).is_file():
            record(filename, "error", "Missing OpenMX CPU source file.")
    if config.get("LIBELPADIR"):
        path = source / config["LIBELPADIR"]
        if not path.is_dir():
            record("ELPA", "error", "Check the bundled ELPA directory configured by LIBELPADIR.")
    if (config.get("MKLROOT") and os.environ.get("MKLROOT") and
            config["MKLROOT"] != os.environ["MKLROOT"] and
            any(config["MKLROOT"] in value for value in args["CC"] + args["LIB"])):
        record("MKLROOT", "review", "The makefile setting differs from the active environment.")
    threads = os.environ.get("OMP_NUM_THREADS")
    if threads and not re.fullmatch(r"\s*[1-9]\d*(?:\s*,\s*[1-9]\d*)*\s*", threads):
        record("OpenMP", "review", "Check OMP_NUM_THREADS for a list of positive thread counts.")

    families = {}
    programs = {"make": "make", "launcher": launcher or shutil.which("mpiexec") or "mpirun"}
    for key in ("CC", "FC"):
        if args[key]:
            programs[key] = args[key][0]
        else:
            record(key, "review", "Provide the expanded compiler command explicitly.")
    for key, name in programs.items():
        candidate = str(source / name) if os.sep in name else name
        found = shutil.which(candidate)
        if found:
            record(key, "observed", "Executable file found.")
        else:
            status = "review" if key == "launcher" and not launcher else "error"
            record(key, status, "Check the executable search path and loaded toolchain.")
        if key != "make":
            family = mpi_family(Path(name).name)
            if found and not family:
                family = mpi_family(Path(os.path.realpath(found)).name)
            if family:
                families[key] = family

    if system not in ("Linux", "Darwin"):
        record("platform", "review", "Only explicit search paths are checked on this system.")
    includes = search_dirs(source, args["CC"], "-I", ("CPATH", "C_INCLUDE_PATH"), system)
    for header in ("mpi.h", "fftw3.h"):
        if any((path / header).is_file() for path in includes):
            record(header, "observed", "Header found in a candidate include directory.")
        else:
            record(header, "review", "Check implicit wrapper and compiler include paths.")

    link = args["CC"] + args["LIB"]
    libs = list(arguments(link, "-l"))
    directories = search_dirs(source, link, "-L", ("LIBRARY_PATH",), system)
    suffixes = {"Darwin": (".dylib", ".tbd", ".a"), "Linux": (".so", ".a")}.get(
        system, (".so", ".a", ".dll.a", ".lib"))
    for index, name in enumerate(libs):
        family = mpi_family(name)
        if family:
            families["library " + str(index+1)] = family
    for kind, pattern in (
        ("ScaLAPACK", r"(?:mkl_)?scalapack"),
        ("BLACS", r"(?:mkl_)?blacs"),
        ("BLAS", r"blas|openblas|mkl_core|mkl_rt"),
        ("LAPACK", r"lapack|openblas|mkl_core|mkl_rt"),
        ("FFTW3", r"fftw3$|mkl_core|mkl_rt"),
    ):
        candidates = [lib for lib in libs if re.match(pattern, lib)]
        if not candidates:
            record(kind, "review", "Check wrapper-supplied or integrated library support.")
        elif any((path / ("lib" + lib + suffix)).is_file()
                 for lib in candidates for path in directories for suffix in suffixes):
            record(kind, "observed", "Found a candidate library file. Verify symbols at link time.")
        else:
            record(kind, "review", "Check link search paths and development libraries.")

    if len(set(families.values())) > 1:
        record("MPI", "error", "Conflicting MPI labels. " + ", ".join(
            key + "=" + value for key, value in families.items()))
    else:
        family = next(iter(families.values()), "unidentified")
        complete = all(key in families for key in ("CC", "FC", "launcher")) and len(families)>3
        record("MPI", "observed" if complete else "review",
               "MPI label " + family + ". Verify wrappers, launcher and BLACS together.")
    if any("ilp64" in lib.lower() for lib in libs) or any(
            flag in link + args["FC"] for flag in ("-DMKL_ILP64", "-i8", "-fdefault-integer-8")):
        record("integer ABI", "error", "OpenMX 4.0 uses C int for LAPACK. Check for 64-bit integer flags.")
    if len(set(libs).intersection(("gomp", "iomp5", "omp"))) > 1:
        record("OpenMP", "error", "Multiple explicit OpenMP runtimes. Match C and Fortran threading.")
    return result()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", type=Path, default=SOURCE, help="OpenMX CPU source directory")
    for key in OVERRIDES:
        parser.add_argument("--" + key.lower(), help="override the makefile value of " + key)
    parser.add_argument("--launcher", help="MPI launcher program name")
    parser.add_argument("--json", action="store_true", help="emit JSON")
    args = parser.parse_args()
    overrides = {key: vars(args)[key.lower()] for key in OVERRIDES}
    report = diagnose(args.source, overrides, args.launcher)
    if args.json:
        print(json.dumps(report))
    else:
        print(report["system"], report["architecture"], report["status"])
        for item in report["checks"]:
            print(item["status"], item["item"], item["detail"])
    return int(report["status"] == "error")


if __name__ == "__main__":
    sys.exit(main())
