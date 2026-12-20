"""Pruebas del SHA-1 común (nucleos/sha1).

    python -m unittest discover -s nucleos/sha1 -p "test_*.py"

Siempre corren (hace falta un compilador de C: clang, gcc o cc; sin él, se saltan las de C): los vectores del estándar y el
SHA-1 de 305 entradas (todos los largos de 0 a 300 bytes y cuatro grandes) comparado con `hashlib`, y que los dos archivos son
exactamente los que anota PROCEDENCIA.md (el blob de git de cada uno). Con variables de entorno, además:

  RETRORECOMP_ROOT raíz del clon de retrorecomp: comprueba que los blobs de origen existen en su historial.
  SUNSET_ROOT      raíz del repo de Sunset Riders: comprueba que su `src/common/sha1.c` y `sha1.h` son idénticos a estos.
"""
import hashlib
import os
import shutil
import subprocess
import tempfile
import unittest

AQUI = os.path.dirname(os.path.abspath(__file__))
ARCHIVOS = ("sha1.c", "sha1.h")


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


def entrada(n):
    """Los mismos bytes que genera test_sha1.c"""
    return bytes((i * 31 + n * 7 + 13) & 0xFF for i in range(n))


class Nucleo(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cc = compilador()
        if not cc:
            raise unittest.SkipTest("sin compilador de C")
        cls.dir = tempfile.TemporaryDirectory()
        cls.exe = os.path.join(cls.dir.name, "test_sha1" + (".exe" if os.name == "nt" else ""))
        c = subprocess.run([cc, "-std=c99", "-Wall", "-Wextra", "-O1", "-I", AQUI, "-o", cls.exe,
                            os.path.join(AQUI, "test_sha1.c"), os.path.join(AQUI, "sha1.c")],
                           capture_output=True, encoding="utf-8", errors="replace")
        assert c.returncode == 0, c.stderr
        if "clang" in os.path.basename(cc):
            assert c.stderr.strip() == "", "el núcleo no da avisos con clang -Wall -Wextra: %s" % c.stderr

    @classmethod
    def tearDownClass(cls):
        cls.dir.cleanup()

    def test_vectores_del_estandar(self):
        r = subprocess.run([self.exe], capture_output=True, encoding="utf-8")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertIn("0 fallos", r.stdout)

    def test_igual_que_hashlib(self):
        r = subprocess.run([self.exe, "--entradas"], capture_output=True, encoding="utf-8")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        lineas = r.stdout.split("\n")
        lineas = [l for l in lineas if l]
        self.assertEqual(len(lineas), 305)
        for l in lineas:
            n, hex_c = l.split()
            self.assertEqual(hex_c, hashlib.sha1(entrada(int(n))).hexdigest(), "largo %s" % n)


class Procedencia(unittest.TestCase):
    def test_los_archivos_son_los_que_anota_la_procedencia(self):
        anotados = blobs_anotados()
        self.assertEqual(sorted(anotados), sorted(ARCHIVOS), "PROCEDENCIA.md tiene que anotar el blob de cada archivo")
        for nombre in ARCHIVOS:
            self.assertEqual(blob_git(os.path.join(AQUI, nombre)), anotados[nombre],
                             "%s ya no es el que anota PROCEDENCIA.md: se tocó, y es una copia sin cambios" % nombre)

    def test_los_finales_de_linea_son_lf(self):
        for nombre in ARCHIVOS + ("test_sha1.c", "test_sha1.py", "PROCEDENCIA.md"):
            with open(os.path.join(AQUI, nombre), "rb") as f:
                self.assertNotIn(b"\r", f.read(), nombre)

    def test_la_procedencia_anota_el_commit_y_la_licencia(self):
        with open(os.path.join(AQUI, "PROCEDENCIA.md"), encoding="utf-8") as f:
            texto = f.read()
        for dato in ("5ba5ae2ac22db1c28ff2ba7958d28154b9764b1f", "181a6ac659f6482bdc1c028a681b646330459671", "MIT"):
            self.assertIn(dato, texto)

    def test_el_origen_existe(self):
        raiz = os.environ.get("RETRORECOMP_ROOT")
        if not raiz or not os.path.isdir(raiz):
            self.skipTest("define RETRORECOMP_ROOT con la raíz del clon de retrorecomp")
        for nombre, blob in blobs_anotados().items():
            r = subprocess.run(["git", "-C", raiz, "cat-file", "-e", blob], capture_output=True)
            self.assertEqual(r.returncode, 0, "el blob de %s (%s) no está en %s" % (nombre, blob, raiz))


class Adopcion(unittest.TestCase):
    def test_sunset_tiene_la_copia_exacta(self):
        raiz = os.environ.get("SUNSET_ROOT")
        if not raiz or not os.path.isdir(raiz):
            self.skipTest("define SUNSET_ROOT con la raíz del repo de Sunset Riders")
        for nombre in ARCHIVOS:
            ruta = os.path.join(raiz, "src", "common", nombre)
            self.assertTrue(os.path.isfile(ruta), "Sunset no tiene src/common/%s" % nombre)
            self.assertEqual(blob_git(ruta), blob_git(os.path.join(AQUI, nombre)),
                             "%s de Sunset ya no es igual al común" % nombre)


if __name__ == "__main__":
    unittest.main()
