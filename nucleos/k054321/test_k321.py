"""Pruebas del K054321 común (nucleos/k054321).

    python -m unittest discover -s nucleos/k054321 -p "test_*.py"

Compilan `test_k321.c` con `k321.c` (hace falta un compilador de C: clang, gcc o cc; sin él, se saltan).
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
    def test_pruebas_en_c(self):
        cc = compilador()
        if not cc:
            self.skipTest("sin compilador de C")
        with tempfile.TemporaryDirectory() as tmp:
            exe = os.path.join(tmp, "test_k321" + (".exe" if os.name == "nt" else ""))
            orden = [cc, "-std=c99", "-Wall", "-Wextra", "-Werror", "-O1", "-o", exe,
                     os.path.join(AQUI, "test_k321.c"), os.path.join(AQUI, "k321.c")]
            if os.name != "nt":
                orden.append("-lm")
            subprocess.run(orden, check=True)
            r = subprocess.run([exe], capture_output=True, encoding="utf-8")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertRegex(r.stdout, r"\d+ comprobaciones, 0 fallos")


class Licencia(unittest.TestCase):
    def test_los_archivos_llevan_el_aviso_bsd(self):
        for nombre in ("k321.c", "k321.h"):
            with open(os.path.join(AQUI, nombre), encoding="utf-8") as f:
                texto = f.read()
            self.assertIn("BSD 3-Clause License. Copyright (c) Olivier Galibert.", texto, nombre)
            self.assertIn("THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS", texto, nombre)


if __name__ == "__main__":
    unittest.main()
