"""Pruebas del generador de sonido de Namco (nucleos/namco_wsg).

    python -m unittest discover -s nucleos/namco_wsg -p "test_*.py"

Compilan `test_namco_wsg.c` y `test_wsg_salida.c` con el núcleo (hace falta un compilador de C: clang, gcc o cc; sin él, se saltan).
"""
import os
import shutil
import subprocess
import tempfile
import unittest

AQUI = os.path.dirname(os.path.abspath(__file__))
REMUESTREO = os.path.join(os.path.dirname(AQUI), "remuestreo")


def compilador():
    return shutil.which("clang") or shutil.which("gcc") or shutil.which("cc")


class Nucleo(unittest.TestCase):
    def en_c(self, nombre, *fuentes):
        cc = compilador()
        if not cc:
            self.skipTest("sin compilador de C")
        with tempfile.TemporaryDirectory() as d:
            exe = os.path.join(d, nombre + (".exe" if os.name == "nt" else ""))
            subprocess.run([cc, "-std=c99", "-Wall", "-Wextra", "-Werror", "-O1", "-D_CRT_SECURE_NO_WARNINGS", "-I", REMUESTREO, "-o", exe,
                            os.path.join(AQUI, "test_%s.c" % nombre), *fuentes], check=True)
            r = subprocess.run([exe], capture_output=True, encoding="utf-8", errors="replace")
            self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
            self.assertIn(nombre + ": ok", r.stdout)

    def test_el_chip(self):
        self.en_c("namco_wsg", os.path.join(AQUI, "namco_wsg.c"))

    def test_la_salida(self):
        self.en_c("wsg_salida", os.path.join(AQUI, "namco_wsg.c"), os.path.join(AQUI, "wsg_salida.c"), os.path.join(REMUESTREO, "lofi.c"))


if __name__ == "__main__":
    unittest.main()
