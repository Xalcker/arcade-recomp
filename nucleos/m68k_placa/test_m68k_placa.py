"""Compila y corre test_m68k_placa.c: los tiempos del 68000 de MAME y el paso entre el código generado y la placa.

    python -m unittest discover -s nucleos/m68k_placa

Hace falta clang, gcc o cc (sin compilador se salta). No usa ninguna ROM.
"""
import os
import shutil
import subprocess
import tempfile
import unittest

AQUI = os.path.dirname(os.path.abspath(__file__))
NUCLEOS = os.path.dirname(AQUI)


class M68kPlaca(unittest.TestCase):
    def test_tiempos_y_salidas_del_codigo_generado(self):
        cc = shutil.which("clang") or shutil.which("gcc") or shutil.which("cc")
        if not cc:
            self.skipTest("sin compilador de C")
        with tempfile.TemporaryDirectory() as d:
            exe = os.path.join(d, "prueba" + (".exe" if os.name == "nt" else ""))
            cmd = [cc, "-std=c99", "-Wall", "-Wextra", "-O1", "-D_CRT_SECURE_NO_WARNINGS", "-o", exe]
            for carpeta in (os.path.join(AQUI, "pruebas"), AQUI, os.path.join(NUCLEOS, "m68k"), os.path.join(NUCLEOS, "m68k_irq")):
                cmd += ["-I", carpeta]
            cmd += [os.path.join(AQUI, "test_m68k_placa.c"), os.path.join(NUCLEOS, "m68k", "m68k.c"),
                    os.path.join(NUCLEOS, "m68k_irq", "m68k_irq.c")]
            c = subprocess.run(cmd, capture_output=True, encoding="utf-8", errors="replace")
            self.assertEqual((c.returncode, c.stderr.strip()), (0, ""), c.stderr)
            r = subprocess.run([exe], capture_output=True, encoding="utf-8", errors="replace", timeout=60)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)


if __name__ == "__main__":
    unittest.main()
