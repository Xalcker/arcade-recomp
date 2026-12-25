"""Compila y corre test_bus_z80.c: el bus del Z80 desde las tablas de una placa.

    python -m unittest discover -s nucleos/bus_z80

Hace falta clang, gcc o cc (sin compilador se salta). No usa ninguna ROM.
"""
import os
import shutil
import subprocess
import tempfile
import unittest

AQUI = os.path.dirname(os.path.abspath(__file__))
Z80 = os.path.join(os.path.dirname(AQUI), "z80")


class Bus(unittest.TestCase):
    def test_un_mapa_con_una_fila_de_cada_clase(self):
        cc = shutil.which("clang") or shutil.which("gcc") or shutil.which("cc")
        if not cc:
            self.skipTest("sin compilador de C")
        with tempfile.TemporaryDirectory() as d:
            exe = os.path.join(d, "prueba" + (".exe" if os.name == "nt" else ""))
            cmd = [cc, "-std=c99", "-Wall", "-Wextra", "-O1", "-D_CRT_SECURE_NO_WARNINGS", "-o", exe]
            for carpeta in (os.path.join(AQUI, "pruebas"), AQUI, Z80):
                cmd += ["-I", carpeta]
            cmd += [os.path.join(AQUI, "test_bus_z80.c"), os.path.join(AQUI, "bus_z80.c")]
            c = subprocess.run(cmd, capture_output=True, encoding="utf-8", errors="replace")
            self.assertEqual((c.returncode, c.stderr.strip()), (0, ""), c.stderr)
            r = subprocess.run([exe], capture_output=True, encoding="utf-8", errors="replace", timeout=60)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)


if __name__ == "__main__":
    unittest.main()
