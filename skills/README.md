# OpenMX agent skills

These skills accompany an unofficial CPU fork of OpenMX. Each directory
contains one portable `SKILL.md` with a name, description and task-specific
instructions. The skills are optional. Calculations and checks run directly
from the source tree without an AI client.

Run `python3 tools/check_skill_links.py` from the repository root to
list the available tasks and check local files and section links offline.
Use single-line name and description fields, inline Markdown links and
plain headings starting with `#`. The checker skips fenced examples and
external websites.

## Choose a task

Start with the most specific guide. Each guide links to the relevant
source, examples or manual sections. Commands assume the checkout root.
[Prepare the benchmark dependency](../docs/benchmarks.md#prepare-the-python-tools)
before paired studies, archive replay or the full Python test suite.

| Task | Guides | Command-line entry point |
| --- | --- | --- |
| Check a compiler and MPI configuration | [Build](openmx-build/SKILL.md) | [Build diagnostic](../tools/openmx_build.py) with `--json` |
| Adapt an example and check the database | [Input](openmx-input/SKILL.md), [basis](openmx-basis/SKILL.md) | [Input](../tools/openmx_input.py) with `check` or `derive` |
| Investigate electronic convergence | [SCF](openmx-scf/SKILL.md), [magnetism](openmx-magnetism/SKILL.md) | [SCF](../tools/openmx_scf.py) with `--diagnose` or `--history` |
| Converge a numerical parameter | [Convergence](openmx-convergence/SKILL.md) | [Sweep](../tools/openmx_convergence.py) with `plan` or `compare` |
| Check forces, stress or dynamics | [Geometry](openmx-geometry/SKILL.md), [MD](openmx-md/SKILL.md) | [Results](../tools/openmx_results.py) with `show` or `consistency` |
| Analyze electronic states | [Analysis](openmx-analysis/SKILL.md), [Wannier](openmx-wannier/SKILL.md), [transport](openmx-transport/SKILL.md) | [Spectra](../tools/openmx_spectra.py) for converted band, DOS and PDOS tables |
| Investigate a regression | [Development](openmx-development/SKILL.md), [validation](openmx-validation/SKILL.md) | [Results](../tools/openmx_results.py) with `compare` |
| Measure a code change or replay a fixed study | [Performance](openmx-performance/SKILL.md), [validation](openmx-validation/SKILL.md#review-a-fixed-benchmark) | [Suites](../tools/openmx_suite.py) with `plan standard`, `run` or `report` |
| Diagnose a bottleneck or test one structure | [Profiling](openmx-performance/SKILL.md#diagnose-a-slow-run) | [Performance](../tools/openmx_performance.py) or [paired benchmark](../tools/openmx_benchmark.py) |

A normal process exit, a converged electronic state and a converged
observable are separate checks. Even a reproducible energy can correspond
to an unintended state. Verify composition, boundary conditions, magnetic
order and the physical assumptions behind the observable.

## Use the skills

Open a trusted checkout at the revision you intend to study. Choose a
directory by reading its description. You can ask either client to read that
file for a single task. For project discovery, link selected directories
into the client's project skill location. The following example runs from
the repository root in a POSIX shell.

```sh
skill=openmx-scf
for destination in .agents/skills .claude/skills
do
    mkdir -p "$destination"
    link="$destination/$skill"
    if [ ! -e "$link" ] && [ ! -L "$link" ]; then
        ln -s "../../skills/$skill" "$link"
    fi
done
```

Keep discovery links local. A link follows updates in the checkout and
leaves a single source for each skill. If symbolic links are unavailable,
use the file directly. Consult the discovery guides for
[Codex](https://developers.openai.com/codex/skills/) and
[Claude Code](https://code.claude.com/docs/en/skills).

## Match the distribution

Use the skill and supporting files from the same revision. For an official
source archive, locate the corresponding `source` and `work` directories
and consult the manual for that release. Resolve links to fork tools and
documentation against the skill's original checkout. Inspect available
targets before using fork-specific commands.

When changing a source entry point or diagnostic, update its consumers
and the relevant skill in the same series. Keep physical methods and
test implementations in the source tree. Link to maintained procedures
instead of embedding copies.

## Verify the tools

Keep the Python modules together and [prepare the pinned toolkit](../docs/benchmarks.md#prepare-the-python-tools).
Use the following command to check readers, input generation and failure
handling without an OpenMX installation.

```sh
python3 -m unittest discover -s tools -p 'test_openmx_*.py'
```

The [CPU regression guide](../openmx4.0/tests/README.md) covers compiled
checks and comparison with a working installation. Keep run outputs in
fresh directories. Specify the target accuracy in the units of the
reported observable and inspect any missing data before drawing conclusions.
