"""Pruebas del recompilador de la CPU Konami y del bucle que corre lo que genera (nucleos/konami_placa).

    python -m unittest discover -s nucleos/konami_gen -p "test_*.py"

Recompila los programas inventados de nucleos/konami, que pasan por cada instrucción con cada modo, y compara sus accesos a la memoria con
los del intérprete, que son los de MAME (nucleos/konami/test_konami.py). Hace falta un compilador de C. No usan ninguna ROM.
"""
import concurrent.futures
import os
import re
import shutil
import subprocess
import sys
import tempfile
import unittest

AQUI = os.path.dirname(os.path.abspath(__file__))
NUCLEOS = os.path.dirname(AQUI)
KONAMI = os.path.join(NUCLEOS, "konami")
sys.path.insert(0, os.path.join(KONAMI, "pruebas"))
import programa_konami  # noqa: E402

ARCHIVOS = ["code_%02d.c" % i for i in range(32)] + ["dispatch.c", "prueba_gen.h"]
INCLUIR = [AQUI, os.path.join(AQUI, "pruebas"), os.path.join(KONAMI, "pruebas"), KONAMI] + [os.path.join(NUCLEOS, n) for n in ("konami_placa", "m68k")]
CPU = [os.path.join(KONAMI, "konami.c"), os.path.join(KONAMI, "pruebas", "banco.c")]
CORRE = os.path.join(KONAMI, "pruebas", "test_konami.c")
EXT = ".exe" if os.name == "nt" else ""


def ejecutar(*orden):
    return subprocess.run([str(a) for a in orden], capture_output=True, encoding="utf-8", errors="replace", timeout=600)


class Generador(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.cc = shutil.which("clang") or shutil.which("gcc") or shutil.which("cc")
        if not cls.cc:
            raise unittest.SkipTest("sin compilador de C")
        d = tempfile.TemporaryDirectory()
        cls.addClassCleanup(d.cleanup)
        cls.dir = d.name
        cls.base = [cls.cc, "-std=c99", "-O1", "-D_CRT_SECURE_NO_WARNINGS"]
        for i in INCLUIR:
            cls.base += ["-I", i]
        cls.gen = cls.compilar("pruebagen", [os.path.join(AQUI, "pruebas", "pruebagen.c"), os.path.join(AQUI, "konami_gen.c")] + CPU)
        cls.interprete = cls.compilar("interprete", [CORRE] + CPU)

    @classmethod
    def compilar(cls, nombre, fuentes, *opciones):
        exe = os.path.join(cls.dir, nombre + EXT)
        c = ejecutar(*cls.base, "-Wall", "-Wextra", *opciones, "-o", exe, *fuentes)
        if c.returncode or ("clang" in os.path.basename(cls.cc) and c.stderr.strip()):
            raise AssertionError(c.stderr)
        return exe

    def imagen(self, nombre, datos):
        ruta = os.path.join(self.dir, nombre)
        with open(ruta, "wb") as f:
            f.write(datos)
        return ruta

    def generar(self, imagen, nombre, *opciones):
        destino = os.path.join(self.dir, nombre)
        r = ejecutar(self.gen, "--imagen", imagen, "-o", destino, *opciones)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertEqual(sorted(os.listdir(destino)), sorted(ARCHIVOS))
        return destino

    def recompilado(self, gen):
        """El banco de pruebas con ese código generado"""
        fuentes = [f for f in ARCHIVOS if f.endswith(".c")]

        def una(f):
            o = os.path.join(gen, f[:-2] + ".o")
            c = ejecutar(*self.base, "-w", "-I", gen, "-c", "-o", o, os.path.join(gen, f))
            self.assertEqual(c.returncode, 0, c.stderr[:3000])
            return o

        with concurrent.futures.ThreadPoolExecutor(os.cpu_count() or 4) as hilos:
            objetos = list(hilos.map(una, fuentes))
        return self.compilar(os.path.basename(gen) + "run", [CORRE] + CPU + objetos, "-DCON_GENERADO", "-I", gen)

    def corre(self, exe, imagen, *traza):
        """(lo que dice, los accesos)"""
        salida = os.path.join(self.dir, "accesos.txt")
        r = ejecutar(exe, imagen, salida, *traza)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        with open(salida, "rb") as f:
            return r.stdout, f.read()

    def test_cada_instruccion_recompilada_hace_lo_del_interprete(self):
        """Con la traza, porque casi todas las fichas saltan a una dirección que se calcula al correr."""
        for semilla in (1, 2):
            with self.subTest(semilla=semilla):
                imagen, traza = self.imagen("%d.bin" % semilla, programa_konami.programa(semilla)[0]), os.path.join(self.dir, "%d.trace" % semilla)
                _, del_interprete = self.corre(self.interprete, imagen, traza)
                texto, accesos = self.corre(self.recompilado(self.generar(imagen, "gen%d" % semilla, "--trace", traza)), imagen)
                self.assertRegex(texto, r" [1-9]\d{4,} nativas y 0 interpretadas")
                self.assertTrue(accesos == del_interprete, "los accesos no son los mismos")

    def test_sigue_los_bancos(self):
        """Los bancos 1 y 2, a los que se llega con SETLN, y no el 3, que nadie pide."""
        rom = bytearray(0x80000)
        fijo = bytes.fromhex("48 5F00 38 01 A907 6000 38 02 A907 6000 3A07 5FFA 60 FE")     # lds / setln #1 / jsr 6000 / setln #2 / jsr / sta 5FFA / bra
        rom[0x78000:0x78000 + len(fijo)] = fijo
        for banco in (1, 2, 3):
            rom[banco * 0x2000:banco * 0x2000 + 3] = bytes((0x14, banco, 0x8F))             # adda #banco / rts
        rom[0x7FFFE:] = b"\x80\x00"
        gen = self.generar(self.imagen("bancos.bin", rom), "bancos")
        with open(os.path.join(gen, "prueba_gen.h"), encoding="utf-8") as f:
            self.assertEqual(sorted(re.findall(r"f_([0-9A-F]{5})\(", f.read())), ["02000", "04000", "78000"])

    def test_dos_corridas_escriben_lo_mismo(self):
        imagen = self.imagen("igual.bin", programa_konami.programa(3)[0])
        a, b = self.generar(imagen, "a"), self.generar(imagen, "b")
        for n in ARCHIVOS:
            with open(os.path.join(a, n), "rb") as f, open(os.path.join(b, n), "rb") as g:
                self.assertTrue(f.read() == g.read(), n)


if __name__ == "__main__":
    unittest.main()
