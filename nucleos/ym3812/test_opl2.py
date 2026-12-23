"""Pruebas del generador de sonido del YM3812 (nucleos/ym3812).

    python -m unittest discover -s nucleos/ym3812 -p "test_*.py"

Compilan `test_opl2.c` (hace falta un compilador de C: clang, gcc o cc; sin él, se saltan).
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
    def test_las_muestras_son_las_de_ymfm(self):
        cc = compilador()
        if not cc:
            self.skipTest("sin compilador de C")
        with tempfile.TemporaryDirectory() as tmp:
            exe = os.path.join(tmp, "test_opl2" + (".exe" if os.name == "nt" else ""))
            subprocess.run([cc, "-std=c99", "-Wall", "-Wextra", "-Werror", "-O2", "-D_CRT_SECURE_NO_WARNINGS", "-o", exe]
                           + [os.path.join(AQUI, n) for n in ("test_opl2.c", "opl2.c")], check=True)
            r = subprocess.run([exe], capture_output=True, encoding="utf-8", errors="replace")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertIn("opl2: ok", r.stdout)


class Licencia(unittest.TestCase):
    """El aviso BSD-3-Clause de ymfm tiene que seguir completo en el archivo que es su port."""

    def test_el_aviso_sigue_entero(self):
        with open(os.path.join(AQUI, "opl2.c"), encoding="utf-8") as f:
            texto = f.read()
        for trozo in ("BSD 3-Clause License", "Copyright (c) 2021, Aaron Giles",
                      "Redistribution and use in source and binary forms", "THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS"):
            self.assertIn(trozo, texto)


if __name__ == "__main__":
    unittest.main()
