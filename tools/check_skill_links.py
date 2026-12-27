"""List OpenMX skills and verify their local references in this checkout."""

import re
import sys
from pathlib import Path
from urllib.parse import unquote, urlsplit

ROOT = Path(__file__).resolve().parents[1]
SKILLS = ROOT / "skills"
LINK = re.compile(r"\[[^\]]+\]\(([^)]+)\)")


def check():
    failures = []
    entries = sorted(SKILLS.glob("*/SKILL.md"))
    if not entries:
        failures.append("No skills found.")
    index = SKILLS / "README.md"
    links = set(LINK.findall(index.read_text(encoding="utf-8")))
    for entry in entries:
        if entry.relative_to(SKILLS).as_posix() not in links:
            failures.append("Missing skill index entry for " + entry.parent.name)
    for path in sorted(SKILLS.rglob("*.md")):
        text = path.read_text(encoding="utf-8")
        if path.name == "SKILL.md":
            header = text.split("---", 2)
            fields = {}
            if len(header) == 3 and not header[0]:
                for line in header[1].splitlines():
                    key, _, value = line.partition(":")
                    fields[key] = value.strip()
            name = path.parent.name
            if fields.get("name") != name or not fields.get("description"):
                failures.append("Check skill metadata in " + name)
            else:
                print(name, fields["description"], sep="  ")
        for link in LINK.findall(text):
            url = urlsplit(link)
            if url.scheme == "https":
                continue
            relative = Path(unquote(url.path))
            target = (path.parent / relative).resolve()
            if (url.scheme or url.netloc or relative.is_absolute()
                    or ROOT not in target.parents or not target.is_file()):
                failures.append("{} has an invalid link to {}".format(path.relative_to(ROOT), link))
    for failure in failures:
        print(failure, file=sys.stderr)
    return int(bool(failures))


if __name__ == "__main__":
    sys.exit(check())
