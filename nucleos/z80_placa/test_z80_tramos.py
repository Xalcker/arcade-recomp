"""El Z80 por tramos (z80_tramos.h): un programa inventado en tramos al azar (test_z80_tramos.c) y, con las SingleStepTests, cada acceso a memoria de
cada instrucción: en qué ciclo, dónde y con qué valor.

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
REGISTROS = "a b c d e f h l i r wz ix iy af_ bc_ de_ hl_ im p q iff1 iff2 pc sp".split()


class Tramos(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cc = shutil.which("clang") or shutil.which("gcc") or shutil.which("cc")
        if not cc:
            raise unittest.SkipTest("sin compilador de C")
        carpeta = tempfile.TemporaryDirectory()
        cls.addClassCleanup(carpeta.cleanup)
        cls.exe = os.path.join(carpeta.name, "tramos" + (".exe" if os.name == "nt" else ""))
        subprocess.run([cc, "-std=c99", "-O1", "-Wall", "-Wextra", "-Werror", "-D_CRT_SECURE_NO_WARNINGS", "-I", os.path.join(AQUI, "pruebas"), "-I", Z80,
                        "-I", AQUI, "-o", cls.exe, os.path.join(AQUI, "test_z80_tramos.c"), os.path.join(Z80, "z80.c")], check=True)

    def test_en_tramos_hace_lo_mismo_que_de_una_vez(self):
        r = subprocess.run([self.exe], capture_output=True, encoding="utf-8")
        self.assertEqual(r.returncode, 0, r.stdout[-4000:])

    def test_cada_acceso_es_el_del_chip(self):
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
                    ciclos, antes = caso["cycles"], caso["initial"]
                    veces = [(t, c[0], c[2][1] == "w") for t, c in enumerate(ciclos) if c[2][2] == "m" and "-" in c[2][:2] and c[2][:2] != "--"]
                    nombres.append(nombre)
                    esperados.append(["%d%s%d=%d" % ((t - 1, "w", a, ciclos[t][1]) if w else (t - 1, "r", a, ciclos[t + 1][1])) for t, a, w in veces])
                    puerto = next((x[1] for x in caso.get("ports") or [] if x[2] == "r"), 255)
                    entrada.append(" ".join(str(x) for x in [antes[x] for x in REGISTROS] + [puerto, len(ciclos), len(antes["ram"])] +
                                            [y for par in antes["ram"] for y in par]))
        r = subprocess.run([self.exe, "--accesos"], input="\n".join(entrada) + "\n", capture_output=True, encoding="utf-8", check=True)
        dados = [linea.split() for linea in r.stdout.splitlines()]
        self.assertEqual(len(dados), len(esperados))
        self.assertEqual([(n, a, b) for n, a, b in zip(nombres, dados, esperados) if a != b][:10], [])


if __name__ == "__main__":
    unittest.main()
