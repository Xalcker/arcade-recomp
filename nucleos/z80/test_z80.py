"""Pruebas del Z80 común (nucleos/z80).

    python -m unittest discover -s nucleos/z80 -p "test_*.py"

Siempre corren (hace falta un compilador de C: clang, gcc o cc; sin él, se saltan las de C): las comprobaciones en C de
`test_z80.c`, y que los archivos del núcleo son exactamente los que anota PROCEDENCIA.md (el blob de git de cada uno).
Con variables de entorno, además:

  SST_Z80          carpeta con los *.json.gz de las SingleStepTests del Z80 (testroms/z80/v1 de retrorecomp): corre las
                   1 604 000 pruebas contra el núcleo (unos 40 s) y exige el resultado documentado en PROCEDENCIA.md.
  RETRORECOMP_ROOT raíz del clon de retrorecomp: comprueba que los blobs de origen existen en su historial.
  SUNSET_ROOT      raíz del repo que tenía Sunset Riders: comprueba que su copia del núcleo (src/nucleos/z80, o src/cpu/z80 si
                   todavía no lo adoptó) es la versión anterior, sin cambios.
  SIMPSONS_ROOT    raíz del repo que tenía Simpsons: lo mismo con la suya (src/nucleos/z80).
"""
import hashlib
import json
import os
import shutil
import subprocess
import sys
import tempfile
import unittest

AQUI = os.path.dirname(os.path.abspath(__file__))
RAIZ = os.path.dirname(os.path.dirname(AQUI))
SST = os.path.join(RAIZ, "tools", "inventario", "z80_sst.py")
ARCHIVOS = ("z80.c", "z80.h", "z80_ops.h", "z80_recomp.h", "z80_heuristicas.h")
# La versión que se quedó en los repos de antes de Sunset y Simpsons, que hoy viven aquí y compilan esta carpeta
ANTERIOR = {"z80.c": "d972b15f1e9cdac25b6cae3409824f20f881e499", "z80.h": "84e694b192b5a70725f90ee5cc010cc422f62b60",
            "z80_ops.h": "311c73f107704df547fc7b347670bed9df64eb3d"}


def compilador():
    return shutil.which("clang") or shutil.which("gcc") or shutil.which("cc")


def blob_git(ruta):
    """El identificador de git del archivo (SHA-1 de «blob <tamaño>\\0» y el contenido), sin necesitar git"""
    with open(ruta, "rb") as f:
        datos = f.read()
    return hashlib.sha1(b"blob %d\0" % len(datos) + datos).hexdigest()


def blobs_anotados():
    """{archivo: blob} de la tabla de PROCEDENCIA.md"""
    res = {}
    with open(os.path.join(AQUI, "PROCEDENCIA.md"), encoding="utf-8") as f:
        for linea in f:
            celdas = [c.strip(" `") for c in linea.split("|")]
            if len(celdas) > 3 and celdas[1] in ARCHIVOS:
                for palabra in linea.replace("`", " ").replace("|", " ").split():
                    if len(palabra) == 40 and all(c in "0123456789abcdef" for c in palabra):
                        res[celdas[1]] = palabra
    return res


class Nucleo(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.cc = compilador()
        if not cls.cc:
            raise unittest.SkipTest("sin compilador de C")
        cls.dir = tempfile.TemporaryDirectory()
        cls.exe = os.path.join(cls.dir.name, "test_z80" + (".exe" if os.name == "nt" else ""))
        # El núcleo es una copia sin cambios de retrorecomp: aquí solo se exige que no dé avisos, no se le toca
        subprocess.run([cls.cc, "-std=c99", "-Wall", "-Wextra", "-O1", "-I", os.path.join(AQUI, "pruebas"), "-o", cls.exe,
                        os.path.join(AQUI, "test_z80.c"), os.path.join(AQUI, "z80.c")], check=True)

    @classmethod
    def tearDownClass(cls):
        cls.dir.cleanup()

    def test_pruebas_en_c(self):
        r = subprocess.run([self.exe], capture_output=True, encoding="utf-8")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertRegex(r.stdout, r"\d+ comprobaciones, 0 fallos")


class Procedencia(unittest.TestCase):
    def test_los_archivos_son_los_que_anota_la_procedencia(self):
        anotados = blobs_anotados()
        self.assertEqual(sorted(anotados), sorted(ARCHIVOS), "PROCEDENCIA.md tiene que anotar el blob de cada archivo")
        for nombre in ARCHIVOS:
            self.assertEqual(blob_git(os.path.join(AQUI, nombre)), anotados[nombre],
                             "%s ya no es el que anota PROCEDENCIA.md: se tocó, y es una copia sin cambios" % nombre)

    def test_los_finales_de_linea_son_lf(self):
        for nombre in ARCHIVOS:
            with open(os.path.join(AQUI, nombre), "rb") as f:
                self.assertNotIn(b"\r", f.read(), nombre)

    def test_la_procedencia_anota_el_commit_y_la_licencia(self):
        with open(os.path.join(AQUI, "PROCEDENCIA.md"), encoding="utf-8") as f:
            texto = f.read()
        for dato in ("e6ec57a29983ef8dedec2348b8579d193115470e", "5ba5ae2ac22db1c28ff2ba7958d28154b9764b1f",
                     "19df6b85b0f2a306aa0cb8bb4ef3585694370e0c", "MIT", *ANTERIOR.values()):
            self.assertIn(dato, texto)

    def test_el_origen_existe(self):
        raiz = os.environ.get("RETRORECOMP_ROOT")
        if not raiz or not os.path.isdir(raiz):
            self.skipTest("define RETRORECOMP_ROOT con la raíz del clon de retrorecomp")
        for nombre, blob in blobs_anotados().items():
            r = subprocess.run(["git", "-C", raiz, "cat-file", "-e", blob], capture_output=True)
            self.assertEqual(r.returncode, 0, "el blob de %s (%s) no está en %s" % (nombre, blob, raiz))


class Adopcion(unittest.TestCase):
    """Los repos de antes de los juegos llevan una copia sin cambios de la versión anterior, en src/nucleos/z80 (Sunset, antes de
    adoptarlo con esa ruta, la tenía en src/cpu/z80)."""

    def comprobar_copia(self, variable, juego, rutas):
        raiz = os.environ.get(variable)
        if not raiz or not os.path.isdir(raiz):
            self.skipTest("define %s con la raíz del repo de %s" % (variable, juego))
        copia = next((c for c in (os.path.join(raiz, *r) for r in rutas) if os.path.isfile(os.path.join(c, "z80.c"))), None)
        self.assertIsNotNone(copia, "%s no tiene el núcleo en %s" % (juego, " ni en ".join("/".join(r) for r in rutas)))
        for nombre, blob in ANTERIOR.items():
            self.assertEqual(blob_git(os.path.join(copia, nombre)), blob, "%s de %s ya no es el del núcleo común" % (nombre, juego))

    def test_sunset_tiene_la_copia_exacta(self):
        self.comprobar_copia("SUNSET_ROOT", "Sunset", (("src", "nucleos", "z80"), ("src", "cpu", "z80")))

    def test_simpsons_tiene_la_copia_exacta(self):
        self.comprobar_copia("SIMPSONS_ROOT", "Simpsons", (("src", "nucleos", "z80"),))


class SingleStepTests(unittest.TestCase):
    def test_conformidad_con_el_chip(self):
        carpeta = os.environ.get("SST_Z80")
        if not carpeta or not os.path.isdir(carpeta):
            self.skipTest("define SST_Z80 con la carpeta testroms/z80/v1 de las SingleStepTests")
        if not compilador():
            self.skipTest("sin compilador de C")
        with tempfile.TemporaryDirectory() as tmp:
            salida = os.path.join(tmp, "cuentas.json")
            r = subprocess.run([sys.executable, "-I", SST, "--sst", carpeta, "--nucleo", AQUI, "--trabajo", tmp,
                                "--json", salida, "--cc", os.path.basename(compilador())],
                               capture_output=True, encoding="utf-8", errors="replace")
            self.assertEqual(r.returncode, 0, "%s%s" % (r.stdout, r.stderr))
            with open(salida, encoding="utf-8") as f:
                cuentas = json.load(f)
        total = sum(c["comun"]["pruebas"] for c in cuentas.values())
        pasan = sum(c["comun"].get("pasa", 0) for c in cuentas.values())
        self.assertEqual((total, len(cuentas)), (1604000, 1604))
        fallan = {n: c["comun"] for n, c in cuentas.items() if c["comun"].get("pasa", 0) != c["comun"]["pruebas"]}
        # El único defecto conocido, aguas arriba (PROCEDENCIA.md): el orden de las dos escrituras de EX (SP),HL
        self.assertEqual(sorted(fallan), ["dd e3", "e3", "fd e3"], "fallan otras instrucciones: %s" % sorted(fallan))
        for nombre, c in fallan.items():
            self.assertEqual(c.get("orden", 0), c["pruebas"] - c.get("pasa", 0), "%s no falla solo por el orden de las escrituras" % nombre)
            for clase in ("regs", "banderas", "XY", "R", "wz", "q", "p", "ei", "ciclos", "escrituras", "puertos"):
                self.assertEqual(c.get(clase, 0), 0, "%s falla también en %s" % (nombre, clase))
        self.assertEqual(pasan, 1601000)


if __name__ == "__main__":
    unittest.main()
