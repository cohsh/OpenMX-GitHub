# OpenMX agent skills

These skills accompany an unofficial CPU fork of OpenMX. Each directory
contains one portable `SKILL.md` with a name, description and task-specific
instructions. The skills are optional. Calculations and checks run directly
from the source tree without an AI client.

Run `python3 tools/check_skill_links.py` from the repository root to
list the available tasks and check their local links. The checker expects
single-line name and description fields and inline Markdown links.
It works offline and does not check external websites.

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
