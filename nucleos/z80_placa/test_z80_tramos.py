"""El Z80 por tramos (z80_tramos.h): un programa inventado en tramos al azar (test_z80_tramos.c) y, con las SingleStepTests, el ciclo de cada acceso a
memoria de cada instrucción.

    python -m unittest discover -s nucleos/z80_placa -p "test_*.py"

Hace falta un compilador de C (clang, gcc o cc). La segunda, además, SST_Z80: la carpeta testroms/z80/v1 de las SingleStepTests.
"""
import os
import shutil
import subprocess
import sys
import tempfile
import unittest
from concurrent.futures import ThreadPoolExecutor

AQUI = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, AQUI)
from test_z80_escritura import primeros  # noqa: E402

Z80 = os.path.join(os.path.dirname(AQUI), "z80")


class Tramos(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cc = shutil.which("clang") or shutil.which("gcc") or shutil.which("cc")
        if not cc:
            raise unittest.SkipTest("sin compilador de C")
        carpeta = tempfile.TemporaryDirectory()
        cls.addClassCleanup(carpeta.cleanup)
        cls.exe = os.path.join(carpeta.name, "tramos" + (".exe" if os.name == "nt" else ""))
        subprocess.run([cc, "-std=c99", "-O1", "-Wall", "-Wextra", "-Werror", "-D_CRT_SECURE_NO_WARNINGS", "-I", os.path.join(Z80, "pruebas"), "-I", Z80,
                        "-I", AQUI, "-o", cls.exe, os.path.join(AQUI, "test_z80_tramos.c"), os.path.join(Z80, "z80.c")], check=True)

    def test_en_tramos_hace_lo_mismo_que_de_una_vez(self):
        r = subprocess.run([self.exe], capture_output=True, encoding="utf-8")
        self.assertEqual(r.returncode, 0, r.stdout[-4000:])

    def test_cada_acceso_cae_donde_en_el_chip(self):
        carpeta = os.environ.get("SST_Z80")
        if not carpeta or not os.path.isdir(carpeta):
            self.skipTest("define SST_Z80 con la carpeta testroms/z80/v1 de las SingleStepTests")
        archivos = sorted(x for x in os.listdir(carpeta) if x.endswith(".json.gz"))
        self.assertEqual(len(archivos), 1604)
        nombres, entrada, esperados = [], [], []
        with ThreadPoolExecutor(3) as hilos:
            for nombre, casos in zip(archivos, hilos.map(lambda x: primeros(os.path.join(carpeta, x)), archivos)):
                self.assertGreaterEqual(len(casos), 10, nombre)
                for caso in casos:
                    # La petición de leer o escribir sale en el segundo ciclo de su ciclo de máquina, y lo leído, en el que le sigue
                    ciclos = caso["cycles"]
                    veces = [(t, c[2][1] == "w") for t, c in enumerate(ciclos) if c[2][2] == "m" and "-" in c[2][:2] and c[2][:2] != "--"]
                    nombres.append(nombre)
                    esperados.append([t - 1 for t, _ in veces])
                    entrada.append("%d %s" % (len(veces), " ".join("0" if escribe else str(ciclos[t + 1][1]) for t, escribe in veces)))
        r = subprocess.run([self.exe, "--ciclos"], input="\n".join(entrada) + "\n", capture_output=True, encoding="utf-8", check=True)
        dados = [[int(x) for x in linea.split()] for linea in r.stdout.splitlines()]
        self.assertEqual(len(dados), len(esperados))
        self.assertEqual([(n, a, b) for n, a, b in zip(nombres, dados, esperados) if a != b][:10], [])


if __name__ == "__main__":
    unittest.main()
