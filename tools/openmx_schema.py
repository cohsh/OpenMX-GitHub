"""Closed schemas for portable benchmark environments and measurements."""

from datetime import date
import math
import re


UNKNOWN = "unknown"
OBSERVATION_MS = 250
TIMING = dict(wall_clock="monotonic", rss="wait4", sample_interval_ms=OBSERVATION_MS, random_seed=UNKNOWN)
METHOD = dict(TIMING, order="alternating", first="baseline")
LIBRARIES = ("mpi", "openmp", "blas", "lapack", "scalapack", "fftw", "mkl", "elpa",
             "pfapack", "blis", "cuda", "rocm", "gpu_driver", "cublas", "cufft",
             "cusolver", "rocblas", "rocfft", "rocsolver")
PROVIDERS = {"Intel MPI", "Open MPI", "MPICH", "Cray MPICH", "MPI", "libgomp", "libomp",
             "libiomp5", "OpenBLAS", "BLAS", "LAPACK", "ScaLAPACK", "FFTW", "MKL",
             "ELPA", "PFAPACK", "BLIS", "CUDA", "ROCm", "NVIDIA", "AMD", "cuBLAS",
             "cuFFT", "cuSOLVER", "rocBLAS", "rocFFT", "rocSOLVER", UNKNOWN}
COMPILERS = {"GCC", "GNU Fortran", "Intel LLVM", "Intel Classic", "Clang", "Flang",
             "Apple Clang", "Cray", "NVHPC", UNKNOWN}
FLAGS = {"-O0", "-O1", "-O2", "-O3", "-Os", "-Og", "-Ofast", "-Oz", "-g", "-fcommon",
         "-flto", "-fno-lto", "-fopenmp", "-qopenmp", "-mp", "-ipo", "-no-ipo", "-ip",
         "-fno-fast-math", "-ffast-math", "-ffp-contract=off", "-ffp-contract=fast",
         "-ffp-contract=on", "-ffp-model=precise", "-ffp-model=strict", "-ffp-model=fast",
         "-fp-model=precise", "-fp-model=strict", "-fp-model=fast", "-fp-model=fast=1",
         "-fp-model=fast=2", "-no-prec-div", "-prec-div", "-fno-math-errno", "-fPIC",
         "-fno-strict-aliasing", "-funroll-loops", "-ftree-vectorize", "-fno-tree-vectorize",
         "-Dnosse", "-DOPENMX_USE_CUDA",
         "-fgnu89-inline", "-fallow-argument-mismatch", "-fdefault-real-8", "-fdefault-integer-8",
         "-march=native", "-mtune=native", "-xHost", "-xHOST", "-xCORE-AVX2", "-xCORE-AVX512",
         "-mavx", "-mavx2", "-mfma", "-mno-fma", "-mavx512f", "-march=core-avx2",
         "-march=x86-64", "-march=x86-64-v2", "-march=x86-64-v3", "-march=x86-64-v4",
         "-march=znver1", "-march=znver2", "-march=znver3", "-march=znver4", "-march=znver5",
         "-march=haswell", "-march=skylake-avx512", "-march=icelake-server",
         "-march=sapphirerapids", "-mcpu=native", "-qmkl", "-qmkl=parallel", "-qmkl=sequential"}
THREAD_KEYS = ("MKL_NUM_THREADS", "OPENBLAS_NUM_THREADS", "BLIS_NUM_THREADS",
               "VECLIB_MAXIMUM_THREADS", "OMP_NUM_THREADS")
CPU = re.compile(r"(?:AMD EPYC [0-9][0-9A-Z]{3,4}(?: [0-9]{1,3}-Core Processor)?|"
                 r"Intel(?:\(R\))? Xeon(?:\(R\))?(?: CPU)?(?: (?:Gold|Silver|Bronze|Platinum|Max))?"
                 r" [0-9]{4}[A-Z]{0,2}(?: CPU)?(?: @ [0-9]\.[0-9]{2}GHz)?|"
                 r"Apple M[1-9](?: Pro| Max| Ultra)?|Neoverse [NV][0-9])")
GPU = re.compile(r"(?:NVIDIA (?:A100|H100|H200|B200|GH200|V100|L40S)|AMD Instinct MI(?:210|250X?|300[AX]|325X|350X))")
VERSION = re.compile(r"[0-9]{1,6}(?:\.[0-9]{1,5}){0,2}")
SHA = re.compile(r"[a-f0-9]{64}")
COMMIT = re.compile(r"[a-f0-9]{40}")


def positive(value):
    return type(value) is int and 0 < value < 2**53


def count(value):
    return type(value) is int and 0 <= value < 2**53


def number(value):
    return type(value) in (float, int) and math.isfinite(value)


def maybe(rule):
    return lambda v: v == UNKNOWN or valid(v, rule)


def valid(value, rule):
    if isinstance(rule, dict):
        return (type(value) is dict and value.keys() == rule.keys()
                and all(valid(value[key], child) for key, child in rule.items()))
    if isinstance(rule, list):
        return type(value) is list and all(valid(item, rule[0]) for item in value)
    if isinstance(rule, set):
        return type(value) is str and value in rule
    if isinstance(rule, type(VERSION)):
        return type(value) is str and bool(rule.fullmatch(value))
    if callable(rule):
        return rule(value)
    return type(value) is type(rule) and value == rule


def check(value, rule):
    if not valid(value, rule):
        raise ValueError("invalid benchmark metadata")
    return value


def known(value, rule):
    return value if valid(value, rule) else UNKNOWN


COMPILER = dict(family=COMPILERS, version=maybe(VERSION), flags=maybe([FLAGS]))
LIBRARY = dict(provider=PROVIDERS, version=maybe(VERSION),
               evidence={"linked", "loaded", "bundled", "runtime", UNKNOWN})
BASE_LIBRARIES = {key: LIBRARY for key in LIBRARIES}
GPU_LIBRARIES = dict(BASE_LIBRARIES, nvblas=dict(LIBRARY, provider="NVBLAS", evidence="linked"))
BUILD = dict(openmx=maybe(VERSION), c=COMPILER, fortran=COMPILER, openmp_spec=maybe(VERSION),
             precision={"binary64", "binary32", "mixed", UNKNOWN},
             libraries=lambda libs: valid(libs, BASE_LIBRARIES) or valid(libs, GPU_LIBRARIES))
BUILD_RECORD = dict(revision=COMMIT, sha256=SHA, toolchain=BUILD)
HARDWARE = dict(cpu=maybe(CPU), logical_cpus=maybe(positive), physical_cores=maybe(positive),
                sockets=maybe(positive), memory_kib=maybe(positive), numa_nodes=maybe(positive),
                numa_logical_cpus=maybe([count]), gpu_count=count,
                gpus=[dict(model=maybe(GPU), vram_mib=maybe(positive))])
PLATFORM = dict(os={"linux", "darwin", UNKNOWN}, release=maybe(VERSION),
                architecture={"x86_64", "aarch64", "arm64", "ppc64le", "riscv64", UNKNOWN})
BINDING = dict(allowed_cpus=maybe([count]), bind={"close", "spread", "primary", "master", "true", "false", UNKNOWN},
               places={"cores", "threads", "sockets", "numa_domains", "ll_caches", UNKNOWN},
               dynamic={"true", "false", UNKNOWN}, math_threads={k: maybe(positive) for k in THREAD_KEYS[:-1]},
               transport={"none", "shm", "ofi", "ucx", "tcp", "shm:ofi", "shm:ucx", UNKNOWN},
               launcher={"direct", "mpiexec", "mpirun", "srun", "aprun", "jsrun", UNKNOWN})
ENVIRONMENT = dict(schema=1, hardware=HARDWARE, platform=PLATFORM, build=BUILD, binding=BINDING)
OBSERVED = dict(ranks=positive, threads=positive, nodes=maybe(positive), ranks_per_node=maybe([positive]),
                affinity_width=maybe([positive]), active_cores=maybe(positive),
                max_tasks_per_rank=maybe(positive), transport={"none", "shared-memory", "tcp", "infiniband", UNKNOWN},
                gpu_count=count, gpus_per_rank=maybe([count]), thread_runtime=maybe(positive),
                cpu_masks=maybe([[count]]), libraries=[set(GPU_LIBRARIES)])


def check_environment(record):
    check(record, ENVIRONMENT)
    hardware = record["hardware"]
    if hardware["gpu_count"] != len(hardware["gpus"]):
        raise ValueError("inconsistent accelerator inventory")
    return record


def check_observed(row):
    check(row, OBSERVED)
    size = row["ranks"]
    nodes, distribution = row["nodes"], row["ranks_per_node"]
    if distribution != UNKNOWN and (nodes != len(distribution) or sum(distribution) != size):
        raise ValueError("inconsistent node distribution")
    if nodes != UNKNOWN and nodes > size:
        raise ValueError("more occupied nodes than ranks")
    for key in ("affinity_width", "cpu_masks", "gpus_per_rank"):
        if row[key] != UNKNOWN and len(row[key]) != size:
            raise ValueError("inconsistent rank data")
    if row["cpu_masks"] != UNKNOWN:
        if any(sorted(set(cpus)) != cpus or not cpus for cpus in row["cpu_masks"]):
            raise ValueError("invalid CPU mask")
        if row["affinity_width"] != [len(cpus) for cpus in row["cpu_masks"]]:
            raise ValueError("inconsistent affinity widths")
    if row["thread_runtime"] not in (row["threads"], UNKNOWN):
        raise ValueError("inconsistent thread count")
    if (row["gpu_count"] == 0 and row["gpus_per_rank"] != [0]*size or
            size == 1 and row["gpus_per_rank"] != [row["gpu_count"]]):
        raise ValueError("inconsistent device count")
    return row


def nonnegative(value):
    return number(value) and value >= 0


def day(text):
    if not isinstance(text, str) or not re.fullmatch(r"\d{4}-\d{2}-\d{2}", text, re.ASCII):
        return False
    try:
        date(*map(int, text.split("-")))
        return True
    except ValueError:
        return False


def public_object(pairs):
    row = dict(pairs)
    if len(row) != len(pairs):
        raise ValueError("duplicate JSON key")
    return row


def strict_json(text):
    import json
    return json.loads(text, object_pairs_hook=public_object)


OBSERVABLES = ("energy_hartree", "force_ha_bohr", "stress_ha_bohr3", "spin_moment_muB",
               "atomic_moment_muB", "position_angstrom")
CLOCKS = ("wall_seconds", "elapsed_seconds", "peak_rss_kib")
STAGES = ("DFT", "Force", "Stress", "Diagonalization", "Set_Hamiltonian", "OutData", "Poisson", "FFT(2D)_Density", "Mixing_DM",
          "Force_VNA", "Force_Nonlocal", "Force_Kinetic", "Band_OverlapSolve",
          "Band_HamiltonianSolve", "Band_BackTransform", "Band_Redistribute")
MEASUREMENT = dict(wall_seconds=[nonnegative], elapsed_seconds=[nonnegative],
                   peak_rss_kib=[positive], scf_samples=[[positive]],
                   energy_hartree=[number], spin_moment_muB=[number],
                   dft_seconds_per_scf_sample=maybe(nonnegative),
                   stages={name: maybe(nonnegative) for name in STAGES})
REGRESSION = {"wall_seconds", "peak_rss_kib"}
STATE = {"passed", "regression", "invalid"}
OUTCOME = {"unconverged", "accuracy", "mismatch", "incomplete", "valid"}
LAYOUT = dict(ranks=positive, threads=positive)
GPU_CASES = {("large", "silicon-lno"): "lno+grid",
             ("standard", "bcc-fe"): "grid", ("standard", "gaas-soc"): "grid"}
GPU_STUDY = dict(baseline="nvblas", candidate=set(GPU_CASES.values()),
                 dgemm=dict(baseline=[positive], candidate=[count]))


def gpu_paths(version, suite, reference, cases, profile):
    """Use the same case-specific backends at launch, replay and export."""
    if version != "v1" or reference != "upstream" or profile or len(cases) != 1:
        raise ValueError("expected one direct v1 upstream GPU comparison")
    backend = GPU_CASES.get((suite, cases[0]))
    if backend is None:
        raise ValueError("unsupported GPU workload")
    return dict(baseline=GPU_STUDY["baseline"], candidate=backend)


ARCHIVE_SETS = {"pilot": {"projectors"}, "v1": {"smoke", "standard", "large", "scaling"},
                "v2": {"size", "kmesh", "scaling"}, "v3": {"materials"}}


def archive_version(record):
    return check(record.get("version") if isinstance(record, dict) else None, set(ARCHIVE_SETS))


def check_record(record, revisions, cases):
    """Require exact fields and explicitly selected public revisions."""
    version = archive_version(record)
    sample = dict(name=cases, environment_id=SHA, input_sha256=SHA, status=STATE,
                  regressions=[REGRESSION], reason=OUTCOME, grid=[positive], layout=LAYOUT,
                  atoms=positive, orbitals=positive, kgrid=[positive], observed=[OBSERVED],
                  maximum_difference={key: maybe(nonnegative) for key in OBSERVABLES},
                  baseline=MEASUREMENT, candidate=MEASUREMENT)
    schema = dict(schema=1, date=day, version=version, set=ARCHIVE_SETS[version],
                  reference={"upstream", "stable", "before"}, baseline=COMMIT, candidate=COMMIT,
                  baseline_sha256=SHA, candidate_sha256=SHA, profile=lambda x: type(x) is bool,
                  pairs=positive, warmup_pairs=count, definition_sha256=SHA, cases=[sample])
    if version != "pilot":
        schema["method"] = METHOD
        schema["scaling_checks"] = [
            dict(name=cases, baseline=LAYOUT, candidate=LAYOUT, valid=lambda x: type(x) is bool,
                 maximum_difference={key: maybe(nonnegative) for key in OBSERVABLES})]
    if "gpu" in record:
        schema["gpu"] = GPU_STUDY
    check(record, schema)
    if "gpu" in record:
        paths = gpu_paths(version, record["set"], record["reference"],
                          [row["name"] for row in record["cases"]], record["profile"])
        if record["gpu"]["candidate"] != paths["candidate"]:
            raise ValueError("unexpected GPU backend for this workload")
        expected = 0 if record["cases"][0]["status"] == "invalid" else record["pairs"] + record["warmup_pairs"]
        if any(len(series) != expected for series in record["gpu"]["dgemm"].values()):
            raise ValueError("incomplete GPU comparison")
    if (not record["cases"] or record["baseline"] not in revisions
            or record["candidate"] not in revisions or record["candidate"] == record["baseline"]):
        raise ValueError("unregistered revision or empty result")
    seen = set()
    for row in record["cases"]:
        key = (row["name"], row["layout"]["ranks"], row["layout"]["threads"])
        if key in seen or len(row["kgrid"]) != 3:
            raise ValueError("ambiguous measurement")
        seen.add(key)
        for sample in row["observed"]:
            check_observed(sample)
            if sample["gpu_count"] != int("gpu" in record):
                raise ValueError("device selection differs from measurement")
        accepted = row["status"] != "invalid"
        if (accepted != (row["reason"] == "valid") or
                bool(row["regressions"]) != (row["status"] == "regression")):
            raise ValueError("inconsistent result status")
        if accepted and (len(row["grid"]) != 3 or any(row["maximum_difference"][k] == UNKNOWN
                                                        for k in ("energy_hartree", "force_ha_bohr"))):
            raise ValueError("missing numerical comparison")
        for side in ("baseline", "candidate"):
            data = row[side]
            n = record["pairs"] if accepted else 0
            for field in CLOCKS + ("scf_samples", "energy_hartree", "spin_moment_muB"):
                if len(data[field]) != n:
                    raise ValueError("incomplete or invalid measurement series")
            if any(v <= 0 for v in data["wall_seconds"]+data["elapsed_seconds"]) or not all(data["scf_samples"]):
                raise ValueError("missing time or SCF history")
        if version != "pilot" and accepted:
            if len(row["observed"]) != 2*(record["pairs"]+record["warmup_pairs"]):
                raise ValueError("incomplete placement data")
            if any((r["ranks"], r["threads"]) != key[1:] for r in row["observed"]):
                raise ValueError("inconsistent placement data")
    return record
