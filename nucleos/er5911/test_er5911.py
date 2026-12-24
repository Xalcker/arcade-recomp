"""Pruebas de la EEPROM ER5911 común (nucleos/er5911).

    python -m unittest discover -s nucleos/er5911 -p "test_*.py"

Siempre corren (hace falta un compilador de C: clang, gcc o cc; sin él, se saltan las de C): las comprobaciones en C de
`test_er5911.c` y que los dos archivos son exactamente los que anota PROCEDENCIA.md (el blob de git de cada uno). Con
variable de entorno, además:

  SUNSET_ROOT   raíz del repo de Sunset Riders: comprueba que su `src/machine/eeprom_er5911.c` y `.h` son los que se
                trajeron (el núcleo de aquí solo les añadió una consulta).
"""
import hashlib
import os
import shutil
import subprocess
import tempfile
import unittest

AQUI = os.path.dirname(os.path.abspath(__file__))
ARCHIVOS = ("eeprom_er5911.c", "eeprom_er5911.h")
# Los blobs tal como vinieron de Sunset (antes de añadir er5911_escribiendo)
DE_SUNSET = {"eeprom_er5911.c": "b7c2d10f27e275eb7b1c099dc7b846f3772b60f0",
             "eeprom_er5911.h": "2a87932dae817d650c4d3457bc1524ed1a961104"}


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
    def test_pruebas_en_c(self):
        cc = compilador()
        if not cc:
            self.skipTest("sin compilador de C")
        with tempfile.TemporaryDirectory() as tmp:
            exe = os.path.join(tmp, "test_er5911" + (".exe" if os.name == "nt" else ""))
            c = subprocess.run([cc, "-std=c99", "-Wall", "-Wextra", "-O1", "-I", AQUI, "-o", exe,
                                os.path.join(AQUI, "test_er5911.c"), os.path.join(AQUI, "eeprom_er5911.c")],
                               capture_output=True, encoding="utf-8", errors="replace")
            self.assertEqual(c.returncode, 0, c.stderr)
            if "clang" in os.path.basename(cc):
                self.assertEqual(c.stderr.strip(), "", "el núcleo no da avisos con clang -Wall -Wextra")
            r = subprocess.run([exe], capture_output=True, encoding="utf-8")
            self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
            self.assertRegex(r.stdout, r"\d+ comprobaciones, 0 fallos")


class Procedencia(unittest.TestCase):
    def test_los_archivos_son_los_que_anota_la_procedencia(self):
        anotados = blobs_anotados()
        self.assertEqual(sorted(anotados), sorted(ARCHIVOS), "PROCEDENCIA.md tiene que anotar el blob de cada archivo")
        for nombre in ARCHIVOS:
            self.assertEqual(blob_git(os.path.join(AQUI, nombre)), anotados[nombre],
                             "%s ya no es el que anota PROCEDENCIA.md: se tocó, y hay que anotarlo ahí" % nombre)

    def test_los_finales_de_linea_son_lf(self):
        for nombre in ARCHIVOS + ("test_er5911.c", "test_er5911.py", "PROCEDENCIA.md"):
            with open(os.path.join(AQUI, nombre), "rb") as f:
                self.assertNotIn(b"\r", f.read(), nombre)

    def test_la_procedencia_anota_el_commit_y_la_licencia(self):
        with open(os.path.join(AQUI, "PROCEDENCIA.md"), encoding="utf-8") as f:
            texto = f.read()
        for dato in ("81216bbe980850e49a340df7ddd4e5992c7f8ce5", "MIT", "BSD-3-Clause"):
            self.assertIn(dato, texto)


class Adopcion(unittest.TestCase):
    def test_sunset_tiene_la_copia_exacta(self):
        raiz = os.environ.get("SUNSET_ROOT")
        if not raiz or not os.path.isdir(raiz):
            self.skipTest("define SUNSET_ROOT con la raíz del repo de Sunset Riders")
        for nombre in ARCHIVOS:
            ruta = os.path.join(raiz, "src", "machine", nombre)
            self.assertTrue(os.path.isfile(ruta), "Sunset no tiene src/machine/%s" % nombre)
            self.assertEqual(blob_git(ruta), DE_SUNSET[nombre], "%s de Sunset ya no es el que se trajo" % nombre)


if __name__ == "__main__":
    unittest.main()
