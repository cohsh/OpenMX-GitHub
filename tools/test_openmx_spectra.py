"""Independent numeric and structural checks for OpenMX spectral tables."""

import unittest
from xml.etree import ElementTree as ET

from openmx_spectra import bands, densities, plot_svg


class SpectrumTests(unittest.TestCase):
    def test_path_breaks_and_guide(self):
        guide = [f"1 {v}" for v in range(-5, 6)]
        lines = guide + ["", "0 -2", "1 -1", "", "1 0.8", "2 1.0",
                         "", "0 -1", "1 0.2", "", "1 2", "2 3"]
        summary, curves = bands(lines)
        self.assertEqual(summary["energy_range_eV"], [-2, 3])
        self.assertEqual(summary["bands"], 2)
        self.assertEqual(summary["points_per_segment"], [2, 2])
        self.assertEqual(summary["segments_spanning_zero"], 1)
        root = ET.fromstring(plot_svg("band", summary, curves))
        self.assertEqual(len(root.findall("{http://www.w3.org/2000/svg}polyline")), 4)

    def test_spin_down_density_and_integral(self):
        summary, curves = densities(["-1 4 -3 0 0", "0 2 -1 3 2", "1 1 0.5 4.5 2.25"])
        self.assertEqual(summary["nearest_sample_to_zero"], [0, 2, 1, 3, 2])
        self.assertEqual(curves[0][-1][2], -0.5)
        root = ET.fromstring(plot_svg("pdos", summary, curves))
        self.assertEqual(len(root.findall("{http://www.w3.org/2000/svg}polyline")), 2)

    def test_scalar_dos(self):
        summary, curves = densities(["# energy density integral", "1 2D0 0", "2 2 2"])
        self.assertIsNone(summary["nearest_sample_to_zero"])
        self.assertEqual(curves[0][0][1], 2)

    def test_invalid_tables(self):
        for rows in ([], ["0 NaN", "1 2"], ["1 2", "0 0"],
                     ["0 1", "1 2", "", "0 1", "2 3"]):
            with self.assertRaises(ValueError):
                bands(rows)
        for rows in (["0 2 4", "0 3 5"], ["0 1 0", "1 inf 1"],
                     ["0 2 0", "1 3 1 4 5"], ["0 1", "1 1"]):
            with self.assertRaises(ValueError):
                densities(rows)


if __name__ == "__main__":
    unittest.main()
