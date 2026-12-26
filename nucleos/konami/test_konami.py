"""La CPU Konami contra MAME 0.289, acceso por acceso y ciclo por ciclo, con programas inventados que pasan por cada instrucción con cada modo
(pruebas/programa_konami.py).

    python -m unittest discover -s nucleos/konami -p "test_*.py"

Hace falta un compilador de C. Sin MAME se compara con la huella de lo que MAME anotó. Con las variables de entorno MAME_EXE y SIMPSONS_ROMS (la
carpeta del set simpsons, que es la máquina donde MAME corre el programa), también con el propio MAME.
"""
import hashlib
import os
import shutil
import subprocess
import sys
import tempfile
import unittest

AQUI = os.path.dirname(os.path.abspath(__file__))
NUCLEOS = os.path.dirname(AQUI)
PRUEBAS = os.path.join(AQUI, "pruebas")
sys.path.insert(0, PRUEBAS)
import programa_konami  # noqa: E402

EXT = ".exe" if os.name == "nt" else ""
INCLUIR = [PRUEBAS, AQUI] + [os.path.join(NUCLEOS, n) for n in ("konami_placa", "m68k")]        # m68k: metrica.h
# SHA-256 de los accesos que anota MAME con el programa de cada semilla
HUELLAS = {
    1: "3a610f58086b04bb990173f23aacf4418c7eefc06d9154b8ee1333be588f0669",
    2: "2fa870ae6db080ccab12c3b1b383aeca34ba5c25dc8b735f06aa2506d374e4a4",
    3: "75f5289e7e4d9809bc130eb9aede537d8851f57e98f78b5829713e965d26855d",
}


def ejecutar(*orden, **kw):
    return subprocess.run([str(a) for a in orden], capture_output=True, encoding="utf-8", errors="replace", timeout=600, **kw)


class Konami(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cc = shutil.which("clang") or shutil.which("gcc") or shutil.which("cc")
        if not cc:
            raise unittest.SkipTest("sin compilador de C")
        d = tempfile.TemporaryDirectory()
        cls.addClassCleanup(d.cleanup)
        cls.dir = d.name
        cls.exe = os.path.join(cls.dir, "test_konami" + EXT)
        orden = [cc, "-std=c99", "-O1", "-Wall", "-Wextra", "-D_CRT_SECURE_NO_WARNINGS"]
        for i in INCLUIR:
            orden += ["-I", i]
        c = ejecutar(*orden, "-o", cls.exe, *(os.path.join(PRUEBAS, f) for f in ("test_konami.c", "banco.c")), os.path.join(AQUI, "konami.c"))
        if c.returncode or ("clang" in os.path.basename(cc) and c.stderr.strip()):
            raise AssertionError(c.stderr)

    def accesos(self, semilla):
        """(el programa, los accesos que hace aquí)"""
        imagen, salida = (os.path.join(self.dir, "%d.%s" % (semilla, x)) for x in ("bin", "txt"))
        with open(imagen, "wb") as f:
            f.write(programa_konami.programa(semilla)[0])
        r = ejecutar(self.exe, imagen, salida)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        with open(salida, "rb") as f:
            return imagen, f.read()

    def test_los_accesos_son_los_que_anoto_mame(self):
        for semilla, huella in HUELLAS.items():
            with self.subTest(semilla=semilla):
                _, nuestros = self.accesos(semilla)
                self.assertGreater(nuestros.count(b"\n"), 100000)
                self.assertEqual(hashlib.sha256(nuestros).hexdigest(), huella)

    def test_los_accesos_son_los_de_mame(self):
        mame, roms = os.environ.get("MAME_EXE"), os.environ.get("SIMPSONS_ROMS")
        if not mame or not roms:
            self.skipTest("define MAME_EXE y SIMPSONS_ROMS")
        rompath = "%s;%s" % (os.path.abspath(roms), os.path.dirname(os.path.abspath(roms)))
        for semilla in HUELLAS:
            with self.subTest(semilla=semilla):
                imagen, nuestros = self.accesos(semilla)
                salida = os.path.join(self.dir, "%d.mame" % semilla)
                r = ejecutar(mame, "simpsons", "-rompath", rompath, "-noreadconfig", "-video", "none", "-sound", "none", "-nothrottle",
                             "-skip_gameinfo", "-autoboot_delay", "0", "-autoboot_script", os.path.join(PRUEBAS, "programa_konami.lua"),
                             cwd=self.dir, env=dict(os.environ, SONDA=imagen, SONDA_SALIDA=salida))
                self.assertIn("sonda: fin", r.stdout, r.stdout + r.stderr)
                with open(salida, "rb") as f:
                    de_mame = f.read()
                if de_mame != nuestros:
                    a, b = de_mame.decode().splitlines(), nuestros.decode().splitlines()
                    i = next((i for i, (x, y) in enumerate(zip(a, b)) if x != y), min(len(a), len(b)))
                    self.fail("difieren desde el acceso %d: MAME %s, aquí %s" % (i, a[i:i + 4], b[i:i + 4]))


if __name__ == "__main__":
    unittest.main()
