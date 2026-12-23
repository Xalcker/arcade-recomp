"""Pruebas del remuestreador «lofi» (nucleos/remuestreo).

    python -m unittest discover -s nucleos/remuestreo -p "test_*.py"

Compilan `test_lofi.c` con `lofi.c` (hace falta un compilador de C: clang, gcc o cc; sin él, se saltan). Que la mezcla salga
muestra a muestra como la de MAME se comprueba con las ROM, en `placas/cps1/tests/test_cps1.py`.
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
            exe = os.path.join(d, "test_lofi" + (".exe" if os.name == "nt" else ""))
            cmd = [cc, "-std=c99", "-Wall", "-Wextra", "-Werror", "-O1", "-D_CRT_SECURE_NO_WARNINGS", "-o", exe,
                   os.path.join(AQUI, "test_lofi.c"), os.path.join(AQUI, "lofi.c")]
            if os.name != "nt":
                cmd.append("-lm")
            subprocess.run(cmd, check=True)
            r = subprocess.run([exe], capture_output=True, encoding="utf-8", errors="replace")
            self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
            self.assertIn("lofi: ok", r.stdout)


class Licencia(unittest.TestCase):
    def test_aviso_completo(self):
        with open(os.path.join(AQUI, "lofi.c"), encoding="utf-8") as f:
            texto = re.sub(r"\s*\n\s*\*\s*", " ", f.read())
        for fragmento in ("BSD-3-Clause", "Olivier Galibert", "Redistribution and use in source and binary forms",
                          "retain the above copyright notice",
                          "Neither the name of the copyright holder nor the names of its contributors",
                          'THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"'):
            self.assertIn(fragmento, texto)


if __name__ == "__main__":
    unittest.main()
