"""Check the geometry of the logarithmic wall-time comparison."""

import unittest
from xml.etree import ElementTree as ET

from openmx_scatter import scatter


class ScatterTests(unittest.TestCase):
    def test_decades_and_reference_lines(self):
        figure = scatter([(dict(baseline=x, candidate=y), str(i))
                          for i, (x, y) in enumerate(((1, 1), (10, 1), (1, 10)))])
        root = ET.fromstring(figure)
        points = {tuple(float(p.get(axis)) for axis in ("cx", "cy"))
                  for p in root.findall("{*}circle")}
        self.assertEqual(len(points), 3)
        xs, ys = zip(*points)
        self.assertAlmostEqual(max(xs) - min(xs), max(ys) - min(ys), delta=0.01)
        self.assertEqual([p.text for p in root.findall("{*}text") if p.text.endswith("×")],
                         ["1×", "2×", "5×", "10×"])
        self.assertEqual(scatter([]), "")
        with self.assertRaises(ValueError):
            scatter([(dict(baseline=0, candidate=1), "invalid")])
