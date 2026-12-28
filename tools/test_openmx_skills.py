"""Offline checks for links between OpenMX guides."""

import io
import tempfile
import unittest
from contextlib import redirect_stderr, redirect_stdout
from pathlib import Path

from check_skill_links import check, heading_ids


class SkillTests(unittest.TestCase):
    def test_headings_outside_examples(self):
        text = """# SCF steps
~~~sh
## Not a heading
~~~
````text
```
# Also hidden
````
## SCF steps
### Compare k-points! ###
"""
        self.assertEqual(heading_ids(text), {"scf-steps", "scf-steps-1", "compare-k-points"})

    def test_section_links(self):
        with tempfile.TemporaryDirectory(dir=".") as folder:
            root = Path(folder).resolve()
            guide = root / "skills" / "example" / "SKILL.md"
            guide.parent.mkdir(parents=True)
            index = root / "skills" / "README.md"
            index.write_text("[Guide](example/SKILL.md)\n## Tasks\n", encoding="utf-8")
            guide.write_text("""---
name: example
description: Inspect a sample calculation.
---
# Input
[Local](#input) and [index](../README.md#%74asks)
```
[Example](missing.md)
```
""", encoding="utf-8")
            errors = io.StringIO()
            with redirect_stdout(io.StringIO()), redirect_stderr(errors):
                self.assertEqual(check(root), 0)
                index.write_text("[Guide](example/SKILL.md)\n## Workflows\n", encoding="utf-8")
                self.assertEqual(check(root), 1)
            self.assertIn("missing heading", errors.getvalue())


if __name__ == "__main__":
    unittest.main()
