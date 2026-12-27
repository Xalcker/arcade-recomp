"""Pruebas del 68000 común (nucleos/m68k).

    python -m unittest discover -s nucleos/m68k -p "test_*.py"

Siempre corren (hace falta un compilador de C: clang, gcc o cc; sin él, se saltan las de C): las comprobaciones en C de
`test_m68k.c` (también con `M68K_INL` definido de fuera, como lo hace el código que genera ssrecomp), y que los archivos
son exactamente los que anota PROCEDENCIA.md (el blob de git de cada uno) y que `m68k_ops.h` solo difiere del de
retrorecomp por el guardia de `M68K_INL`. Con variables de entorno, además:

  SST_M68K         carpeta con los *.json.gz de las SingleStepTests del 68000 (testroms/680x0/68000/v1 de retrorecomp): corre las
                   1 000 058 pruebas contra el núcleo (unos 5 s por modo) y exige el resultado documentado en PROCEDENCIA.md.
  RETRORECOMP_ROOT raíz del clon de retrorecomp: comprueba que los blobs de origen existen en su historial.
  SUNSET_ROOT      raíz del repo que tenía Sunset Riders: comprueba que su copia del núcleo (src/nucleos/m68k, o src/cpu/m68k si
                   todavía no lo adoptó) es la versión anterior, sin cambios.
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
SST = os.path.join(RAIZ, "tools", "inventario", "m68k_sst.py")
ARCHIVOS = ("m68k.c", "m68k.h", "m68k_ops.h", "m68k_dis.c", "m68k_dis.h", "m68k_recomp.h", "metrica.h")
PRUEBAS = ("pruebas/m68ktest.c", "pruebas/json.h", "pruebas/console.h")
OPS = "m68k_ops.h"
# La versión que se quedó en el repo de antes de Sunset, que hoy vive aquí y compila esta carpeta. Los demás archivos no han cambiado
ANTERIOR = {OPS: "0de98c619db78016d3dbf31eede6d28ebe12736d", "m68k.c": "6291294d3fa90c09332467f60b95c465ab62ee93"}

# El guardia de M68K_INL: las líneas (desde 1) que m68k_ops.h tiene de más que la de retrorecomp, y su texto exacto
GUARDIA = {
    24: "/* M68K_INL puede venir ya definido: el código generado por ssrecomp lo define sin always_inline, porque con",
    25: " * ~400 instrucciones por función el always_inline hace que clang se quede sin memoria. */",
    26: "#ifndef M68K_INL",
    32: "#define M68K_NORET",
    33: "#endif",
    34: "#endif",
    35: "#ifndef M68K_NORET",
}


def compilador():
    return shutil.which("clang") or shutil.which("gcc") or shutil.which("cc")


def blob_de(datos):
    """El identificador de git del contenido (SHA-1 de «blob <tamaño>\\0» y el contenido), sin necesitar git"""
    return hashlib.sha1(b"blob %d\0" % len(datos) + datos).hexdigest()


def blob_git(ruta):
    with open(ruta, "rb") as f:
        return blob_de(f.read())


def es_sha1(palabra):
    return len(palabra) == 40 and all(c in "0123456789abcdef" for c in palabra)


def blobs_anotados():
    """{archivo: [blobs de su fila]} de las tablas de PROCEDENCIA.md: dos (retrorecomp y aquí) en el núcleo, uno en pruebas/"""
    res = {}
    with open(os.path.join(AQUI, "PROCEDENCIA.md"), encoding="utf-8") as f:
        for linea in f:
            celdas = [c.strip(" `") for c in linea.split("|")]
            if len(celdas) > 3 and (celdas[1] in ARCHIVOS or celdas[1] in PRUEBAS):
                res[celdas[1]] = [p for p in linea.replace("`", " ").replace("|", " ").split() if es_sha1(p)]
    return res


def sin_el_guardia(datos):
    """El texto de m68k_ops.h de aquí sin las líneas del guardia (lo que tiene que ser el de retrorecomp)"""
    lineas = datos.split(b"\n")
    for n, texto in GUARDIA.items():
        assert lineas[n - 1] == texto.encode("utf-8"), "la línea %d de %s ya no es la del guardia anotado: %r" % (n, OPS, lineas[n - 1])
    return b"\n".join(l for i, l in enumerate(lineas, 1) if i not in GUARDIA)


class Nucleo(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.cc = compilador()
        if not cls.cc:
            raise unittest.SkipTest("sin compilador de C")
        cls.dir = tempfile.TemporaryDirectory()

    @classmethod
    def tearDownClass(cls):
        cls.dir.cleanup()

    def compilar_y_correr(self, nombre, extra):
        exe = os.path.join(self.dir.name, nombre + (".exe" if os.name == "nt" else ""))
        c = subprocess.run([self.cc, "-std=c99", "-Wall", "-Wextra", "-O1"] + extra +
                           ["-I", os.path.join(AQUI, "pruebas"), "-I", AQUI, "-o", exe,
                            os.path.join(AQUI, "test_m68k.c"), os.path.join(AQUI, "m68k.c"), os.path.join(AQUI, "m68k_dis.c")],
                           capture_output=True, encoding="utf-8", errors="replace")
        self.assertEqual(c.returncode, 0, c.stderr)
        if "clang" in os.path.basename(self.cc):
            self.assertEqual(c.stderr.strip(), "", "el núcleo no da avisos con clang -Wall -Wextra")
        r = subprocess.run([exe], capture_output=True, encoding="utf-8")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertRegex(r.stdout, r"\d+ comprobaciones, 0 fallos")

    def test_pruebas_en_c(self):
        self.compilar_y_correr("test_m68k", [])

    def test_pruebas_en_c_con_m68k_inl_de_fuera(self):
        # Como el código que genera ssrecomp: M68K_INL sin always_inline (el guardia de m68k_ops.h)
        self.compilar_y_correr("test_m68k_inl", ["-DM68K_INL=static inline"])


class Procedencia(unittest.TestCase):
    def test_los_archivos_son_los_que_anota_la_procedencia(self):
        anotados = blobs_anotados()
        self.assertEqual(sorted(anotados), sorted(ARCHIVOS + PRUEBAS), "PROCEDENCIA.md tiene que anotar el blob de cada archivo")
        for nombre in ARCHIVOS:
            self.assertEqual(len(anotados[nombre]), 2, nombre)
            self.assertEqual(blob_git(os.path.join(AQUI, nombre)), anotados[nombre][1],
                             "%s ya no es el que anota PROCEDENCIA.md: se tocó" % nombre)
            if nombre != OPS:
                self.assertEqual(anotados[nombre][0], anotados[nombre][1], "%s tiene que ser idéntico al de retrorecomp" % nombre)
        for nombre in PRUEBAS:
            self.assertEqual(len(anotados[nombre]), 1, nombre)
            self.assertEqual(blob_git(os.path.join(AQUI, *nombre.split("/"))), anotados[nombre][0],
                             "%s ya no es el que anota PROCEDENCIA.md: se tocó" % nombre)

    def test_m68k_ops_solo_difiere_por_el_guardia(self):
        anotados = blobs_anotados()[OPS]
        self.assertNotEqual(anotados[0], anotados[1], "PROCEDENCIA.md anota el parche: los dos blobs de m68k_ops.h son distintos")
        with open(os.path.join(AQUI, OPS), "rb") as f:
            datos = f.read()
        self.assertEqual(blob_de(sin_el_guardia(datos)), anotados[0],
                         "sin el guardia de M68K_INL, %s tiene que ser el de retrorecomp" % OPS)

    def test_los_finales_de_linea_son_lf(self):
        for nombre in ARCHIVOS + PRUEBAS + ("test_m68k.c", "test_m68k.py", "PROCEDENCIA.md", "pruebas/m68k_host.h", "pruebas/placa.h"):
            with open(os.path.join(AQUI, *nombre.split("/")), "rb") as f:
                self.assertNotIn(b"\r", f.read(), nombre)

    def test_la_procedencia_anota_el_commit_y_la_licencia(self):
        with open(os.path.join(AQUI, "PROCEDENCIA.md"), encoding="utf-8") as f:
            texto = f.read()
        for dato in ("bc7506b92c77347082277409f1113efaef17f469", "5ba5ae2ac22db1c28ff2ba7958d28154b9764b1f",
                     "463c04d2986fa72876a894e8fb2996f931dd07c3", "MIT", "M68K_INL", ANTERIOR[OPS]):
            self.assertIn(dato, texto)

    def test_el_origen_existe(self):
        raiz = os.environ.get("RETRORECOMP_ROOT")
        if not raiz or not os.path.isdir(raiz):
            self.skipTest("define RETRORECOMP_ROOT con la raíz del clon de retrorecomp")
        for nombre, blobs in blobs_anotados().items():
            for blob in blobs[:1]:       # el de retrorecomp (en el núcleo, el primero; en pruebas/, el único)
                r = subprocess.run(["git", "-C", raiz, "cat-file", "-e", blob], capture_output=True)
                self.assertEqual(r.returncode, 0, "el blob de %s (%s) no está en %s" % (nombre, blob, raiz))


class Adopcion(unittest.TestCase):
    """El repo de antes de Sunset lleva una copia sin cambios de la versión anterior, en src/nucleos/m68k (antes de adoptarlo con
    esa ruta, la tenía en src/cpu/m68k)."""

    def test_sunset_tiene_la_copia_exacta(self):
        raiz = os.environ.get("SUNSET_ROOT")
        if not raiz or not os.path.isdir(raiz):
            self.skipTest("define SUNSET_ROOT con la raíz del repo de Sunset Riders")
        rutas = (("src", "nucleos", "m68k"), ("src", "cpu", "m68k"))
        copia = next((c for c in (os.path.join(raiz, *r) for r in rutas) if os.path.isfile(os.path.join(c, "m68k.c"))), None)
        self.assertIsNotNone(copia, "Sunset no tiene el núcleo en %s" % " ni en ".join("/".join(r) for r in rutas))
        for nombre in ARCHIVOS:
            self.assertEqual(blob_git(os.path.join(copia, nombre)), ANTERIOR.get(nombre) or blob_git(os.path.join(AQUI, nombre)),
                             "%s de Sunset ya no es el del núcleo común" % nombre)


class SingleStepTests(unittest.TestCase):
    def correr(self, modo):
        carpeta = os.environ.get("SST_M68K")
        if not carpeta or not os.path.isdir(carpeta):
            self.skipTest("define SST_M68K con la carpeta testroms/680x0/68000/v1 de las SingleStepTests")
        if not compilador():
            self.skipTest("sin compilador de C")
        with tempfile.TemporaryDirectory() as tmp:
            salida = os.path.join(tmp, "cuentas.json")
            r = subprocess.run([sys.executable, "-I", SST, "--sst", carpeta, "--nucleo", AQUI, "--modo", modo, "--trabajo", tmp,
                                "--json", salida, "--cc", os.path.basename(compilador())],
                               capture_output=True, encoding="utf-8", errors="replace")
            self.assertIn(r.returncode, (0, 1), "%s%s" % (r.stdout, r.stderr))
            with open(salida, encoding="utf-8") as f:
                cuentas = json.load(f)
        total = sum(c["pruebas"] for c in cuentas.values())
        pasan = sum(c["pasan"] for c in cuentas.values())
        self.assertEqual((total, len(cuentas)), (1000058, 124))
        return cuentas, pasan

    def test_el_interprete_pasa_todas(self):
        cuentas, pasan = self.correr("interprete")
        self.assertEqual(pasan, 1000058, "fallan: %s" % sorted(n for n, c in cuentas.items() if c["pasan"] != c["pruebas"]))

    def test_el_codigo_generado_pasa_todas(self):
        cuentas, pasan = self.correr("recomp")
        self.assertEqual(pasan, 1000058, "fallan: %s" % sorted(n for n, c in cuentas.items() if c["pasan"] != c["pruebas"]))

    def test_con_los_accesos_al_bus_es_lo_que_documenta_retrorecomp(self):
        cuentas, pasan = self.correr("bus")
        self.assertEqual(pasan, 968733, "96,87 %: lo que documenta retrorecomp con --bus")
        self.assertEqual(sorted(n for n, c in cuentas.items() if c["pasan"] != c["pruebas"]), ["CHK", "RTE", "RTR", "TAS", "TRAPV"])


if __name__ == "__main__":
    unittest.main()
