"""Pruebas del K054539 común (nucleos/k054539).

    python -m unittest discover -s nucleos/k054539 -p "test_*.py"

Compilan `test_k539.c` con `k539.c` (hace falta un compilador de C: clang, gcc o cc; sin él, se saltan).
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
    @classmethod
    def setUpClass(cls):
        cls.cc = compilador()
        if not cls.cc:
            raise unittest.SkipTest("sin compilador de C")
        cls.dir = tempfile.TemporaryDirectory()
        cls.exe = os.path.join(cls.dir.name, "test_k539" + (".exe" if os.name == "nt" else ""))
        orden = [cls.cc, "-std=c99", "-Wall", "-Wextra", "-Werror", "-Wno-unknown-pragmas", "-O1", "-o", cls.exe,
                 os.path.join(AQUI, "test_k539.c"), os.path.join(AQUI, "k539.c")]
        if os.name != "nt":
            orden.append("-lm")
        subprocess.run(orden, check=True)

    @classmethod
    def tearDownClass(cls):
        cls.dir.cleanup()

    def test_pruebas_en_c(self):
        r = subprocess.run([self.exe], capture_output=True, encoding="utf-8")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertRegex(r.stdout, r"\d+ comprobaciones, 0 fallos")


class Licencia(unittest.TestCase):
    def test_los_archivos_llevan_el_aviso_bsd(self):
        for nombre in ("k539.c", "k539.h"):
            with open(os.path.join(AQUI, nombre), encoding="utf-8") as f:
                texto = f.read()
            self.assertIn("BSD 3-Clause License. Copyright (c) Olivier Galibert.", texto, nombre)
            self.assertIn("THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS", texto, nombre)


if __name__ == "__main__":
    unittest.main()
