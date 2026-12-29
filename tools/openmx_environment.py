"""Collect selected benchmark facts without keeping raw discovery output."""

import os
from pathlib import Path
import re
import shlex
import subprocess
import sys
import threading

from openmx_cli import require
from openmx_schema import (BINDING, BUILD, CPU, FLAGS, GPU, LIBRARIES, OBSERVATION_MS, PLATFORM,
                           THREAD_KEYS, UNKNOWN, VERSION, check, check_environment, check_observed,
                           known, positive)


def optional_text(path):
    try:
        return path.read_text(encoding="utf-8", errors="replace").strip()
    except OSError:
        return ""


def value_after(path, label):
    try:
        with path.open(encoding="utf-8", errors="replace") as source:
            for line in source:
                key, _, value = line.partition(":")
                if key.strip() == label:
                    return value.strip()
    except OSError:
        pass
    return ""


def count(text):
    return known(int(text), positive) if text.isdigit() and len(text) < 12 else UNKNOWN


def topology():
    base = Path("/sys/devices/system")
    cores = {}
    for cpu in (base / "cpu").glob("cpu[0-9]*"):
        folder = cpu / "topology"
        pair = [optional_text(folder / key) for key in ("physical_package_id", "core_id")]
        if all(v.isdigit() for v in pair):
            cores[int(cpu.name[3:])] = tuple(map(int, pair))
    numa = sorted(len(list(node.glob("cpu[0-9]*"))) for node in (base / "node").glob("node[0-9]*"))
    raw = value_after(Path("/proc/meminfo"), "MemTotal")
    ram = count(raw.split()[0]) if raw.endswith(" kB") else UNKNOWN
    cpu = known(value_after(Path("/proc/cpuinfo"), "model name"), CPU)
    if cpu == UNKNOWN and os.uname().machine == "aarch64":
        model = re.search(r"^Model name:\s*(Neoverse)[ -]([NV][0-9])\s*$",
                          probe(["lscpu"]), re.MULTILINE)
        if model:
            cpu = known(" ".join(model.groups()), CPU)
    hw = dict(cpu=cpu, logical_cpus=os.cpu_count() or UNKNOWN, physical_cores=len(set(cores.values())) or UNKNOWN,
              sockets=len({socket for socket, core in cores.values()}) or UNKNOWN,
              memory_kib=ram, numa_nodes=len(numa) or UNKNOWN, numa_logical_cpus=numa or UNKNOWN,
              gpu_count=0, gpus=[])
    return hw, cores


def release(text):
    match = re.match(r"([0-9]+(?:\.[0-9]+){0,2})(?![0-9.])", text)
    return known(match[1], VERSION) if match else UNKNOWN


def binding(env, launcher):
    try:
        allowed = sorted(os.sched_getaffinity(0))
    except (OSError, AttributeError):
        allowed = UNKNOWN
    return dict(allowed_cpus=allowed, launcher=known(launcher, BINDING["launcher"]),
                bind=known(env.get("OMP_PROC_BIND", "").lower(), BINDING["bind"]),
                places=known(env.get("OMP_PLACES", "").lower(), BINDING["places"]),
                dynamic=known(env.get("OMP_DYNAMIC", "").lower(), BINDING["dynamic"]),
                math_threads={key: count(env.get(key, "")) for key in THREAD_KEYS[:-1]},
                transport=known(env.get("I_MPI_FABRICS"), BINDING["transport"]))


def single_cuda_device():
    """Only associate inventory with the solver on a single-device host."""
    rows = probe(["nvidia-smi", "--query-gpu=name,memory.total,driver_version",
                  "--format=csv,noheader,nounits"]).splitlines()
    fields = [v.strip() for v in rows[0].split(",")] if len(rows) == 1 else []
    if len(fields) != 3:
        return dict(model=UNKNOWN, vram_mib=UNKNOWN), UNKNOWN
    name, memory, driver = fields
    model = known(re.sub(r" [0-9]{1,3}GB(?: HBM[0-9]e?)?$", "", name), GPU)
    return dict(model=model, vram_mib=count(memory)), known(driver, VERSION)


def metadata(toolchain, env, launcher="direct", *, single_cuda=False):
    system = dict(os=known(sys.platform, PLATFORM["os"]), release=release(os.uname().release),
                  architecture=known(os.uname().machine, PLATFORM["architecture"]))
    hardware, _ = topology()
    if single_cuda:
        device, version = single_cuda_device()
        hardware.update(gpu_count=1, gpus=[device])
        driver = dict(provider="NVIDIA", version=version, evidence="runtime" if version != UNKNOWN else UNKNOWN)
        toolchain = dict(toolchain, libraries=dict(toolchain["libraries"], gpu_driver=driver))
    return check_environment(dict(schema=1, hardware=hardware, platform=system, build=toolchain,
                                  binding=binding(env, launcher)))


def option_flags(args):
    selected = []
    for index, arg in enumerate(args):
        if arg == "-fp-model" and index+1 < len(args):
            arg += "=" + args[index+1]
        if arg in FLAGS:
            selected.append(arg)
    return selected


def compiler_version(text):
    # Recognize the compiler's own version line, never the wrapper path.
    for line in text.splitlines():
        for pattern, family in [
            (r"GNU Fortran ", "GNU Fortran"), (r"(?:gcc|GCC|GNU C) ", "GCC"),
            (r"(?:Intel\(R\).*(?:oneAPI|LLVM)|icx |ifx )", "Intel LLVM"),
            (r"(?:icc |ifort |Intel\(R\).*Classic)", "Intel Classic"),
            (r"Apple clang version", "Apple Clang"), (r"clang version", "Clang"),
            (r"flang version", "Flang"), (r"Cray (?:C|Fortran)", "Cray"),
            (r"(?:nvc|nvfortran) ", "NVHPC")]:
            match = re.search(pattern, line)
            if match:
                suffix = line[match.end():]
                nums = re.findall(r"(?<![0-9.])[0-9]{1,4}(?:\.[0-9]{1,4}){1,2}(?![0-9.])", suffix)
                if nums:
                    return family, nums[0]
    return UNKNOWN, UNKNOWN


def probe(command, source=""):
    try:
        result = subprocess.run(command, input=source.encode(), stdout=subprocess.PIPE,
                                stderr=subprocess.STDOUT, check=False)
        if result.returncode == 0:
            return result.stdout.decode(errors="replace")
    except OSError:
        pass
    return ""


def compiler(command):
    args = shlex.split(command or "")
    flags = option_flags(args[1:])
    family, version = UNKNOWN, UNKNOWN
    driver = args[0] if args else None
    if driver and re.fullmatch(r"(?:mpi)?(?:cc|fcc|gcc|icc|icx|clang|ifort|ifx|fc|gfortran|fort|f90|ftn|flang|nvc|nvfortran)(?:-\d+)?",
                               Path(driver).name):
        family, version = compiler_version(probe([driver, "--version"]))
    else:
        driver = None
    return dict(family=family, version=version, flags=flags if command else UNKNOWN), driver


# A shared object suffix identifies an ABI, not necessarily a product release.
def library(path):
    name = Path(path).name
    if not name.startswith("lib"):
        return None
    stem = name[3:].split(".so")[0].split(".dylib")[0]
    if stem in ("mpi", "mpich", "mpi_cray", "mpi_ibm"):
        provider = ("Cray MPICH" if "cray-mpich" in path else
                    "Intel MPI" if "/oneapi/mpi/" in path else
                    "Open MPI" if "openmpi" in path or "/ompi-cuda/" in path else
                    "MPICH" if "mpich" in path else "MPI")
        return "mpi", provider
    if stem in ("gomp", "omp", "iomp5"):
        return "openmp", "lib"+stem
    for prefix, key, provider in [
        ("mkl_", "mkl", "MKL"), ("openblas", "blas", "OpenBLAS"), ("blas", "blas", "BLAS"),
        ("scalapack", "scalapack", "ScaLAPACK"), ("lapack", "lapack", "LAPACK"),
        ("fftw", "fftw", "FFTW"), ("elpa", "elpa", "ELPA"), ("pfapack", "pfapack", "PFAPACK"),
        ("blis", "blis", "BLIS"), ("cudart", "cuda", "CUDA"), ("cublas", "cublas", "cuBLAS"),
        ("nvblas", "nvblas", "NVBLAS"),
        ("cufft", "cufft", "cuFFT"), ("cusolver", "cusolver", "cuSOLVER"),
        ("amdhip64", "rocm", "ROCm"), ("rocblas", "rocblas", "rocBLAS"),
        ("rocfft", "rocfft", "rocFFT"), ("rocsolver", "rocsolver", "rocSOLVER")]:
        if stem.startswith(prefix):
            return key, provider
    return None


def linked_paths(text):
    for line in text.splitlines():
        path = line.partition("=>")[-1].strip().split(" (")[0]
        match = library(path)
        if match:
            yield match[0], match[1], path


def linked_libraries(text):
    libs = {k: dict(provider=UNKNOWN, version=UNKNOWN, evidence=UNKNOWN) for k in LIBRARIES}
    for key, vendor, path in linked_paths(text):
        match = re.search(r"/(?:oneapi/(?:mkl|mpi|compiler)|cray-mpich|fftw|openmpi|openblas|blis)/([0-9.]+)/", path)
        if not match and key == "mpi":
            match = re.search(r"/ompi-cuda/([0-9.]+)-[0-9.]+/", path)
        # Report the component version, excluding the packaging build number.
        # A bare ABI major or major.minor suffix does not identify a release.
        if not match and key in ("cuda", "nvblas", "cublas", "cusolver"):
            match = re.fullmatch(r"lib(?:cudart|nvblas|cublas|cusolver)\.so\.(\d+\.\d+\.\d+)(?:\.\d+)?",
                                 Path(path).resolve().name)
        if not match and vendor == "OpenBLAS":
            match = re.fullmatch(r"libopenblas-r(\d+\.\d+\.\d+)\.so", Path(path).resolve().name)
        version = known(match[1], VERSION) if match else UNKNOWN
        if key == "cublas" and libs[key]["version"] != UNKNOWN and version == UNKNOWN:
            continue
        libs[key] = dict(provider=vendor, version=version, evidence="linked")
        if key == "mkl" and "scalapack" in Path(path).name:
            libs["scalapack"] = libs[key].copy()
    return libs


def linkage(executable):
    return probe(["ldd", str(executable.resolve())]) if sys.platform == "linux" else ""


def runtime_libraries(executable):
    return linked_libraries(linkage(executable))


def verify_linkage(executable, build):
    current = runtime_libraries(executable)
    require(current.keys() == build["libraries"].keys(), "runtime library set differs from the build record")
    for name, entry in build["libraries"].items():
        if entry["evidence"] == "bundled" and current[name]["evidence"] == UNKNOWN:
            continue
        require(current[name] == entry, "runtime library differs from the build record: "+name)


def toolchain(executable, cc=None, fc=None, source=None):
    c, driver = compiler(cc)
    fort, _ = compiler(fc)
    spec = precision = version = UNKNOWN
    if driver:
        flags = [arg for arg in c["flags"] if arg in ("-fopenmp", "-qopenmp", "-mp")]
        tokens = probe([driver]+flags+["-E", "-P", "-x", "c", "-"],
                       "_OPENMP __SIZEOF_FLOAT__ __SIZEOF_DOUBLE__\n").split()
        if len(tokens) == 3:
            spec = known(tokens[0], VERSION)
            if source and tokens[1:] == ["4", "8"]:
                precision = "binary64"
    libs = runtime_libraries(executable)
    if source:
        header = optional_text(source / "openmx_common.h")
        match = re.search(r'Version_OpenMX\[\d+\]\s*=\s*"([0-9.]+)"', header)
        version = known(match[1], VERSION) if match else UNKNOWN
        if not header:
            precision = UNKNOWN
        elif precision == "binary64" and re.search(r"typedef\s+float\s+Type_DS_VNA\b", header):
            precision = "mixed"
        # Use the bundled version only with a matching linked symbol.
        symbols = probe(["nm", "-g", str(executable.resolve())])
        if "elpa" in symbols.lower():
            match = re.search(r"(?m)^LIBELPADIR\s*=\s*\./elpa-([0-9.]+)\s*$", optional_text(source / "makefile"))
            if match:
                libs["elpa"] = dict(provider="ELPA", version=known(match[1], VERSION), evidence="bundled")
    return check(dict(c=c, fortran=fort, openmp_spec=spec, precision=precision,
                      openmx=version, libraries=libs), BUILD)


class Observation:
    """Sample the solver process only. Task identifiers never leave this observer."""

    def __init__(self, pid):
        self.process = Path("/proc") / str(pid) if type(pid) is int and pid > 1 else None
        self.active = set()
        self.allowed = set()
        self.libraries = set()
        self.tasks = 0
        self.stop = threading.Event()
        self.thread = None
        if self.process and self.process.is_dir():
            self.thread = threading.Thread(target=self.sample, daemon=True)
            self.thread.start()

    def sample(self):
        while not self.stop.is_set():
            try:
                tasks = list((self.process / "task").iterdir())
                self.tasks = max(self.tasks, len(tasks))
                for task in tasks:
                    fields = optional_text(task / "stat").rpartition(") ")[2].split()
                    if len(fields) > 36 and int(fields[11])+int(fields[12]) > 0:
                        self.active.add(int(fields[36]))
                        if hasattr(os, "sched_getaffinity"):
                            self.allowed.update(os.sched_getaffinity(int(task.name)))
                with (self.process / "maps").open(encoding="utf-8", errors="replace") as mappings:
                    for line in mappings:
                        if ".so" in line and "r-x" in line:
                            match = library(line.rsplit(None, 1)[-1])
                            if match:
                                self.libraries.add(match[0])
            except (OSError, ValueError, IndexError):
                pass
            if self.stop.wait(OBSERVATION_MS/1000):
                break

    def finish(self):
        self.stop.set()
        if self.thread:
            self.thread.join()
        return dict(cpus=sorted(self.active), allowed=sorted(self.allowed),
                    tasks=self.tasks, libraries=sorted(self.libraries))


def local_layout():
    for rank_key, size_key in (("OMPI_COMM_WORLD_LOCAL_RANK", "OMPI_COMM_WORLD_LOCAL_SIZE"),
                               ("MPI_LOCALRANKID", "MPI_LOCALNRANKS"),
                               ("PALS_LOCAL_RANKID", "PALS_LOCAL_SIZE")):
        rank = os.environ.get(rank_key, "")
        size = os.environ.get(size_key, "")
        if rank.isdigit() and size.isdigit() and 0 <= int(rank) < int(size):
            return int(rank), int(size)
    return None, None


def observed(samples, threads, *, single_cuda=False):
    ranks = len(samples)
    per_node = sorted(s["size"] for s in samples if s.get("local_rank") == 0)
    if ranks == 1:
        per_node = [1]
    if sum(per_node) != ranks:
        per_node = []
    nodes = len(per_node) or UNKNOWN
    masks = [s["allowed"] for s in samples]
    tasks = max(s["tasks"] for s in samples)
    cores = UNKNOWN
    if nodes == 1 and all(s["cpus"] for s in samples):
        _, lookup = topology()
        used = {cpu for s in samples for cpu in s["cpus"]}
        if used.issubset(lookup):
            cores = len({lookup[cpu] for cpu in used})
    return check_observed(dict(
        ranks=ranks, threads=threads, nodes=nodes,
        ranks_per_node=per_node or UNKNOWN,
        cpu_masks=masks if all(masks) else UNKNOWN,
        affinity_width=[len(mask) for mask in masks] if all(masks) else UNKNOWN,
        active_cores=cores, max_tasks_per_rank=tasks or UNKNOWN,
        transport="none" if ranks == 1 else UNKNOWN, gpu_count=int(single_cuda),
        gpus_per_rank=[int(single_cuda)]*ranks, thread_runtime=UNKNOWN,
        libraries=sorted({lib for s in samples for lib in s["libraries"]})))
