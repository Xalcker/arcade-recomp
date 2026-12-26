"""Pruebas del OKI MSM5205 (nucleos/msm5205).

    python -m unittest discover -s nucleos/msm5205 -p "test_*.py"

Compilan `test_msm5205.c` con `msm5205.c` (hace falta un compilador de C: clang, gcc o cc; sin él, se saltan).
"""
import os
import shutil
import subprocess
import tempfile
import unittest

AQUI = os.path.dirname(os.path.abspath(__file__))


class Nucleo(unittest.TestCase):
    def test_en_c(self):
        cc = shutil.which("clang") or shutil.which("gcc") or shutil.which("cc")
        if not cc:
            self.skipTest("sin compilador de C")
        with tempfile.TemporaryDirectory() as d:
            exe = os.path.join(d, "test_msm5205" + (".exe" if os.name == "nt" else ""))
            subprocess.run([cc, "-std=c99", "-Wall", "-Wextra", "-Werror", "-O1", "-D_CRT_SECURE_NO_WARNINGS", "-o", exe,
                            os.path.join(AQUI, "test_msm5205.c"), os.path.join(AQUI, "msm5205.c")] + ([] if os.name == "nt" else ["-lm"]), check=True)
            r = subprocess.run([exe], capture_output=True, encoding="utf-8", errors="replace")
            self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
            self.assertIn("msm5205: ok", r.stdout)


if __name__ == "__main__":
    unittest.main()
