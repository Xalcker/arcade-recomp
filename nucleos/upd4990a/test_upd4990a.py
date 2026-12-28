"""Pruebas del reloj uPD4990A (nucleos/upd4990a).

    python -m unittest discover -s nucleos/upd4990a -p "test_*.py"

Compilan `test_upd4990a.c` con `upd4990a.c` (hace falta un compilador de C: clang, gcc o cc; sin él, se saltan).
"""
import os
import re
import shutil
import subprocess
import tempfile
import unittest

AQUI = os.path.dirname(os.path.abspath(__file__))


class Nucleo(unittest.TestCase):
    def test_como_lo_usa_la_bios(self):
        cc = shutil.which("clang") or shutil.which("gcc") or shutil.which("cc")
        if not cc:
            self.skipTest("sin compilador de C")
        with tempfile.TemporaryDirectory() as tmp:
            exe = os.path.join(tmp, "test_upd4990a" + (".exe" if os.name == "nt" else ""))
            subprocess.run([cc, "-std=c99", "-Wall", "-Wextra", "-Werror", "-O1", "-D_CRT_SECURE_NO_WARNINGS", "-o", exe,
                            os.path.join(AQUI, "test_upd4990a.c"), os.path.join(AQUI, "upd4990a.c")], check=True)
            r = subprocess.run([exe], capture_output=True, encoding="utf-8", errors="replace")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertIn("upd4990a: ok", r.stdout)


class Licencia(unittest.TestCase):
    """El port de MAME conserva su aviso BSD-3-Clause."""

    def test_aviso(self):
        for nombre in ("upd4990a.c", "upd4990a.h"):
            with open(os.path.join(AQUI, nombre), encoding="utf-8") as f:
                texto = re.sub(r"\s*\n\s*\*\s*", " ", f.read())
            self.assertIn("BSD-3-Clause", texto, nombre)
            self.assertIn("Curt Coder, hap", texto, nombre)


if __name__ == "__main__":
    unittest.main()
