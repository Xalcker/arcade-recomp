"""Pruebas del generador de código del 68000, con una placa de mentira y el programa inventado de pruebas/programa.py.

    python -m unittest discover -s nucleos/m68k_gen

Hace falta clang, gcc o cc (sin compilador se saltan). No usan ninguna ROM. Que el código generado se comporte como el
intérprete se prueba con una placa de verdad (placas/cps1/tests/test_cps1_recomp.py).
"""
import os
import re
import shutil
import subprocess
import sys
import tempfile
import unittest

AQUI = os.path.dirname(os.path.abspath(__file__))
M68K = os.path.join(os.path.dirname(AQUI), "m68k")
sys.path.insert(0, os.path.join(AQUI, "pruebas"))
import programa  # noqa: E402

ARCHIVOS = ["code_%02d.c" % i for i in range(32)] + ["dispatch.c", "prueba_gen.h"]


def ejecutar(*cmd):
    return subprocess.run([str(c) for c in cmd], capture_output=True, encoding="utf-8", errors="replace", timeout=300)


class Generador(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cc = shutil.which("clang") or shutil.which("gcc") or shutil.which("cc")
        if not cc:
            raise unittest.SkipTest("sin compilador de C")
        cls.dir = tempfile.TemporaryDirectory()
        cls.exe = os.path.join(cls.dir.name, "pruebagen" + (".exe" if os.name == "nt" else ""))
        cmd = [cc, "-std=c99", "-Wall", "-Wextra", "-O1", "-D_CRT_SECURE_NO_WARNINGS", "-o", cls.exe]
        for d in (AQUI, M68K, os.path.join(M68K, "pruebas"), os.path.join(os.path.dirname(AQUI), "bus")):
            cmd += ["-I", d]
        cmd += [os.path.join(AQUI, "pruebas", "placa_prueba.c"), os.path.join(AQUI, "m68k_gen.c"),
                os.path.join(M68K, "m68k_dis.c"), os.path.join(M68K, "m68k.c")]
        c = ejecutar(*cmd)
        if c.returncode != 0:
            raise AssertionError(c.stderr)
        cls.imagen = os.path.join(cls.dir.name, "programa.bin")
        with open(cls.imagen, "wb") as f:
            f.write(programa.programa())

    @classmethod
    def tearDownClass(cls):
        cls.dir.cleanup()

    def generar(self, nombre, *extra):
        destino = os.path.join(self.dir.name, nombre)
        r = ejecutar(self.exe, "--imagen", self.imagen, "-o", destino, *extra)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        textos = {}
        for n in sorted(os.listdir(destino)):
            with open(os.path.join(destino, n), encoding="utf-8") as f:
                textos[n] = f.read()
        return r.stdout, textos

    def test_encuentra_el_codigo_de_cada_caso(self):
        salida, textos = self.generar("a")
        self.assertEqual(sorted(textos), sorted(ARCHIVOS))
        etiquetas = {int(x, 16) for t in textos.values() for x in re.findall(r"^L_([0-9A-F]{6}):", t, re.MULTILINE)}
        for nombre, direccion in programa.DESTINOS.items():
            with self.subTest(caso=nombre):
                self.assertIn(direccion, etiquetas, "$%06X" % direccion)
        self.assertEqual(salida.count("código que el programa arma en RAM"), 2, salida)
        despacho = textos["dispatch.c"]
        self.assertIn("copia_0[", despacho)
        self.assertIn("copia_1[", despacho)
        self.assertNotIn("copia_2[", despacho)
        self.assertIn("pc >= 0x%Xu && pc - 0x%Xu >= 0x10u && pc - 0x%Xu >= 0x10u" % (programa.TAM, programa.RAM_1,
                                                                                 programa.RAM_2), despacho)
        # cada función copiada se comprueba contra la memoria por separado
        self.assertIn("!en_copia(g, f_lo[i], f_fin[i])", despacho)

    def test_otra_rom_con_codigo(self):
        """Una segunda ROM lejos del programa (la BIOS de Neo Geo): se traducen las dos y los saltos se siguen de una a otra"""
        imagen = os.path.join(self.dir.name, "con_bios.bin")
        with open(imagen, "wb") as f:
            f.write(programa.programa(bios=True))
        destino = os.path.join(self.dir.name, "bios")
        r = ejecutar(self.exe, "--imagen", imagen, "--set", "bios", "-o", destino)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        textos = {}
        for n in os.listdir(destino):
            with open(os.path.join(destino, n), encoding="utf-8") as f:
                textos[n] = f.read()
        etiquetas = {int(x, 16) for t in textos.values() for x in re.findall(r"^L_([0-9A-F]{6}):", t, re.MULTILINE)}
        for nombre, direccion in (("arranque de la otra ROM", programa.BIOS_ARRANQUE), ("llamada por el programa", programa.BIOS_LLAMADA),
                                  ("llamada solo por la otra ROM", programa.SOLO_BIOS)):
            with self.subTest(caso=nombre):
                self.assertIn(direccion, etiquetas, "$%06X" % direccion)
        for nombre, direccion in programa.DESTINOS.items():
            with self.subTest(caso=nombre):
                self.assertIn(direccion, etiquetas, "$%06X" % direccion)
        # el hueco entre las dos ROM no es código, y el despachador no manda ninguna de las dos al intérprete
        self.assertFalse([e for e in etiquetas if programa.TAM <= e < programa.BIOS and e not in (programa.RAM_1, programa.RAM_2)
                          and not programa.RAM_1 <= e < programa.RAM_1 + 16 and not programa.RAM_2 <= e < programa.RAM_2 + 16])
        fuera = "pc - 0x%Xu >= 0x%Xu" % (programa.BIOS, programa.BIOS_TAM)
        self.assertEqual(textos["dispatch.c"].count(fuera), 2)

    def test_es_determinista(self):
        self.assertEqual(self.generar("b")[1], self.generar("c")[1])

    def test_no_reescribe_lo_que_sale_igual(self):
        """El build decide por la fecha qué recompilar: solo cambia la de los archivos que salen distintos o que faltaban"""
        _, antes = self.generar("f")
        ruta = {n: os.path.join(self.dir.name, "f", n) for n in antes}
        with open(ruta["code_00.c"], "a", encoding="utf-8") as f:
            f.write("/* de otro programa */\n")
        with open(ruta["code_01.c"], "r+b") as f:       # mismo tamaño y otro contenido
            f.write(b"#")
        os.remove(ruta["dispatch.c"])
        vieja = 1_000_000_000
        for n in antes:
            if n != "dispatch.c":
                os.utime(ruta[n], (vieja, vieja))
        _, despues = self.generar("f")
        self.assertEqual(despues, antes)                # el mismo contenido, y ningún archivo de más
        escritos = {n for n in antes if os.stat(ruta[n]).st_mtime != vieja}
        self.assertEqual(escritos, {"code_00.c", "code_01.c", "dispatch.c"})

    def test_mismos_bytes_en_todos_los_sistemas(self):
        self.generar("g")
        for n in ARCHIVOS:
            with open(os.path.join(self.dir.name, "g", n), "rb") as f:
                self.assertNotIn(b"\r", f.read(), n)

    def test_sin_las_heuristicas_de_tablas_faltan_los_destinos(self):
        _, textos = self.generar("d", "--no-tables", "--no-spec")
        todo = "".join(textos.values())
        for nombre in ("pares 1", "punteros 2", "tabla de Z, entrada 1", "objeto, la base antes", "objeto, la base después"):
            self.assertNotIn("L_%06X:" % programa.DESTINOS[nombre], todo, nombre)

    def test_errores(self):
        self.assertEqual(ejecutar(self.exe).returncode, 2)
        self.assertEqual(ejecutar(self.exe, "--imagen", self.imagen).returncode, 2)
        self.assertEqual(ejecutar(self.exe, "--imagen", self.imagen, "-o", self.dir.name, "--no-existe").returncode, 2)
        r = ejecutar(self.exe, "--imagen", os.path.join(self.dir.name, "no-esta.bin"), "-o", os.path.join(self.dir.name, "e"))
        self.assertEqual(r.returncode, 1)
        self.assertIn("pruebagen:", r.stderr)


if __name__ == "__main__":
    unittest.main()
