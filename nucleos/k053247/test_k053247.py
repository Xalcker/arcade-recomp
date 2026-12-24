"""Pruebas del K053246/K053247 común (nucleos/k053247).

    python -m unittest discover -s nucleos/k053247 -p "test_*.py"

Compilan `test_k053247.c` con `k053247.c` (hace falta un compilador de C: clang, gcc o cc; sin él, se saltan).
"""
import os
import shutil
import subprocess
import tempfile
import unittest

AQUI = os.path.dirname(os.path.abspath(__file__))


class Nucleo(unittest.TestCase):
    def test_pruebas_en_c(self):
        cc = shutil.which("clang") or shutil.which("gcc") or shutil.which("cc")
        if not cc:
            self.skipTest("sin compilador de C")
        with tempfile.TemporaryDirectory() as tmp:
            exe = os.path.join(tmp, "test_k053247" + (".exe" if os.name == "nt" else ""))
            subprocess.run([cc, "-std=c99", "-Wall", "-Wextra", "-Werror", "-O1", "-o", exe,
                            os.path.join(AQUI, "test_k053247.c"), os.path.join(AQUI, "k053247.c")], check=True)
            r = subprocess.run([exe], capture_output=True, encoding="utf-8")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertRegex(r.stdout, r"\d+ comprobaciones, 0 fallos")


if __name__ == "__main__":
    unittest.main()
