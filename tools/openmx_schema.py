"""Closed schemas for portable benchmark environments and measurements."""

from datetime import date
import math
import re


UNKNOWN = "unknown"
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
         "-fgnu89-inline", "-fallow-argument-mismatch", "-fdefault-real-8", "-fdefault-integer-8",
         "-march=native", "-mtune=native", "-xHost", "-xCORE-AVX2", "-xCORE-AVX512",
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
BUILD = dict(openmx=maybe(VERSION), c=COMPILER, fortran=COMPILER, openmp_spec=maybe(VERSION),
             precision={"binary64", "binary32", "mixed", UNKNOWN},
             libraries={key: LIBRARY for key in LIBRARIES})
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
                cpu_masks=maybe([[count]]), libraries=[set(LIBRARIES)])


def check_environment(record):
    check(record, ENVIRONMENT)
    hardware = record["hardware"]
    if hardware["gpu_count"] != len(hardware["gpus"]):
        raise ValueError("inconsistent accelerator inventory")
    return record
