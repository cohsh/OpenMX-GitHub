"""List OpenMX skills and verify their local references in this checkout."""

import re
import sys
from pathlib import Path
from urllib.parse import unquote, urlsplit

ROOT = Path(__file__).resolve().parents[1]
LINK = re.compile(r"\[[^\]]+\]\(([^)]+)\)")


def prose(text):
    """Exclude fenced examples from headings and inline link checks."""
    fence = None
    for line in text.splitlines():
        if fence:
            if fence.fullmatch(line):
                fence = None
            continue
        opening = re.match(r" {0,3}(`{3,}|~{3,})", line)
        if opening:
            marker = opening[1]
            fence = re.compile(r" {0,3}" + marker + r"+\s*")
        else:
            yield line


def heading_ids(text):
    """Generate fragment IDs for plain ATX headings used by the guides."""
    ids = set()
    for line in prose(text):
        match = re.match(r" {0,3}#{1,6}\s+(.+)", line)
        if match:
            title = re.sub(r"\s+#+$", "", match[1].strip())
            base = re.sub(r"[^\w -]", "", title.lower()).replace(" ", "-")
            name = base
            index = 0
            while name in ids:
                index += 1
                name = f"{base}-{index}"
            ids.add(name)
    return ids


def check(root=ROOT):
    failures = []
    skills = root / "skills"
    entries = sorted(skills.glob("*/SKILL.md"))
    if not entries:
        failures.append("No skills found.")
    index = set()
    headings = {}
    for path in sorted(skills.rglob("*.md")):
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
        links = LINK.findall("\n".join(prose(text)))
        if path == skills / "README.md":
            index.update(links)
        for link in links:
            url = urlsplit(link)
            if url.scheme == "https":
                continue
            relative = Path(unquote(url.path))
            target = (path.parent / relative).resolve() if url.path else path.resolve()
            if (url.scheme or url.netloc or relative.is_absolute()
                    or root not in target.parents or not target.is_file()):
                failures.append(f"{path.relative_to(root)} has an invalid link to {link}")
            elif url.fragment and target.suffix.lower() == ".md":
                if target not in headings:
                    headings[target] = heading_ids(target.read_text(encoding="utf-8"))
                if unquote(url.fragment) not in headings[target]:
                    failures.append(f"{path.relative_to(root)} links to a missing heading at {link}")
    for entry in entries:
        if entry.relative_to(skills).as_posix() not in index:
            failures.append("Missing skill index entry for " + entry.parent.name)
    for failure in failures:
        print(failure, file=sys.stderr)
    return int(bool(failures))


if __name__ == "__main__":
    sys.exit(check())
