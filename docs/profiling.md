# Profiling and comparing OpenMX CPU runs

[Prepare the Python tools](benchmarks.md#prepare-the-python-tools) before
running paired benchmarks. Use tools from the same checkout. Run commands at the
repository root, using fresh directories and an execution environment
that permits the indicated process layout.

See [measured examples](profile-results.md) for numerical differences,
the cost of enabling the counters and a repeated eight-rank comparison.

## Compare two executables

Choose the observable and absolute error limits before collecting times.
Build both revisions using the same [toolchain](openmx4.md), numerical
libraries and optimization flags. Record the revisions, compiler versions,
hardware, thread affinity and database release with the results.
The following limits illustrate the syntax for a fixed-geometry calculation.

```sh
python3 tools/openmx_benchmark.py run methane-pairs \
  --baseline ./openmx-base --candidate ./openmx-new \
  --input openmx4.0/work/Methane.dat --data openmx4.0/DFT_DATA19 \
  --threads 4 --warmup-pairs 1 --pairs 3 --top 5 \
  --energy-tol 1e-9 --force-tol 1e-8
python3 tools/openmx_benchmark.py report methane-pairs
```

The [benchmark driver](../tools/openmx_benchmark.py) launches each
executable directly with one MPI rank on Linux or macOS. It alternates
the order across pairs, including warm-up. The first measured pair above
therefore runs the candidate first. The input must use `MD.Type Nomd`
and must be usable without restart files. Do not pass an MPI launcher.
The driver sets `OMP_NUM_THREADS` and passes `-nt`. It defaults
`OMP_DYNAMIC` to `FALSE` and `MKL_NUM_THREADS` to 1 when unset.
Explicitly control threading for any other library in both cases.

Each run keeps its own input, stdout, system output and process metrics.
The manifest records SHA-256 checksums of the input template, executables,
selected PAO and VPS files and measurement evidence. Keep the entire
benchmark directory for replay. The report command checks the saved
evidence and recomputes the comparisons without launching OpenMX.
Checksums identify the files used. They cannot establish how a binary
was built or whether the chosen electronic state is appropriate.

- A complete pair needs explicit convergence at each reported step,
  matching inputs, matching FFT grids and final structures, final
  energies, timing and memory measurements. Every requested numerical
  tolerance must be met, including in the warm-up. Warm-up timings are
  excluded from performance statistics.
- The energy tolerance applies to the whole system in Ha. Optional
  `--force-tol` and `--stress-tol` apply to individual components in
  Ha/Bohr and Ha/Bohr³. `--spin-tol` uses the total Mulliken spin moment
  in Bohr magnetons. Check local moments separately.
- A missing measurement or failed process gives `incomplete`. A numerical
  mismatch gives `failed` and suppresses the performance summary. These
  outcomes exit with code 1. Invalid requests exit with code 2.
- Optional `--max-wall-ratio` and `--max-rss-ratio` limit the **candidate
  median divided by the baseline median**. Exceeding either gives
  `failed` with the numerical checks and cost comparison retained.
  The speedup field `baseline_over_candidate` uses the inverse ratio.
  No cost limit is imposed by default.

Use the observed variation in repeated runs of a single executable to
choose performance limits. Inspect `timing_order_reversals` and the
ranges of the individual pair ratios before interpreting the medians.
A cost threshold is an operational check, not a statistical test.

## Capture a detailed profile

Enable profiling with `--profile` on `measure` or `run` only for builds
that support it. For an unmodified distribution, use the ordinary time
table and external measurements. For example, use a separate diagnostic
run to investigate a slower configuration.

```sh
python3 tools/openmx_performance.py measure diamond --exe ./openmx-new \
  --input openmx4.0/work/Cdia.dat --threads 4 --profile
python3 tools/openmx_performance.py profile diamond --top 5
python3 tools/openmx_results.py show diamond
```

The supplied Cdia input enables band dispersion and DOS but sets
`level.of.fileout 0`. The three grid output kernels therefore have zero
calls. To isolate grid output, derive a separate diagnostic input and
measure both builds with the same settings. Omit `--top` to see idle
kernels. Give the relocated input its original database explicitly.

```sh
python3 tools/openmx_input.py derive openmx4.0/work/Cdia.dat cdia-grid.dat \
  --set level.of.fileout=1
python3 tools/openmx_performance.py measure diamond-grid --exe ./openmx-new \
  --input cdia-grid.dat --data openmx4.0/DFT_DATA19 --threads 4 --profile
python3 tools/openmx_performance.py profile diamond-grid
```

For MPI, set `OPENMX_PROFILE=1` in the environment of the OpenMX
processes launched by the system MPI launcher. The host rank selects the
mode for the communicator. Use one `input.dat`, a matching merged `.out`
and a single `run.std` containing the host's output for each run.
The CLI, C API and standard regression driver share the instrumentation.
Keep an external elapsed time with its own scope for MPI launches.
Without direct measurement metadata, external wall time and RSS are
null. For a comparison of builds, match MPI and OpenMP counts and use
`openmx_results.py compare` with the required tolerances on each pair.
NEB image calculations and force or stress consistency checks retain
their separate diagnostic behavior. The extra profile is off by default.
Use ordinary runs for the final measurement of a performance change.

The [timing writer](../openmx4.0/source/Output_CompTime.c) appends a
versioned block to the timing table. The [reader](../tools/openmx_profile.py)
checks rank order, consistent fields and agreement with the printed
extrema. Version 2 also declares the number of fields in each category
to detect entries missing across all ranks. The standard time table
keeps its original rounding. The reader uses full precision when a
matching detailed profile is present.
`profile` summarizes all ranks, including idle ones. `show` preserves the
individual observations in rank order. A lone `.out` can be inspected,
but the SCF status stays unknown and the command returns 1.

| Observation | Interpretation |
| --- | --- |
| `Elapsed.Time.` | Maximum elapsed time in the OpenMX calculation interval. Final log merging and process shutdown occur later. |
| `wall_seconds` | Direct process launch through completion, including startup and I/O. |
| `peak_rss_kib` | External high-water mark of the directly launched process from `wait4`. |
| `rss_kib` | Each process's lifetime high-water mark at named checkpoints, in KiB. Unsupported or unsampled values are null. |
| `cache_bytes` | Maximum retained band vector and overlap buffer allocation on that rank. Other solver workspace is excluded. |

The RSS checkpoints follow startup, input, initialization, truncation,
DFT and output. `ForceStart` and `ForceEnd` sample the process peak
inside DFT. A repeated checkpoint holds the last observation.
API and regression calls can share a process. A later case can inherit
an earlier high-water mark. Checkpoint differences cannot measure all
allocations in an interval. Summing rank peaks does not give a simultaneous
node peak.

## Attribute a change

Compare identical physical and numerical settings. The ordinary stage
table reports rank extrema. The detail block adds full timing precision,
call counts and rank-local values. Several scopes overlap.

- `readfile` includes [species initialization](../openmx4.0/source/SetPara_DFT.c)
  and radial Fourier transforms. Its cost depends on the species, basis
  and availability of restart tables. Use fresh directories for every
  timing pair, including warm-ups. Test [restart compatibility](../openmx4.0/tests/README.md#radial-transform-restarts)
  separately. The two-center stages `Set_OLP_Kin`, `Set_Nonlocal` and
  `Set_ProExpn_VNA` also evaluate spherical Bessel functions. Compare
  those stages as the number of neighbor pairs increases at fixed basis.
  Orbital and nonlocal projector samples are shared across pairs within
  each call. A change in species count or radial grid can affect setup
  even if the neighbor count is unchanged.
- To investigate peak RSS in repeated two-center calculations, use
  `methane-ef` with the same geometry steps and SCF histories. Compare
  thread counts in separate runs. The complex scratch arrays scale with
  the selected shells, projector count and active workers. Array sizes
  in the memory report describe one worker and exclude pointer tables.
  Use the measured process peak for the overall memory comparison.
- `DFT` includes multiple stages. `Others` is the per-rank difference
  between the DFT interval and its recorded stages, computed before
  reduction. Rank extrema in different rows may occur on different ranks.
- `Diagonalization` can include density construction and postprocessing.
  Compare `Band_Assemble`, `Band_OverlapSolve`, `Band_HamiltonianSolve`,
  `Band_Transform` and `Band_BackTransform` to isolate solver work.
  Calls count entries on each process. One distributed solve appears on
  each participating rank. Check the [band reuse cases](../openmx4.0/tests/README.md#band-reuse-and-mpi-layout).
- For conventional divide and conquer, `DC_Exchange` measures the
  first- and second-neighbor matrix transfers. `DC_Clusters` covers
  local assembly, transforms, diagonalization and storage of local states.
  `DC_Weights` projects pole residues onto the overlap.
  `DC_Occupations` includes the electron-count search and reductions.
  `DC_Density` includes energy-weighted densities and the bond energy.
  A DOS pass also visits the clusters and records output in `DC_DOS`.
  These intervals measure elapsed time on each rank across its OpenMP
  team. Compare the same solver and output settings.

  The following counters partition the timed atom loops of the busiest
  worker in each `DC_Clusters` call. Selection uses total time spent in
  the loops, so all six intervals come from the same worker in a call.
  The worker may change between calls. Compare the sum on one rank with
  the parent on that rank. The difference includes scheduling and team
  overhead and cannot isolate waiting.

  | Interval | Work |
  | --- | --- |
  | `DC_Basis` | Orbital offsets, overlap construction or cache lookup and rank selection |
  | `DC_Assemble` | Local storage and Hamiltonian assembly |
  | `DC_Project` | Transformation to the retained overlap basis |
  | `DC_Eigensolve` | Projected eigenproblem, checks and any retries |
  | `DC_BackTransform` | Restoration of the first-shell rows |
  | `DC_Store` | Saving local states and releasing cluster scratch space |

  Calls count rank-local passes with at least one participating atom.
  A collinear pass can solve two spin channels per atom. No point-group
  reduction is assumed for these timings. The local neighborhoods and
  spin-dependent matrix elements can differ between atoms.

- `Band_DensityMatrix` covers the state sums and their projection onto
  periodic images. It includes workspace allocation and excludes
  occupation weighting and MPI reduction. One call projects one spin
  block, including partial densities for molecular-orbital guides.
  A spinor projection uses three blocks. Compare ranks with the same
  state distribution and distinguish this work from `Set_Density_Grid`.
  The ordered-pair projection distributes central atoms across threads.
  A one-atom cell has no parallel work along this axis, even with many
  periodic images. Check a larger cell before drawing scaling conclusions.
- `Set_Density_Grid` maps the density matrix onto real-space points.
  Compare time per SCF iteration at fixed grid size and basis. Changing
  the thread count or point grouping can change the order of partial
  sums. Check forces and site moments as well as total energy.
- For `Set_Hamiltonian`, compare `Hamiltonian_Setup`, `Hamiltonian_Potential`,
  `Hamiltonian_Integrate` and `Hamiltonian_Exit` on the same rank.
  `Hamiltonian_Entry` measures the barrier before the stage clock starts.
  The exit barrier includes waiting for other ranks. Integration includes
  transfers when the orbital grid runs on a device.
  For the CPU row pairs, test both odd and even orbital counts. The
  v1 standard GaAs and BCC Fe inputs exercise 13 and 22 orbitals per
  atom, respectively. Check the integration time per call separately
  from total wall time, which can vary with SCF convergence and I/O.
- Within the potential, `Potential_XC`, `Potential_Map`, `Potential_Fields`,
  `Potential_Combine` and `Potential_Transfer` separate XC evaluation, the
  D-to-B copy, neutral-atom and external fields, summation and the B-to-C
  transfer. The `XC_` counters include calls from energy, stress and output
  routines. Compare their call counts before interpreting the totals.
- In reciprocal-space mixing, `Mix_Pulay` includes the residual Gram
  matrix, collective reduction and coefficient solve. `Mix_Advance` tracks
  history movement. Inspect `Mix_Weights`, `Mix_Residual`, `Mix_Update`,
  `Mix_Inverse` and `Mix_Output` for the remaining grid work. Potential
  mixing also uses these counters inside Hamiltonian construction.
  For consecutive Pulay steps, only inner products with the newest
  residual need updating. The retained triangle contains local products
  before MPI reduction. A new grid, a Kerker step or a change of history
  layout requires a full rebuild. Check the SCF trajectory as well as
  `Mix_Pulay` time because BLAS reduction order can change.
- `Band_Pack` times local packing and unpacking. `Band_Redistribute`
  includes packing, exchange and reconstruction on a distributed grid.
  `Band_Exchange` is nested in redistribution. Its calls cover a count
  exchange or a pair of index and value transfers. These times include
  waiting and cover only this communication path.
- `Band_Path` and `Band_DOS` measure the conventional band dispersion
  and band DOS calls in DFT. These times fall within `Others`.
- `Output_Density`, `Output_Veff` and `Output_Vhart` cover the calls inside
  `OutData` when grid output is enabled. They include communication,
  formatting and file operations. Inspect the
  [eight-rank GaAs comparison](band-performance.md#eight-mpi-ranks-with-two-openmp-threads-each)
  for a case where the changes in output and DFT times differed.

### Diagnose force calculations

Inspect the `Force` stage first. Use the following counters from
[Force.c](../openmx4.0/source/Force.c) to locate expensive terms on
the same rank. A short run with low symmetry helps distinguish a
fast calculation from a missing contribution.

| Counter | Scope |
| --- | --- |
| `Force_Setup` | Initial workspace and first-neighbor density matrices |
| `Force_Atomic` | Atomic density and partial core corrections on the grid |
| `Force_Kinetic` | Kinetic derivatives and applicable local projector terms |
| `Force_Grid` | Orbital gradients integrated against the local potential |
| `Force_VNA` | Neutral-atom potential, including the selected grid or projector path |
| `Force_Overlap` | Overlap derivatives with the energy density matrix |
| `Force_Nonlocal` | Nonlocal projector derivatives |
| `Force_CoreHole` | Optional core-hole penalty |
| `Force_Barrier` | Three explicit waits inside the force interval |

The counters cover selected regions. The entry barrier precedes the
force interval. Waits within a kernel count towards that kernel.
Additional work such as the dual Hubbard correction falls outside
the named regions. Comparing the individual rank times can reveal
which ranks did the work and which arrived early at a barrier.

For `scf.ProExpn.VNA on`, [the projector driver](../openmx4.0/source/force_projector.c)
reports five counters **inside** `Force_VNA`. `Force_VNA_Prepare` includes
projector weights, `Force_VNA_Remote` includes communication and work
on received endpoints, and `Force_VNA_Local` covers local endpoints.
`Force_VNA_Exchange` gathers the blocks for each projector center and
`Force_VNA_Center` accumulates the remaining neighbor pairs.

For a triangular pair sum, the local endpoint loop can also accumulate
the force on the projector center. Both endpoints and the center must
belong to the same rank, with reciprocal neighbor entries for all three
periodic images. Each endpoint contributes one derivative using the
density block in the center's neighbor order. The reverse visit transposes
the orbital indices. Each thread stores three sums per local atom.
On-site terms, pairs spanning ranks and solvers that require both pair
orders retain the separate center calculation.

Changing the MPI partition can therefore shift work between
`Force_VNA_Local` and `Force_VNA_Center`. Compare the enclosing
`Force_VNA` interval and check the [forces at fixed density](force-performance.md#local-projector-reuse).

When [DFT](../openmx4.0/source/DFT.c) requests both forces and stress
with neutral projectors enabled, the nonmagnetic and collinear paths
with uncontracted orbitals accumulate the neutral stress contribution
inside the local and remote force counters. A shorter `Stress` interval
alone can therefore reflect a shift in accounting. Compare total wall
time and the sum of `Force` and `Stress` on each rank. Exclude nested
counters from this sum. Standalone stress calls still compute the term
independently.

With more threads than local atoms, the neutral endpoint loop splits
each atom's neighbors into contiguous ranges. Partial forces are added
in range order. Changing the team size can change rounding. The
[orbital kernels](../openmx4.0/source/force_vna.c) use runtime AVX2
selection on x86-64 with glibc and compiler support for `target_clones`.
Other builds use the portable implementation.

For a change in either path, check [derivatives](../openmx4.0/tests/README.md#force-and-stress-checks)
before interpreting a timing difference. If independent SCF histories
differ, [replay both force routines](../openmx4.0/tests/README.md#compare-forces-at-fixed-electronic-state)
on the same electronic state. Keep the original comparison in the report.

### Atomic Hartree quadrature

For the atomic Hartree term (`UH0`), compare the same geometry and
stress setting. With stress enabled, [the quadrature](../openmx4.0/source/eh0.c)
runs during `Stress`. The energy stage then applies the saved local
contributions after the core term. Without stress, `Total_Energy` includes
the quadrature. Compare wall time and the sum of `Force`, `Stress` and
`Total_Energy` on each rank. Summing separate rank maxima can overstate
the cost.

Each rank integrates once per ordered species pair, on-site flag and
exact distance. Equal distances can be common in a crystal and rare
after a displacement. Each periodic image retains its direction and
the reverse neighbor uses its own distance. The sorted keys and integrals
are released after the evaluation. Check peak RSS as the neighbor count
grows. The per-atom timers cover projection and accumulation, excluding
the shared quadrature.

Compare the fixed diamond size series with a displaced system or
`methane-ef`. Use the [Hartree checks](../openmx4.0/tests/README.md#atomic-hartree-checks)
to distinguish a timing shift from a change in the energy or its derivatives.

## Measure scaling

For a strong-scaling experiment use the same build, database and input.
Change one parallel dimension at a time and keep binding explicit.

```sh
python3 tools/openmx_performance.py compare --pair small1 large1 \
  --pair small2 large2 --scaling --top 5
```

The worker count is MPI ranks times OpenMP threads. For each available
clock, the efficiency estimate divides the ratio of medians by the
worker-count ratio. Use `input.dat` in every run. The tool checks the
recorded executable digests when present. For externally launched runs,
verify the executable and data files independently. Report SCF counts,
placement and any change of numerical state alongside the estimate.
