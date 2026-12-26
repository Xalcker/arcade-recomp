"""Pruebas del generador de sonido de Namco (nucleos/namco_wsg).

    python -m unittest discover -s nucleos/namco_wsg -p "test_*.py"

Compilan `test_namco_wsg.c` con `namco_wsg.c` (hace falta un compilador de C: clang, gcc o cc; sin él, se saltan).
"""
import os
import shutil
import subprocess
import tempfile
import unittest

AQUI = os.path.dirname(os.path.abspath(__file__))


def compilador():
    return shutil.which("clang") or shutil.which("gcc") or shutil.which("cc")


class Nucleo(unittest.TestCase):
    def test_en_c(self):
        cc = compilador()
        if not cc:
            self.skipTest("sin compilador de C")
        with tempfile.TemporaryDirectory() as d:
            exe = os.path.join(d, "test_namco_wsg" + (".exe" if os.name == "nt" else ""))
            subprocess.run([cc, "-std=c99", "-Wall", "-Wextra", "-Werror", "-O1", "-D_CRT_SECURE_NO_WARNINGS", "-o", exe,
                            os.path.join(AQUI, "test_namco_wsg.c"), os.path.join(AQUI, "namco_wsg.c")], check=True)
            r = subprocess.run([exe], capture_output=True, encoding="utf-8", errors="replace")
            self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
            self.assertIn("namco_wsg: ok", r.stdout)


if __name__ == "__main__":
    unittest.main()
