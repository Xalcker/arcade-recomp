"""Pruebas del K053260 común (nucleos/k053260).

    python -m unittest discover -s nucleos/k053260 -p "test_*.py"

Compilan `test_k260.c` con `k260.c` (hace falta un compilador de C: clang, gcc o cc; sin él, se saltan). La comparación con
las copias de los juegos solo corre si defines SUNSET_ROOT y SIMPSONS_ROOT con la raíz de sus repos (y, para la de
procedencia, SUNSET_ROOT).
"""
import os
import re
import shutil
import subprocess
import sys
import tempfile
import unittest

AQUI = os.path.dirname(os.path.abspath(__file__))
RAIZ = os.path.dirname(os.path.dirname(AQUI))
EQUIVALENCIA = os.path.join(RAIZ, "tools", "inventario", "k260_equivalencia.py")


def compilador():
    return shutil.which("clang") or shutil.which("gcc") or shutil.which("cc")


class Nucleo(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.cc = compilador()
        if not cls.cc:
            raise unittest.SkipTest("sin compilador de C")
        cls.dir = tempfile.TemporaryDirectory()
        cls.exe = os.path.join(cls.dir.name, "test_k260" + (".exe" if os.name == "nt" else ""))
        orden = [cls.cc, "-std=c99", "-Wall", "-Wextra", "-Werror", "-O1", "-o", cls.exe,
                 os.path.join(AQUI, "test_k260.c"), os.path.join(AQUI, "k260.c")]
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
    """El aviso BSD-3-Clause de MAME tiene que seguir completo en los dos archivos."""

    FRAGMENTOS = (
        "BSD 3-Clause License",
        "Ernesto Corvi, Alex W. Jackson",
        "Redistribution and use in source and binary forms",
        "retain the above copyright notice",
        "neither the name of the copyright holder nor the names of its contributors",
        'THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"',
    )

    def test_aviso_completo(self):
        for nombre in ("k260.c", "k260.h"):
            with open(os.path.join(AQUI, nombre), encoding="utf-8") as f:
                texto = f.read()
            texto = re.sub(r"\s*\n\s*\*\s*", " ", texto)   # une las líneas del comentario
            for fragmento in self.FRAGMENTOS:
                self.assertIn(fragmento, texto, "%s ya no trae «%s»" % (nombre, fragmento))

    def test_procedencia_anota_el_origen(self):
        with open(os.path.join(AQUI, "PROCEDENCIA.md"), encoding="utf-8") as f:
            texto = f.read()
        for dato in ("769c92b8a99be68ac3ea1af17c65abb3d4043402", "862c77f2e86c34adf8f2d60d05c31de7206acd18",
                     "72e62165d0d8fee3b0d56729604ce223b6eeac6b", "BSD-3-Clause"):
            self.assertIn(dato, texto)

    def test_el_origen_existe(self):
        raiz = os.environ.get("SUNSET_ROOT")
        if not raiz or not os.path.isdir(raiz):
            self.skipTest("define SUNSET_ROOT con la raíz del repo de Sunset")
        for blob in ("769c92b8a99be68ac3ea1af17c65abb3d4043402", "862c77f2e86c34adf8f2d60d05c31de7206acd18"):
            r = subprocess.run(["git", "-C", raiz, "cat-file", "-e", blob], capture_output=True)
            self.assertEqual(r.returncode, 0, "el blob %s no está en %s" % (blob, raiz))


ADAPTADOR = os.path.join(RAIZ, "tools", "inventario", "k053260_adaptador.py")


class Adopcion(unittest.TestCase):
    """Los juegos que usan el núcleo común llevan una copia sin cambios (con SUNSET_ROOT y SIMPSONS_ROOT)."""

    def comprobar_copia(self, variable, juego):
        raiz = os.environ.get(variable)
        copia = os.path.join(raiz or "", "src", "nucleos", "k053260")
        if not raiz or not os.path.isfile(os.path.join(copia, "k260.c")):
            self.skipTest("define %s con una rama de %s que ya use el núcleo común" % (variable, juego))
        for nombre in ("k260.c", "k260.h"):
            with open(os.path.join(AQUI, nombre), "rb") as f:
                nuestro = f.read()
            with open(os.path.join(copia, nombre), "rb") as f:
                suyo = f.read()
            self.assertEqual(nuestro, suyo, "%s de %s ya no es igual al del núcleo común" % (nombre, juego))

    def test_sunset_tiene_la_copia_exacta(self):
        self.comprobar_copia("SUNSET_ROOT", "Sunset")

    def test_simpsons_tiene_la_copia_exacta(self):
        self.comprobar_copia("SIMPSONS_ROOT", "Simpsons")

    def test_adaptador_de_simpsons_hace_lo_de_antes(self):
        raiz = os.environ.get("SIMPSONS_ROOT")
        if not raiz or not os.path.isfile(os.path.join(raiz, "src", "nucleos", "k053260", "k260.c")):
            self.skipTest("define SIMPSONS_ROOT con una rama de Simpsons que ya use el núcleo común")
        if not compilador():
            self.skipTest("sin compilador de C")
        r = subprocess.run([sys.executable, "-I", ADAPTADOR, "--simpsons", raiz, "--escenarios", "60",
                            "--cc", os.path.basename(compilador())], capture_output=True, encoding="utf-8", errors="replace")
        self.assertEqual(r.returncode, 0, "%s%s" % (r.stdout, r.stderr))
        self.assertIn("IGUALES", r.stdout)


class Equivalencia(unittest.TestCase):
    def correr(self, opcion, raiz):
        if not compilador():
            self.skipTest("sin compilador de C")
        r = subprocess.run([sys.executable, "-I", EQUIVALENCIA, opcion, raiz, "--escenarios", "40",
                            "--cc", os.path.basename(compilador())], capture_output=True, encoding="utf-8", errors="replace")
        self.assertEqual(r.returncode, 0, "%s%s" % (r.stdout, r.stderr))
        self.assertIn("IGUALES", r.stdout)

    def test_contra_sunset(self):
        raiz = os.environ.get("SUNSET_ROOT")
        if not raiz or not os.path.isdir(raiz):
            self.skipTest("define SUNSET_ROOT con la raíz del repo de Sunset")
        self.correr("--sunset", raiz)

    def test_contra_simpsons(self):
        raiz = os.environ.get("SIMPSONS_ROOT")
        if not raiz or not os.path.isdir(raiz):
            self.skipTest("define SIMPSONS_ROOT con la raíz del repo de Simpsons")
        self.correr("--simpsons", raiz)


if __name__ == "__main__":
    unittest.main()
