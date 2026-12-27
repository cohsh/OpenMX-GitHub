"""Check the shared JSON contract for numerical and data errors."""

import io
import json
import unittest
from contextlib import redirect_stdout

from openmx_cli import json_main, number


class OutputTests(unittest.TestCase):
    def report(self, value, error_exit=1):
        capture = io.StringIO()
        with redirect_stdout(capture):
            code = json_main(lambda: (dict(sample=number(value)), 0), error_exit)
        return code, json.loads(capture.getvalue())

    def test_fortran_exponent(self):
        self.assertEqual(self.report("2d-1"), (0, dict(sample=0.2)))

    def test_invalid_number(self):
        for value in ("1_2", "1D999", "nan", "*****"):
            code, report = self.report(value, error_exit=2)
            self.assertEqual(code, 2)
            self.assertEqual(report["status"], "invalid")
            self.assertTrue(report["error"])


if __name__ == "__main__":
    unittest.main()
