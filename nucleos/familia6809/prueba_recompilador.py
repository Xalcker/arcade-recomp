"""Lo que comparten las pruebas de los recompiladores de la familia del 6809 (nucleos/konami_gen y nucleos/m6809_gen): compilar el generador y el
intérprete, recompilar una imagen, correrla y leer sus accesos. No es una prueba: cada una la hereda y dice de qué CPU es.
"""
import concurrent.futures
import os
import shutil
import subprocess
import tempfile
import unittest

NUCLEOS = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ARCHIVOS = ["code_%02d.c" % i for i in range(32)] + ["dispatch.c", "prueba_gen.h"]
EXT = ".exe" if os.name == "nt" else ""


def ejecutar(*orden):
    return subprocess.run([str(a) for a in orden], capture_output=True, encoding="utf-8", errors="replace", timeout=600)


class Recompilador:
    CPU = ""            # "konami": nucleos/<cpu>, nucleos/<cpu>_gen y nucleos/<cpu>_placa
    OPCIONES = []       # las del compilador

    @classmethod
    def setUpClass(cls):
        cls.cc = shutil.which("clang") or shutil.which("gcc") or shutil.which("cc")
        if not cls.cc:
            raise unittest.SkipTest("sin compilador de C")
        d = tempfile.TemporaryDirectory()
        cls.addClassCleanup(d.cleanup)
        cls.dir = d.name
        cpu, gen = os.path.join(NUCLEOS, cls.CPU), os.path.join(NUCLEOS, cls.CPU + "_gen")
        cls.nucleo = [os.path.join(cpu, cls.CPU + ".c"), os.path.join(cpu, "pruebas", "banco.c")]
        cls.corredor = os.path.join(cpu, "pruebas", "test_%s.c" % cls.CPU)
        cls.base = [cls.cc, "-std=c99", "-O1", "-D_CRT_SECURE_NO_WARNINGS"] + cls.OPCIONES
        for i in (gen, os.path.join(gen, "pruebas"), os.path.join(cpu, "pruebas"), cpu, cpu + "_placa", os.path.join(NUCLEOS, "m68k")):
            cls.base += ["-I", i]
        cls.gen = cls.compilar("pruebagen", [os.path.join(gen, "pruebas", "pruebagen.c"), os.path.join(gen, cls.CPU + "_gen.c")] + cls.nucleo)
        cls.interprete = cls.compilar("interprete", [cls.corredor] + cls.nucleo)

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
        return self.compilar(os.path.basename(gen) + "run", [self.corredor] + self.nucleo + objetos, "-DCON_GENERADO", "-I", gen)

    def corre(self, exe, imagen, *traza):
        """(lo que dice, los accesos)"""
        salida = os.path.join(self.dir, "accesos.txt")
        r = ejecutar(exe, imagen, salida, *traza)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        with open(salida, "rb") as f:
            return r.stdout, f.read()

    def comparar(self, nombre, datos):
        """El programa recompilado hace los accesos del intérprete, sin que quede nada por interpretar. Con la traza, porque casi todas las
        fichas saltan a una dirección que se calcula al correr."""
        imagen, traza = self.imagen(nombre + ".bin", datos), os.path.join(self.dir, nombre + ".trace")
        _, del_interprete = self.corre(self.interprete, imagen, traza)
        texto, accesos = self.corre(self.recompilado(self.generar(imagen, nombre, "--trace", traza)), imagen)
        self.assertRegex(texto, r" [1-9]\d{4,} nativas y 0 interpretadas")
        self.assertTrue(accesos == del_interprete, "los accesos no son los mismos")

    def dos_corridas(self, datos):
        imagen = self.imagen("igual.bin", datos)
        a, b = self.generar(imagen, "a"), self.generar(imagen, "b")
        for n in ARCHIVOS:
            with open(os.path.join(a, n), "rb") as f, open(os.path.join(b, n), "rb") as g:
                self.assertTrue(f.read() == g.read(), n)
