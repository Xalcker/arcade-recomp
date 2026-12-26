"""El HD6301 contra MAME 0.289, acceso por acceso y ciclo por ciclo, con un programa inventado que pasa por cada instrucción con cada modo
(pruebas/programa_hd6301.py). Las interrupciones y las esperas, que ahí no caben, van en pruebas/test_hd6301.c.

    python -m unittest discover -s nucleos/hd6301 -p "test_*.py"

Hace falta un compilador de C. Sin MAME se compara con la huella de lo que MAME anotó. Con las variables de entorno MAME_EXE y DDRAGON_ROMS (la
carpeta del set ddragon, que es la máquina donde MAME corre el programa), también con el propio MAME.
"""
import hashlib
import os
import shutil
import subprocess
import sys
import tempfile
import unittest

AQUI = os.path.dirname(os.path.abspath(__file__))
PRUEBAS = os.path.join(AQUI, "pruebas")
sys.path.insert(0, PRUEBAS)
import programa_hd6301  # noqa: E402

# SHA-256 de los accesos que anota MAME
HUELLA = "04f76c8ba6c44bfb428ccb52ce7c592d1b28d06c51e9fa0e94db1945f134ef0d"


def ejecutar(*orden, **kw):
    return subprocess.run([str(a) for a in orden], capture_output=True, encoding="utf-8", errors="replace", timeout=600, **kw)


def separar(anotado):
    """(el ciclo de la marca, los accesos)"""
    primera, accesos = anotado.split(b"\n", 1)
    return int(primera.split()[1]), accesos


class Hd6301(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cc = shutil.which("clang") or shutil.which("gcc") or shutil.which("cc")
        if not cc:
            raise unittest.SkipTest("sin compilador de C")
        d = tempfile.TemporaryDirectory()
        cls.addClassCleanup(d.cleanup)
        cls.dir = d.name
        cls.exe = os.path.join(cls.dir, "test_hd6301" + (".exe" if os.name == "nt" else ""))
        c = ejecutar(cc, "-std=c99", "-O1", "-Wall", "-Wextra", "-D_CRT_SECURE_NO_WARNINGS", "-I", PRUEBAS, "-I", AQUI, "-o", cls.exe,
                     os.path.join(PRUEBAS, "test_hd6301.c"), os.path.join(AQUI, "hd6301.c"))
        if c.returncode or ("clang" in os.path.basename(cc) and c.stderr.strip()):
            raise AssertionError(c.stderr)
        cls.imagen, salida = os.path.join(cls.dir, "programa.bin"), os.path.join(cls.dir, "accesos.txt")
        with open(cls.imagen, "wb") as f:
            f.write(programa_hd6301.programa()[0])
        r = ejecutar(cls.exe, cls.imagen, salida)
        if r.returncode:
            raise AssertionError(r.stdout + r.stderr)
        with open(salida, "rb") as f:
            cls.inicio, cls.accesos = separar(f.read())

    def test_los_ciclos_son_los_del_manual(self):
        """Los de hd6301.c y los de la tabla que programa_hd6301.py lleva aparte: existen los mismos códigos y tardan lo mismo."""
        r = ejecutar(self.exe, "--ciclos")
        nuestros = {int(c, 16): int(n) for c, n in (linea.split() for linea in r.stdout.splitlines())}
        self.assertEqual(nuestros, {c: n for c, (_, _, n) in programa_hd6301.tabla().items()})

    def test_las_interrupciones(self):
        r = ejecutar(self.exe)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertRegex(r.stdout, r"\d+ comprobaciones, 0 fallos")

    def test_los_accesos_son_los_que_anoto_mame(self):
        self.assertGreater(self.accesos.count(b"\n"), 60000)
        self.assertEqual(hashlib.sha256(self.accesos).hexdigest(), HUELLA)

    def test_los_accesos_son_los_de_mame(self):
        mame, roms = os.environ.get("MAME_EXE"), os.environ.get("DDRAGON_ROMS")
        if not mame or not roms:
            self.skipTest("define MAME_EXE y DDRAGON_ROMS")
        carpeta = os.path.join(self.dir, "mame")
        os.makedirs(carpeta)
        salida = os.path.join(carpeta, "accesos.txt")
        r = ejecutar(mame, "ddragon", "-rompath", "%s;%s" % (os.path.abspath(roms), os.path.dirname(os.path.abspath(roms))), "-noreadconfig",
                     "-video", "none", "-sound", "none", "-nothrottle", "-skip_gameinfo", "-autoboot_delay", "0", "-autoboot_script",
                     os.path.join(PRUEBAS, "programa_hd6301.lua"), cwd=carpeta, env=dict(os.environ, SONDA=self.imagen, SONDA_SALIDA=salida))
        self.assertIn("sonda: fin", r.stdout, r.stdout + r.stderr)
        with open(salida, "rb") as f:
            inicio, accesos = separar(f.read())
        self.assertEqual(inicio, self.inicio)
        if accesos != self.accesos:
            a, b = accesos.decode().splitlines(), self.accesos.decode().splitlines()
            i = next((i for i, (x, y) in enumerate(zip(a, b)) if x != y), min(len(a), len(b)))
            self.fail("difieren desde el acceso %d: MAME %s, aquí %s" % (i, a[i:i + 4], b[i:i + 4]))


if __name__ == "__main__":
    unittest.main()
