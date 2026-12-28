"""Check the rendered benchmark table against its Markdown source."""

import re
from xml.etree import ElementTree as ET

from openmx_cli import require


def check_page(rendered, source):
    # Only the Markdown body is transformed by the publishing service.
    head = source.split("{::nomarkdown}\n", 1)[1].split("{:/nomarkdown}", 1)[0].strip()
    text = rendered.strip()
    require(text.startswith(head) and text.endswith("</body></html>"), "unexpected page header or footer")
    # Compare complete inline figures before validating the surrounding prose.
    figures = re.findall(r"<svg .*?</svg>", source, re.S)
    require(re.findall(r"<svg .*?</svg>", text, re.S) == figures, "unexpected benchmark plot")
    for figure in figures:
        source = source.replace("{::nomarkdown}\n"+figure+"\n{:/nomarkdown}", "")
        text = text.replace(figure, "")
    body = text[len(head):-len("</body></html>")]
    require("<!" not in body and "<?" not in body, "unexpected markup")
    try:
        tree = ET.fromstring("<body>"+body+"</body>")
    except ET.ParseError as exc:
        raise ValueError("invalid benchmark page structure") from exc
    tags = "body h2 h3 p strong code ul li div table thead tbody th td tr".split()
    links = re.findall(r"\]\((https://[^)]+)\)", source)
    require([a.get("href") for a in tree.iter("a")] == links, "unexpected page links")
    for node in tree.iter():
        if node.tag == "a":
            require(list(node.attrib) == ["href"], "unexpected link attribute")
        elif node.tag in ("th", "td"):
            require(node.attrib in ({}, {"style": "text-align: right"}), "unexpected cell formatting")
        elif node.tag == "div":
            require(node.attrib == {"tabindex": "0"}, "unexpected table container")
        else:
            require(node.tag in tags and not node.attrib, "unexpected page element")
    for level in (2, 3):
        expected = re.findall("^"+"#"*level+" (.+)$", source, re.M)
        require([h.text for h in tree.iter("h"+str(level))] == expected, "unexpected headings")
    expected = source.split("{:/nomarkdown}", 1)[1].split("{::nomarkdown}", 1)[0]
    expected = re.sub(r"^\| -+[^\n]*|^#{2,3} |^- |^</?div[^>]*>", "", expected, flags=re.M)
    expected = re.sub(r"\[([^]]+)\]\(https://[^)]+\)", r"\1", expected)
    expected = expected.replace("**", "").replace("`", "").replace("|", "")
    require(tree.find(".//tbody/tr") is not None, "empty table")
    require("".join("".join(tree.itertext()).split()) == "".join(expected.split()), "unexpected page text")
