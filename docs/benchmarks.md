# Reproduce an OpenMX benchmark

Use this fork's [suite runner](../tools/openmx_suite.py) from the repository
root. The default reference is unmodified OpenMX 4.0.1.
Only use detailed counters when both builds provide them. The
[results index](../BENCHMARKS.md) links to the individual measurements.

## Prepare the Python tools

Paired benchmarks, performance comparisons, archive replay and reports use
[speedup-toolkit](https://github.com/cohsh/speedup-toolkit) for alternating
rounds, paired statistics and median cost checks. Building OpenMX and
collecting individual runs remain independent of the toolkit. Use Python
3.9 or newer and keep [the declaration](../tools/speedup-toolkit.json)
with the Python tools.

Obtain the source archive for the exact public commit in `revision` once.
Verify its provenance and set `TOOLKIT` to the absolute path of its unpacked
root. Keep that directory immutable. In the benchmark environment run

```sh
export PYTHONPATH="${TOOLKIT:?}${PYTHONPATH:+:$PYTHONPATH}"
```

The first comparison or benchmark checks the local version, contract
and source digest. Execution and replay need no network access. Keep active studies
on their original installation. Test updates in a separate environment
with the [tool tests](../skills/README.md#verify-the-tools) and
`python3 tools/openmx_report.py --check` before adopting a new pin.

New suite and pair manifests record the same toolkit declaration.
Use the original release for replay and resume. Studies predating the
declaration remain readable and eligible for the usual evidence checks.
Resume them with their original tools. Published observations retain
their original identifiers.

## Choose a workload

The [v1 catalog](../benchmarks/v1.json) pins the templates, changes to
keywords, derived input hashes, PAO and VPS file hashes, layouts, sampling
protocol and absolute tolerances. Keep a released catalog unchanged.
Introduce a new version when any of these controls change.

| Set | Purpose | Cases | MPI ranks × threads | Warm-up + measured pairs |
| --- | --- | --- | --- | --- |
| smoke | Check a build and its basic observables | H₂ | 1 × 1 | 0 + 1 |
| standard | Estimate a change in daily development | Methane, Cdia with stress, GaAs with SOC, ferromagnetic BCC Fe | 1 × 4 | 1 + 3 |
| large | Investigate memory, solver cost and relaxation | FeBCC, ZrB₂, diamond with DC and Krylov, Si with DC-LNO, methane with EF | 1 × 8 | 1 + 3 |
| scaling | Compare layouts at fixed work | GaAs with SOC, 64-atom diamond | 1 × 1, 1 × 4, 4 × 1, 2 × 2 | 1 + 3 per layout |

Inspect the resolved solver, spin treatment, mesh, basis dimensions and
tolerances before submission. The first command only needs the example
inputs. The second also checks the [2019 data files](openmx4.md).

```sh
python3 tools/openmx_suite.py plan standard
python3 tools/openmx_suite.py plan standard --data openmx4.0/DFT_DATA19
```

## Compare periodic materials

The optional [v3 materials set](../benchmarks/v3.json) uses 31 distinct
periodic systems from the OpenMX examples. It covers metals, nitrides,
oxides, a salt, chalcogenides, slabs, graphene and a periodic chain.
Each case uses the Band solver at fixed coordinates with the v1 standard
sampling protocol. The daily regression set stays small.

Inspect the full plan, then use the [CPU workflow](#run-the-cpu-workflow)
to measure a selected case against unmodified OpenMX 4.0.1.

```sh
python3 tools/openmx_suite.py plan materials --version v3 --data openmx4.0/DFT_DATA19
run_study materials salt --version v3 --case nacl --direct --export records
```

Omit `--case nacl` to measure the full set in a fresh directory. Report
subsets by name. Check the resolved input before interpreting a result.
For example, the Ag, Au and Pd slabs omit empty basis centers. CoO, FeO,
MnO and NiO require opposite signed moments on the two metal sites as
well as a small net moment. A collapsed magnetic solution can have the
same net moment as an antiferromagnet.

The meshes and spin constraints define reproducible workloads. Establish
k-point convergence and the relevant magnetic ground state independently
before using any of these inputs for materials predictions.

## Order-N solver checks

The v1 `large` cases exercise different algorithms. Use the
[CPU workflow](#run-the-cpu-workflow) to compare each with its own
upstream result.

| Case | System | Solver |
| --- | --- | --- |
| `diamond-dc` | Diamond, 216 atoms | Divide and conquer |
| `diamond-krylov` | Diamond, 512 atoms | Krylov subspace |
| `silicon-lno` | Silicon, 8 atoms | Divide and conquer with localized natural orbitals |

The two diamond inputs differ in cutoff and mixing settings as well as
size and solver. A ratio between them cannot establish linear scaling.
For a size study, hold the basis, density of grid points, local region,
Krylov order, SCF tolerances and parallel layout fixed. Record time and
peak process RSS per atom. Check convergence with respect to the local
region and subspace separately.

For conventional [divide and conquer](../openmx4.0/source/Divide_Conquer.c),
run the [local checks](../openmx4.0/tests/README.md#local-eigensystems)
before timing. Removing one spatial overlap mode removes one state per
spin channel or two states in the spinor problem. Compare the retained
dimension and SCF history before attributing a change to the
[cluster timers](profiling.md#attribute-a-change).

For [Krylov](../openmx4.0/source/Krylov.c), compare total time, the
diagonalization interval per SCF step and peak RSS. The core spans the
center and its first neighbors. The stored basis also contains buffer
orbitals. Projection uses the core rows with the full column stride.
Check both a buffered cluster and a cluster with no buffer. With at
least as many MPI ranks as atoms and more than one OpenMP thread,
the basis routines parallelize work within an atom. The fixed 512-atom
case exercises parallelism across atoms. For buffered clusters, the
embedding step projects several columns together. Test a partial final
panel and a small workspace. Check the diagonalization interval separately
from overall runtime, since the two need not improve together.

### Spinor DC diagnostic

The standard GaAs spin–orbit case uses the band solver. Its result
does not establish the accuracy of a local DC calculation. To check the
latter, start with the v1 `gaas-soc` input and set `scf.EigenvalueSolver`
to `DC` and `scf.Kgrid` to `1 1 1`. Keep the original basis, grid,
temperature, spin initialization and `scf.criterion` of `1.0e-10`.
Use one MPI rank, two OpenMP threads and one numerical library thread.
Repeat both calculations in fresh directories.

In a separate comparison of upstream `a4a8d49` and fork `e8f66cf`,
both SCF cycles terminated with converged status. The changes in total
spin moment and maximum force component exceeded the v1 limits of
1e-7 μB and 1e-9 Ha/Bohr, respectively. A repeat of the fork calculation
also exceeded the spin tolerance. Reducing `scf.Mixing.History` from 30
to 6 in both inputs reduced the discrepancy but did not bring the total
spin moment within tolerance. This diagnostic remains unresolved and
has no reported speedup. Check the density residual, spin moments and
forces independently of the energy stopping criterion.

A separate check used the same Hamiltonian and overlap for both local
solvers at SCF steps 1, 2, 3, 8, 12, 15 and 19 of one fork run. To
reproduce it, link the upstream DC routine and its real and complex
eigensolvers under distinct symbols. Keep a separate overlap cache
for each solver. At each selected step, save the reference output,
restore the chemical potential and call the fork solver before mixing.
Compare all local density, energy-weighted density and imaginary density
entries for the central atoms and their first neighbors. The maximum
absolute difference across 2,058,420 entries was zero. The chemical
potential and both electronic energy sums also matched at these steps.
This check isolates the local solve. It cannot establish reproducibility
of two independent SCF trajectories.

## Local DC-LNO solves

Use `run_study large silicon --case silicon-lno --direct` with the
[CPU workflow](#run-the-cpu-workflow) to compare the supplied eight-atom
silicon input with upstream. The standard set does not exercise DC-LNO.

For nonmagnetic and collinear calculations with fewer ranks than atoms,
each rank owns complete local eigenproblems. With neither
`scf.eigen.lib` nor `scf.dclno.threading` specified, this fork attempts
a symmetric definite solve of `H X = S X E` using LAPACK DSYGVD.
The solver rebuilds the projected overlap each iteration and retains
the existing state window for the density calculation. It preserves
the original matrices for the spectral reduction if the input checks,
factorization, condition estimate or finite-result checks fail.

Explicit solver choices retain the previous dispatch. Distributed
eigenproblems and noncollinear calculations also retain their original
solver paths. Compare the total time and SCF counts separately, since
rounding differences can change the convergence history. The reported
diagonalization interval includes additional DC-LNO work.

### Optional CUDA check

This fork can use [cuSOLVER](https://docs.nvidia.com/cuda/cusolver/index.html)
for the local double-precision solve described above. The CPU remains the
default. Both paths use the same checks and state selection. Only the device
workspace and handle persist across solves. Each call transfers the current
matrices and returns the eigenpairs and Cholesky factor.

Use a fresh build directory or a clean source tree when changing compiler
flags. With the [CPU build settings](openmx4.md#build-with-gnu-and-open-mpi)
in `CC`, `FC` and `LIB`, and the CUDA toolkit in `CUDA_HOME`, run from the
repository root with one GPU visible to the process. On Arm, add
`-Dnosse` to `CC` for the portable Krylov implementation.

```sh
make -C openmx4.0/source openmx test-lno FC="$FC" CUDA_GRID=1 \
  NVCC="$CUDA_HOME/bin/nvcc" NVCCFLAGS="-O3 -arch=native -Xcompiler=-fPIC" \
  CC="$CC -DOPENMX_USE_CUDA -I$CUDA_HOME/include" \
  LIB="-L$CUDA_HOME/lib64 -lcusolver -lcudart $LIB"
exe=openmx4.0/source/openmx
OPENMX_LNO_BACKEND=cuda openmx4.0/source/test-lno cuda
CUDA_VISIBLE_DEVICES="" OPENMX_LNO_BACKEND=cuda openmx4.0/source/test-lno cpu
```

For ordinary runs, set `OPENMX_LNO_BACKEND=cuda` to request the device.
A runtime failure disables CUDA for the remaining local solves in that
calculation. Check the per-rank counts of accepted CUDA and LAPACK solves
and spectral reductions. An absent summary provides no evidence of GPU use.

The two device paths are independent. Omit `CUDA_GRID=1` for a solver-only
build. For grid operations alone, omit `-DOPENMX_USE_CUDA` and `-lcusolver`.
Set the target architecture explicitly when compiling without access to
the target GPU.

`OPENMX_GRID_BACKEND=cuda` requests Hamiltonian quadrature and density
contraction on one MPI rank with a single visible GPU. The grid path
handles one, two or four fields for unpolarized, collinear or noncollinear
calculations. It requires uncontracted orbitals stored in single precision
and CDDF disabled. All fields share orbitals and directed overlaps at
fixed geometry. The kernels accumulate in double precision. The host adds
the potential only after receiving every field. Partial sums can change
roundoff and the SCF trajectory. An unsupported configuration or a failed
device operation switches the grid calculation to the CPU for that geometry.
Check each `<Grid>` line for positive `cuda_h` and `cuda_d` counts and
`fallback=0`. The two counts can differ because OpenMX also computes a
final density. To check the spin channels, run the v1 standard `bcc-fe`
and `gaas-soc` inputs twice with the same executable, enabling only
`--grid-cuda` on the second run. Compare the SCF history, spin and site
moments as well as energy and forces. These checks isolate the grid path.

For a numerical check on the fixed silicon input, use the same executable
and database twice in new directories. The direct measurement command
requires one rank. It rejects fallback for every requested backend.

```sh
input=openmx4.0/work/Si8-LNO.dat
data=openmx4.0/DFT_DATA19
unset OPENMX_LNO_BACKEND OPENMX_GRID_BACKEND
python3 tools/openmx_performance.py measure cpu --exe "$exe" --input "$input" --data "$data" --threads 8
python3 tools/openmx_performance.py measure gpu --exe "$exe" --input "$input" --data "$data" --threads 8 --lno-cuda --grid-cuda
```

Check the input and database against [v1](../benchmarks/v1.json). Compare
the converged grid, energy, forces, spin and site moments using the case
tolerances. Run this before changing either the database or the outputs.

```sh
PYTHONPATH=tools python3 - <<'PYTHON'
from pathlib import Path
import openmx_catalog as catalog
import openmx_results as results
from openmx_input import OpenMXInput

case, _ = catalog.case_definition(catalog.definition("v1"), "silicon-lno",
                                  Path("openmx4.0/DFT_DATA19"))
runs = []
for folder in map(Path, ("cpu", "gpu")):
    doc = OpenMXInput.read(folder / "input.dat")
    if catalog.normalized_input(doc) != case["normalized"]:
        raise ValueError("input mismatch")
    run = results.read_run(folder)
    results.check_state(run, case["state"])
    runs.append(run)
comparison = results.compare(*runs, case["tolerances"])
print(comparison)
raise SystemExit(comparison["status"] != "passed")
PYTHON
```

To isolate the grid contribution, keep `--lno-cuda` on both sides and
toggle only `--grid-cuda`. Use the same executable and check every pair.
Keep each side's backend selection fixed across repetitions. For scaling
it must also match between sides. A historical GPU record without a
backend selection can still serve as a numerical reference.

Peak RSS measures host memory. The CPU and GPU runs exercise different
devices and cannot establish a source speedup over upstream. Keep them
separate from the fixed CPU comparisons.

## GPU comparison

The v1 GPU cases compare two GPU runs on the same host.
Unmodified 4.0.1 delegates eligible matrix products to
[NVBLAS](https://docs.nvidia.com/cuda/nvblas/index.html). Both executables
link the same libraries. The fork uses CUDA grid kernels for all three
cases and cuSOLVER for the silicon DC-LNO case.
The ratio describes the complete programs with these backends. It cannot
isolate GPU acceleration relative to a CPU run.

Use one NVIDIA GPU on Linux and the same compiler and math libraries in
two clean trees, `REF` and `NEW`. Start with the [CUDA build settings](#optional-cuda-check)
and a dynamically linked OpenBLAS. Keep NVBLAS before the CPU BLAS.
For a GNU toolchain, the following selects identical link dependencies
even where the executable makes no direct calls to a library.

```sh
unset NVBLAS_CONFIG_FILE OPENMX_LNO_BACKEND OPENMX_GRID_BACKEND
export CC="$CC -I$CUDA_HOME/include -DOPENMX_USE_CUDA"
export LIB="-L$CUDA_HOME/lib64 -Wl,--no-as-needed -lnvblas -lcusolver -lcudart -Wl,--as-needed $LIB"
for tree in "$REF" "$NEW"; do
  make -C "$tree/openmx4.0/source" openmx CC="$CC" FC="$FC" LIB="$LIB" \
    CUDA_GRID=1 NVCC="$CUDA_HOME/bin/nvcc" NVCCFLAGS="-O3 -arch=sm_90 -Xcompiler=-fPIC"
done
```

The example targets Hopper. Adjust the architecture for the device.
Only the fork implements the two OpenMX CUDA switches.
[Record both builds](#record-the-builds) with the same exported variables,
then run one case per directory. All use one MPI rank. The standard
cases use four threads, and silicon uses eight.

```sh
gpu_case() {
  python3 tools/openmx_suite.py run "$1" "gpu-$2" --case "$2" --gpu \
    --baseline "$REF/openmx4.0/source/openmx" --candidate "$NEW/openmx4.0/source/openmx"
  python3 tools/openmx_suite.py report "gpu-$2"
  python3 tools/openmx_suite.py analyze "gpu-$2"
}
gpu_case large silicon-lno
gpu_case standard bcc-fe
gpu_case standard gaas-soc
```

Each upstream run must include a GPU dispatch of double-precision matrix
multiplication. NVBLAS may run smaller operations on the CPU. Its dispatch
trace is enabled on both sides and its overhead is included. Every fork
run must report successful CUDA execution for the requested paths, with
no fallback. The two individual standard cases do not qualify as a full
CPU standard comparison. The runner checks warm-up and measured pairs against the same
numerical limits and verifies the trace again on replay. The public record
contains GPU DGEMM counts in run order, starting with the warm-up.
Keep the configuration files and traces with the private study. Peak RSS
measures host memory. The device capacity gives no measure of peak VRAM use.

## Separate size, sampling and parallelism

Use [v2](../benchmarks/v2.json) for controlled diamond series. It pins
the parent catalog by digest and derives each input from
[DIA8_DC.dat](../openmx4.0/work/DIA8_DC.dat). The calculation uses the
band solver, LDA, C5.0-s1p1, C_CA19, a 300 K electronic temperature
and 24 FFT points per conventional cell along each axis. Atomic sites
are translated by whole lattice vectors. Each input has a separate
checksum. Both versions use the same runner and scientific checks.

| v2 set | Variable | Held fixed |
| --- | --- | --- |
| size | 8, 16, 32, 64, 128, 256 atoms | 2³ mesh, 1 × 8 |
| kmesh | 2³, 4³, 8³, 12³, 16³ meshes | 8 atoms, 1 × 8 |
| scaling | 1, 4, 16, 64 workers | 64 atoms, 2³ mesh |

Start with a plan. Supply the same build and data arguments as for
[standard](#measure-and-replay) when running these studies.

```sh
python3 tools/openmx_suite.py plan size --version v2
python3 tools/openmx_suite.py plan kmesh --version v2
python3 tools/openmx_suite.py plan scaling --version v2 --family openmp
```

Use `--family openmp` with either scaling catalog to measure the full
one-rank thread series. Omit it for the complete layouts, including
MPI and hybrid runs. For example, the 64-worker v2 layouts are 1 × 64,
64 × 1 and 16 × 4. Verify physical core availability and binding.
Use a fresh directory for each study. Replay reads the saved selection.

For size dependence, compare process peak RSS and time per SCF sample
at fixed parallelism. The cell shape changes and a fixed mesh in a
larger supercell samples a smaller Brillouin zone. These are workload
tests. Establish physical convergence separately. For k meshes, inspect
the actual irreducible point counts before attributing a change to cost
per point. Retain SCF counts and compare stage maxima separately because
timers can overlap. The development speedup over upstream uses the same
layout. Strong-scaling efficiency uses one build and a fixed input,
dividing the wall-time ratio by the worker-count ratio.

## Run the CPU workflow

Start with two **already obtained** source trees. Match the unmodified
4.0.1 source and candidate to the [registered source IDs](../benchmarks/published.json).
Set `REF` and `NEW` to the checkout roots, `REVISION` to the full registered
candidate commit, `DATA` to DFT_DATA19, and `STORE` to a persistent private
directory outside both trees. Use a separate working directory for each
study. Export the actual `CC` and `FC` commands including flags. Set `LIB`
and `MKLROOT` if needed. Use expanded options without shell substitutions.
Run both builds in the same CPU allocation and software environment.
The workflow checks all inputs, basis files and pseudopotentials in the
selected set before building and again before measurement. Use the
`plan` command below to check the data separately.
Set `PREVIOUS` to the full commit ID from which to inspect source changes.

```sh
python3 tools/openmx_suite.py focus --since "$PREVIOUS"
python3 tools/openmx_suite.py plan standard --data "$DATA"

run_study() {
  python3 tools/openmx_suite.py workflow "$@" \
    --upstream-source "$REF/openmx4.0/source" \
    --candidate-source "$NEW/openmx4.0/source" \
    --revision "$REVISION" --store "$STORE" --data "$DATA"
}

run_study standard paired --direct --export records > paired.json
run_study standard daily > daily.json
```

`focus` compares tracked CPU filenames to a full commit in the checkout
containing the tools. With a source archive, pass `--changed Force.c` or
another list of affected files. The suggestions always include standard.
Review indirect dependencies, then run selected cases with the same
function, for example `run_study size carbon --version v2 --case d64-k2`.
For MPI layouts, supply the [launcher](#measure-and-replay) as for `run`.

The workflow checks both source digests and stages only the corresponding
build inputs. It looks up each build by source, revision, build variables,
compiler information and CPU. It checks the binary digest and observed
toolchain again on reuse. Concurrent studies sharing a store wait for
the first writer of each object, then verify the saved result. Use a
separate study directory for each run. The store must support file locks
across all participating nodes. A changed runtime dependency can
invalidate a recipe. Investigate the change and use a separate store for a new stack.
To adopt a pre-existing verified upstream binary in this store, supply
`--upstream-build "$STORE/builds/$DIGEST/openmx"` on the first invocation.

- **Direct.** `--direct` measures both executables and retains the reference.
  Only a direct study can use `--export`. It writes compact records for
  [review and table generation](#update-the-public-table).
- **Daily.** Without `--direct`, the workflow looks for a compatible direct
  study. When one is available it runs only the candidate and records the
  original date and manifest digest. Otherwise it measures both builds.
- **Interrupted.** Repeat the same command with `--resume` and the original
  study directory. Keep the same arguments and environment. Completed
  measurements are checked before the next launch. Unrecorded attempts
  and interrupted processes can be retried. A changed input, modified
  record or failed scientific comparison requires investigation. Keep
  failed studies separate from new trials. `run` also accepts `--resume`
  with the original baseline arguments.

Each workflow produces JSON on standard output and a local `summary.md`
with links to the study manifest and environment. Check the exit status
and inspect the checks for each case. Keep these outputs private. Use
`python3 tools/openmx_suite.py analyze paired` to reanalyze direct studies,
adding `--reuse-upstream "$SAVED"` for a candidate-only study. Omit all
arguments to `analyze` to read the verified fixed-suite history.

The analysis separates atom count, basis dimension, full mesh size and
parallel layout. It reports SCF samples for each run and DFT seconds per
sample. Ranked stage times are maxima over ranks and can overlap. The
band exchange timer includes waiting and covers only that exchange when
a local profile provides it. An unknown timer carries no cost estimate.

## Profile a saved study

Use the original study directory to attribute elapsed time without
rerunning the solver. Each `profile` command replays the scientific checks.

```sh
python3 tools/openmx_suite.py profile paired
python3 tools/openmx_suite.py profile paired --side baseline
python3 tools/openmx_suite.py profile instrumented --kernels
```

The default side is the candidate. For a saved control, also supply
`--reuse-upstream "$SAVED"`. Use `--kernels` only for a study collected
with `--profile`. The toolkit ranks timers by the median of per-run
fractions, pairing the slowest rank's duration for each timer with the
wall time of the same repetition. The intervals can overlap.

Warm-ups are excluded. Ranking requires at least two measured runs and
matching SCF iteration counts at every step on the selected side. A
missing or zero interval omits that timer from the ranking. A failed
comparison or unavailable ranking carries a reason. The compact public
records lack the individual stage samples needed for this calculation.

To choose the next change, list each planned one-stage change in a JSON
file and pass it with `--proposals`.

```json
{"proposals": [{"id": "pair-grid", "stage": "Set_Hamiltonian",
                "method": "visit each atom pair once", "stage_speedup": 1.5}],
 "attempted": []}
```

Each proposal has exactly these four fields and an expected speedup of
its stage above one. The toolkit estimates the effect on every case that
measured the stage and lists the other proposals as `unmeasured`. The
top-level `ranked` list orders the proposals by the estimated effect on
the summed median wall time of the profiled cases. The estimates assume
that the timed stage lies on the critical path. Use them only to order
experiments, never as a result.

### Replan without replaying a study

For an instrumented comparison, save both sets of timers for both builds
in a single pass. Keep the resulting file with its study. Edit the proposal
list or add completed IDs to `attempted` before each new ranking.

```sh
python3 tools/openmx_suite.py profile instrumented --all > profiles.json
python3 tools/openmx_suite.py rank profiles.json --kernels --proposals plan.json
python3 tools/openmx_suite.py rank profiles.json --all --proposals plan.json
```

The four views share a checksum of the original study conditions.
`rank` reads summaries only. A single saved profile already selects its
side and timer family, so omit `--side`, `--kernels` and `--all` for that input.
An older single profile may lack the checksum. Check its origin separately.
Missing timers, unsuccessful cases and differences in SCF work remain visible.
An incomplete view returns status 1. Use the original study and its pinned
tools to verify any decision to adopt a change or publish a measurement.

## Record the builds

Use clean source trees at the two public revisions and the same
[compiler and library configuration](openmx4.md). Build each binary
separately. Keep the exact compiler settings in the build environment.
Export the actual make variables `CC` and `FC`, including flags, or pass
them via `--cc` and `--fc`. Set `REF` and `NEW` to the respective source
tree roots. Run the following from the checkout containing the tools.

```sh
for tree in "$REF" "$NEW"; do
  src="$tree/openmx4.0/source"
  python3 tools/openmx_suite.py record-build "$src/openmx" \
    --source "$src" --revision "$(git -C "$tree" rev-parse HEAD)"
done
```

A sidecar next to each executable binds its digest to the declared source
commit and the detected toolchain. Use a fresh binary and sidecar for each
build. The source ID is a build-time declaration. A binary digest cannot
prove that a particular source tree was clean or that all its objects were
rebuilt. Verify both before recording the build.

For the cumulative comparison, build `REF` at the exact
`references.upstream` commit in the [catalog](../benchmarks/v1.json).
Measure that unmodified OpenMX 4.0.1 executable directly against `NEW`
using the default `--reference upstream`. Use ordinary timing for both executables.
The upstream release lacks this fork's profiling counters.

Use `--reference stable` for a release comparison or `--reference before`
to isolate one change. Use `--reference-id` with a full commit ID to
select a later stable or pre-change build. Keep these studies separate.
Never infer cumulative gains by multiplying ratios across experiments.

## Measure and replay

Use a fresh destination on a quiet CPU allocation. Keep node type,
binding, math-library threads and the surrounding software stack fixed.
The default data directory is `openmx4.0/DFT_DATA19`.

```sh
python3 tools/openmx_suite.py run standard study \
  --baseline "$REF/openmx4.0/source/openmx" \
  --candidate "$NEW/openmx4.0/source/openmx"
python3 tools/openmx_suite.py report study
python3 tools/openmx_suite.py compare study later-study
```

Replace `standard` with a set name from the table. For scaling, supply
a launcher such as `--launcher 'mpiexec -n {ranks}'` inside an allocation
that supports it. The launcher must start one Python worker per rank,
preserve the MPI environment and expose rank IDs. The workers measure
the solver processes. Single-rank measurements start the binary directly.
For a diagnosis, add `--case` with one catalog name or use `--profile`
in a separate directory. Diagnostic counters change the workload.
Keep their timing series separate.

The runner interleaves the builds, reversing the order after every pair.
It checks even the discarded warm-ups. Keep each study together with
its inputs, environments, manifests, outputs and process measurements.
Replay reads these files without launching OpenMX. Cross-study comparison
pairs the candidates from two compatible studies in measurement order.
It cannot eliminate drift between sessions.

All commands emit JSON. For a run or report, exit 0 denotes agreement
within the configured limits, 1 denotes a regression or incomplete
comparison and 2 denotes an invalid request or record. Read the per-case
status. A failed numerical check suppresses timing ratios for that case.
A cost regression retains the scientifically comparable measurements.

## Reuse an upstream measurement

Keep direct studies on persistent, owner-only storage outside the checkout.
Set `STORE` to a private directory. The [reference tool](../tools/openmx_reference.py)
checks the original CPU source tree against the registered revision and
the executable against the direct study. It retains CPU sources and
build rules, the binary and its build record, and the selected inputs,
numerical outputs and measurements for replay. Keep the matching PAO
and VPS database available separately.

```sh
python3 tools/openmx_reference.py study --destination "$STORE" \
  --source "$REF/openmx4.0/source" --baseline "$REF/openmx4.0/source/openmx"
```

The JSON result identifies `sources/<source_id>`,
`builds/<binary_sha256>/openmx` and
`studies/<conditions_sha256>/<manifest_sha256>` under `STORE`.
The condition key includes the baseline build, catalog and inputs,
case selection, layouts and environment IDs. Repeated measurements
share the binary and source tree. An incomplete comparison returns
exit 1 when retained and is ineligible for reuse.

For daily checks, set `SAVED` to the retained study directory and
record the new candidate build. Only the candidate runs.

```sh
python3 tools/openmx_suite.py run standard daily --reuse-upstream "$SAVED" \
  --candidate "$NEW/openmx4.0/source/openmx"
python3 tools/openmx_suite.py report daily --reuse-upstream "$SAVED"
```

Replay verifies the original files and repeats the scientific checks.
The report records `candidate-only`, the upstream date and the original
manifest digest. Separate sessions cannot control for transient system
load. Treat these ratios as diagnostics. Only direct studies are eligible
for the public archive. Reuse requires the same recorded platform, build
conditions, runtime configuration, case selection, inputs and data.
The CPU, compiler versions, flags and versions of detected linked
libraries must be known. Check any unobserved runtime settings separately.

After an environment change or before publishing a performance result,
measure both executables again in one allocation. Use the retained
executable with `--baseline` if its build and dependencies still match.
Otherwise rebuild the reference and retain the new study separately.

## Interpret the checks

- Require normal termination, SCF convergence at every step, the intended
  ordered species, spin branch and FFT grid. Compare energies per cell
  (Ha), maximum component differences in forces (Ha/Bohr), stresses
  (Ha/Bohr³) when requested, total spin and site spin vectors (μB).
  EF also requires geometric convergence, residual forces within the
  input criterion and final coordinates within tolerance (Å).
- These are reproducibility checks on printed output. A target spin window
  and site moments cannot rule out all metastable states. Inspect occupations
  and symmetry where relevant. Test [parameter convergence](../skills/openmx-convergence/SKILL.md)
  and [energy derivatives](../openmx4.0/tests/README.md#force-and-stress-checks)
  independently. A corrected odd grid may legitimately disagree with the
  original code. Preserve that result as an invalid timing comparison.
- Compare median wall times over complete launches. Inspect individual
  paired ratios, ranges and median absolute deviations. A reversal in the
  faster side is evidence of variability. One smoke pair gives no estimate
  of repeatability. The v1 cost alarms flag increases above 10% in wall
  time or 5% in process peak RSS. These are screening thresholds. Repeat
  a marginal case on an independent allocation.
- DFT time per SCF sample divides the largest rank's reported DFT time by
  the total number of SCF samples. It includes work outside the inner loop.
  Stage timers can overlap. Peak RSS in KiB is the largest solver-process
  peak across ranks. Summing peaks would not yield simultaneous node use.

## Inspect the environment and publish a summary

Environment IDs refer to content-addressed JSON. The collector retains
recognized CPU and topology fields, selected build options, linked or
bundled software, placement controls and observations of running processes.
A linked library is distinct from a library observed in a process mapping.
Neither observation counts calls. CPU activity and masks are sampled.
Runtime helper threads can contribute. Unsupported information is
`unknown`. Review comparable builds and allocation conditions individually
when measurements are missing. The suites default to CPU execution. The
[GPU comparison](#gpu-comparison) additionally verifies device use.

```sh
python3 tools/openmx_archive.py study
python3 tools/openmx_report.py
python3 tools/openmx_report.py --check
```

The [exporter](../tools/openmx_archive.py) replays each study and selects
typed fields. Smoke and standard require the full set. Other sets
allow a single catalog case with `--case`. Partial studies retain
their layout series and appear separately in the results. Register new public revisions in
[published.json](../benchmarks/published.json) before export. Each key
is a full public commit ID. Its value is the `source_sha256` from
`python3 tools/openmx_suite.py source-id --source "$NEW/openmx4.0/source"`
on that revision's clean CPU tree. Inspect the build inputs first.
The digest covers source names and contents, headers and make rules.
A documentation change alone leaves it unchanged. The catalog references
are already recognized as baselines. Review the compact record and any new
environment document. Keep local run directories, raw logs, command lines
and machine identifiers outside the published archive. The tables include
regressions and unavailable comparisons from the checked records.

## Update the public table

The results page retains direct comparisons against unmodified 4.0.1
as the fork evolves. For each workload, layout and environment, a run of
the current solver takes precedence, including a slowdown or a failed check.
Until it is measured, the previous comparison stays visible with the label
**Previous build**, its date and the measured revision. Only the current
solver can satisfy the standard publication check. Size, k-point and
parallel series are linked from the page and listed in the detailed report.

Each ratio uses the two executables within a single study. Atom counts
and orbital counts describe the input basis before
spin multiplicity. The memory capacity is the operating system's
reported total. Only identified library providers are listed alongside
the table. The linked environment record includes unknown fields.

A single valid point appears in the table alone. For two or more points,
the plot uses the same wall-time medians as the direct tables for each
environment, date and binary pair. Both logarithmic axes use
the same scale. A point on the line marked 2× represents a development
time of half the upstream time. Cases without a valid ratio remain in
the table and have no plotted point.

Selection is independent for each workload, layout and environment.
Selection treats otherwise identical CPU environments as the same when
their reported memory rounds to the same MiB. The materials tables and
plots use the same convention for grouping individual cases. Each
pair retains its exact environment ID. No times or memory measurements
are pooled. In a grouped table, follow the system name to the measurement
record and the environment links to the full metadata.

The archive records dates without times. On a date with several eligible
builds, the last revision listed in the [source registry](../benchmarks/published.json)
breaks the tie. This choice is independent of performance and does not
establish the order of runs within a day. When a material has one valid
comparison and rejected attempts in the same daily group, the Checks
column links to those attempts. Multiple valid measurements stay visible,
as do failures without a valid comparison. Unmeasured processors are omitted. If no current
standard study exists, the page says so. The [measurement history](../benchmarks/history/README.md)
retains earlier revisions, diagnostics and supplementary comparisons.
An invalid case has no timing ratio.

Regenerate all three documents after changing the solver, build rules or records.
Run `python3 tools/openmx_report.py --check` before publishing.
For a performance claim, repeat both builds' measurements in the same
allocation and run `python3 tools/openmx_report.py --require-upstream`.
This check requires current tables and a complete direct standard study.
Slower cases and cost alerts remain visible.

After editing [the change summary](../HIGHLIGHTS.md), review the text and
links and update the approved file digest in the [generator](../tools/openmx_report.py).
Render the Markdown with the GitHub Pages version of Jekyll and run
`python3 tools/openmx_report.py --check-html rendered/index.html` on the
result. Confirm that only the intended page is present. The publishing
source is the `docs` directory on `develop`. Its [configuration](_config.yml)
selects the generated Markdown page. No client-side scripts are required.
