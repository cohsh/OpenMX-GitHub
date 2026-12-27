"""Exercise the compiled DosMain with independent two-atom spectra."""

import struct
import subprocess
import tempfile
import unittest
from pathlib import Path

BINARY = Path(__file__).resolve().parents[1] / "source" / "DosMain"
HEADER = """N 2
Nspin 1
Erange -0.5 0.5
Kgrid 1 1 1
atomnum 2
<WhatSpecies
0 0
WhatSpecies>
SpeciesNum 1
<Spe_Total_CNO
1
Spe_Total_CNO>
MaxL 0
<Spe_Num_CBasis
1
Spe_Num_CBasis>
ChemP 0
"""
SAMPLED = """irange 0 3
<Eigenvalues
0 0 0 -0.5 -0.25 0 0.25
0 0 0 -0.5 -0.25 0 0.25
Eigenvalues>
"""


class TableTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory(dir=".")
        self.addCleanup(temp.cleanup)
        self.work = Path(temp.name)

    def convert(self, header, data, replies, name=None):
        (self.work / "test.Dos.val").write_text(header, encoding="ascii")
        (self.work / "test.Dos.vec").write_bytes(data)
        run = subprocess.run([str(BINARY), "test.Dos.val", "test.Dos.vec"],
                             input=replies.encode("ascii"), cwd=str(self.work),
                             stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        if name is None:
            self.assertGreater(run.returncode, 0)
            return
        self.assertEqual(run.returncode, 0, run.stderr)
        output = self.work / ("test." + name)
        return [list(map(float, row.split())) for row in output.read_text().splitlines()]

    def test_constant_projections(self):
        # Grid spacing is 0.25 Ha. The mirrored channel has positive weight.
        data = b"".join(struct.pack("3i2f", 0, 0, 0, 1, weight)*4 for weight in (2, 4))
        for mode, tag in [(6, "NEGF"), (7, "Gaussian")]:
            header = f"mode {mode}\n" + HEADER + SAMPLED
            total = self.convert(header, data, "1\n", "DOS."+tag)
            atom = self.convert(header, data, "2\n2\n", "PDOS."+tag+".atom2")
            self.assertEqual(len(atom), 4)
            for i, row in enumerate(atom):
                self.assertGreater(row[1], 0)
                self.assertLess(row[2], 0)
                self.assertEqual(row[3:], [0.5*i, 1.0*i])
                self.assertEqual(total[i][3:], [0.75*i, 1.25*i])
        self.convert(header, data[:-1], "1\n")
        self.convert(header, data, "2\n0\n")

    def test_selected_local_spectrum(self):
        # Only the second atom carries weight. Both file layouts describe
        # one zero-energy state with a two-to-one projection ratio.
        results = []
        for nc in (0, 1):
            header = f"mode 5\nNonCol {nc}\n" + HEADER
            if nc:
                header += "<SpinAngle\n0 0\n0 0\nSpinAngle>\n"
            data = ""
            for atom in (1, 2):
                w = atom-1
                if nc:
                    data += f"<AN{atom}\n1 1\n0 0 0 {2*w} {w}\nAN{atom}>\n"
                else:
                    for spin in (0, 1):
                        key = f"AN{atom}AN{spin}"
                        data += f"<{key}\n1\n0 0 {(2-spin)*w}\n{key}>\n"
            table = self.convert(header, data.encode("ascii"), "1.0\n2\n2\n", "PDOS.Gaussian.atom2")
            self.assertEqual(table[0][3:], [0, 0])
            for integral, target in zip(table[-1][3:], [2.0, 1.0]):
                self.assertAlmostEqual(integral, target, delta=1e-4)
            results.append(table)
        self.assertEqual(results[0], results[1])


if __name__ == "__main__":
    unittest.main()
