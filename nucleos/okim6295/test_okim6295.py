"""Pruebas del OKI MSM6295 (nucleos/okim6295).

    python -m unittest discover -s nucleos/okim6295 -p "test_*.py"

Compilan `test_okim6295.c` con `okim6295.c` (hace falta un compilador de C: clang, gcc o cc; sin él, se saltan).
"""
import os
import re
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
            exe = os.path.join(d, "test_okim6295" + (".exe" if os.name == "nt" else ""))
            subprocess.run([cc, "-std=c99", "-Wall", "-Wextra", "-Werror", "-O1", "-D_CRT_SECURE_NO_WARNINGS", "-o", exe,
                            os.path.join(AQUI, "test_okim6295.c"), os.path.join(AQUI, "okim6295.c")], check=True)
            r = subprocess.run([exe], capture_output=True, encoding="utf-8", errors="replace")
            self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
            self.assertIn("okim6295: ok", r.stdout)


class Licencia(unittest.TestCase):
    def test_aviso_completo(self):
        with open(os.path.join(AQUI, "okim6295.c"), encoding="utf-8") as f:
            texto = re.sub(r"\s*\n\s*\*\s*", " ", f.read())
        for fragmento in ("BSD-3-Clause", "Mirko Buffoni, Aaron Giles", "Andrew Gardner, Aaron Giles",
                          "Redistribution and use in source and binary forms", "retain the above copyright notice",
                          "Neither the name of the copyright holder nor the names of its contributors",
                          'THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"'):
            self.assertIn(fragmento, texto)


if __name__ == "__main__":
    unittest.main()
