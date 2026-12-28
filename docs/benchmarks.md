# Reproduce a CPU benchmark

Use this fork's [suite runner](../tools/openmx_suite.py) from the repository
root. It can measure an unmodified OpenMX 4.0.1 executable as a reference.
Only use detailed counters when both builds provide them. The
[results index](../BENCHMARKS.md) links to the individual measurements.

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
with `--reference upstream`. Use ordinary timing for both executables.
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
python3 tools/openmx_suite.py run standard study --reference upstream \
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
when measurements are missing. The suites use CPU execution only.

```sh
python3 tools/openmx_archive.py study
python3 tools/openmx_report.py
python3 tools/openmx_report.py --check
```

The [exporter](../tools/openmx_archive.py) replays the complete set and
selects typed fields. Register new public revisions in
[published.json](../benchmarks/published.json) before export. The catalog
references are already recognized. Review the compact record and any new
environment document. Keep local run directories, raw logs, command lines
and machine identifiers outside the published archive. The tables include
regressions and unavailable comparisons from the checked records.

## Update the public table

The same report command writes the repository index and, after a complete
standard comparison, a one-page summary. The summary
uses the latest unprofiled standard study for each reference. An invalid
case retains its reason and has no timing ratio. The index links to
previous studies and diagnostic runs.

After editing [the change summary](../HIGHLIGHTS.md), review the text and
links and update the approved file digest in the [generator](../tools/openmx_report.py).
Render the Markdown with the GitHub Pages version of Jekyll and run
`python3 tools/openmx_report.py --check-html rendered/index.html` on the
result. Confirm that only the intended page is present. The publishing
source is the `docs` directory on `develop`. Its [configuration](_config.yml)
selects the generated Markdown page. No client-side scripts are required.
