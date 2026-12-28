"""Pruebas del generador de código del Z80 y del bucle que lo corre (nucleos/z80_placa), con una placa de mentira y el programa
inventado de pruebas/programa_z80.py.

    python -m unittest discover -s nucleos/z80_gen

Hace falta clang, gcc o cc (sin compilador se saltan). No usan ninguna ROM.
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
sys.path.insert(0, os.path.join(AQUI, "pruebas"))
import programa_z80 as programa  # noqa: E402

ARCHIVOS = ["code_%02d.c" % i for i in range(32)] + ["dispatch.c", "prueba_gen.h"]
PLACA = os.path.join(AQUI, "pruebas", "placa_gen.c")
FUENTES = [os.path.join(NUCLEOS, "z80", "z80.c"), os.path.join(NUCLEOS, "bus_z80", "bus_z80.c")]
INCLUIR = [AQUI, os.path.join(AQUI, "pruebas")] + [os.path.join(NUCLEOS, *n.split("/")) for n in
                                                   ("bus_z80", "bus_z80/pruebas", "z80", "z80_placa", "m68k")]
EXT = ".exe" if os.name == "nt" else ""


def ejecutar(*cmd):
    return subprocess.run([str(c) for c in cmd], capture_output=True, encoding="utf-8", errors="replace", timeout=300)


class Generador(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.cc = shutil.which("clang") or shutil.which("gcc") or shutil.which("cc")
        if not cls.cc:
            raise unittest.SkipTest("sin compilador de C")
        cls.dir = tempfile.TemporaryDirectory()
        cls.addClassCleanup(cls.dir.cleanup)
        cls.base = [cls.cc, "-std=c99", "-Wall", "-Wextra", "-O1", "-D_CRT_SECURE_NO_WARNINGS"]
        for d in INCLUIR:
            cls.base += ["-I", d]
        cls.exe = os.path.join(cls.dir.name, "pruebagen" + EXT)
        c = ejecutar(*cls.base, "-o", cls.exe, PLACA, os.path.join(AQUI, "z80_gen.c"), *FUENTES)
        if c.returncode or ("clang" in os.path.basename(cls.cc) and c.stderr.strip()):
            raise AssertionError(c.stderr)
        cls.imagen = cls.escribir("programa.bin", programa.programa())

    @classmethod
    def escribir(cls, nombre, datos):
        ruta = os.path.join(cls.dir.name, nombre)
        with open(ruta, "wb") as f:
            f.write(datos)
        return ruta

    def generar(self, nombre, *extra, imagen=None):
        destino = os.path.join(self.dir.name, nombre)
        r = ejecutar(self.exe, "--imagen", imagen or self.imagen, "-o", destino, *extra)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        textos = {}
        for n in sorted(os.listdir(destino)):
            with open(os.path.join(destino, n), "rb") as f:
                textos[n] = f.read().decode("utf-8")
        return r.stdout, textos

    @staticmethod
    def etiquetas(textos):
        """Las direcciones de la ROM que tienen código generado"""
        return {int(x, 16) for t in textos.values() for f in re.split(r"^(?=int )", t, flags=re.MULTILINE) if f.startswith("int f_")
                for x in re.findall(r"^L_([0-9A-F]{4}):", f, re.MULTILINE)}

    @staticmethod
    def funciones_en_ram(textos):
        return {x for t in textos.values() for x in re.findall(r"^int (c\d\d_[0-9A-F]{4})\(.*\)$", t, re.MULTILINE)}

    def test_encuentra_el_codigo_de_cada_caso(self):
        salida, textos = self.generar("a", "-v")
        self.assertEqual(sorted(textos), sorted(ARCHIVOS))
        etiquetas = self.etiquetas(textos)
        for nombre, direccion in dict(programa.DESTINOS, **programa.CON_TABLAS).items():
            with self.subTest(caso=nombre):
                self.assertIn(direccion, etiquetas, "$%04X" % direccion)
        self.assertNotIn(programa.SOLO_EN_LA_TRAZA, etiquetas)
        self.assertFalse({a for a in etiquetas if 0x1000 <= a < 0x8000}, "ahí no hay ROM")
        self.assertIn("programa de 8 KB en 2 tramos, imagen sin verificar", salida)
        self.assertIn("vector $0300\n", salida)
        self.assertIn("vector $0FF0: no parece código\n", salida)
        self.assertIn("tabla tras la llamada a $0010\n", salida)
        self.assertIn("1 bytes tras la llamada a $0018\n", salida)
        self.assertIn("tabla en $0440 para la llamada a $0430\n", salida)
        self.assertIn("código que el programa arma en RAM: 2 rutinas\n", salida)
        self.assertEqual(self.funciones_en_ram(textos), {"c00_4120", "c01_4120"})
        self.assertIn("en_0000[4096]", textos["dispatch.c"])
        self.assertIn("en_8000[4096]", textos["dispatch.c"])

    def test_sin_las_heuristicas_faltan_los_destinos_de_las_tablas(self):
        etiquetas = self.etiquetas(self.generar("b", "--no-tables")[1])
        self.assertTrue(set(programa.DESTINOS.values()) <= etiquetas)
        self.assertFalse(set(programa.CON_TABLAS.values()) & etiquetas)

    def test_la_traza_agrega_lo_que_no_se_ve(self):
        traza = self.escribir("t.trace", b"00:%06X\n00:%06X\n00:004100\nbasura\n" % (programa.SOLO_EN_LA_TRAZA, programa.DESTINOS["bucle"]))
        salida, textos = self.generar("c", "--trace", traza)
        self.assertIn(programa.SOLO_EN_LA_TRAZA, self.etiquetas(textos))
        self.assertIn("2 más con las trazas (1 entradas de traza sin descubrir antes)", salida)

    def test_una_tabla_de_saltos_que_otra_tomo_por_codigo(self):
        """Tras la primera tabla (0x0140) va una lista de datos con la dirección de la segunda (0x0300): leída de más, la da por código. Sus
        tres rutinas tienen que salir de todos modos."""
        rom = bytearray(b"\xFF" * 0x1000)

        def pon(a, codigo):
            b = bytes.fromhex(codigo)
            rom[a:a + len(b)] = b
        # ld a,(4000) / ld hl,tabla / add a,a / ld e,a / ld d,0 / add hl,de / ld e,(hl) / inc hl / ld d,(hl) / ex de,hl / jp (hl)
        salta = "3A 00 40 21 %s 87 5F 16 00 19 5E 23 56 EB E9"
        pon(0x0000, "C3 00 01")
        pon(0x0100, salta % "40 01")
        pon(0x0140, "80 01 A0 01 00 03")
        pon(0x0180, salta % "00 03")
        pon(0x01A0, "AF C9")
        pon(0x0300, "05 02 46 02 5E 02 C9")
        for rutina in (0x0205, 0x0246, 0x025E):
            pon(rutina, "3E 01 32 00 40 C9")
        _, textos = self.generar("tapada", imagen=self.escribir("tapada.bin", bytes(rom)))
        self.assertLessEqual({0x0205, 0x0246, 0x025E}, self.etiquetas(textos))

    def test_es_determinista_y_no_reescribe_lo_que_sale_igual(self):
        _, antes = self.generar("d")
        self.assertEqual(antes, self.generar("e")[1])
        for texto in antes.values():
            self.assertNotIn("\r", texto)
        ruta = {n: os.path.join(self.dir.name, "d", n) for n in antes}
        with open(ruta["code_00.c"], "a", encoding="utf-8") as f:
            f.write("/* de otro programa */\n")
        for n in antes:
            os.utime(ruta[n], (1_000_000_000, 1_000_000_000))
        self.assertEqual(self.generar("d")[1], antes)
        self.assertEqual({n for n in antes if os.stat(ruta[n]).st_mtime != 1_000_000_000}, {"code_00.c"})

    def test_errores(self):
        self.assertEqual(ejecutar(self.exe).returncode, 2)
        self.assertEqual(ejecutar(self.exe, "--imagen", self.imagen).returncode, 2)
        self.assertEqual(ejecutar(self.exe, "--imagen", self.imagen, "-o", self.dir.name, "--no-existe").returncode, 2)
        r = ejecutar(self.exe, "--imagen", os.path.join(self.dir.name, "no-esta.bin"), "-o", os.path.join(self.dir.name, "x"))
        self.assertEqual(r.returncode, 1)
        self.assertIn("pruebagen: esta placa solo lee una imagen", r.stderr)

    def compilar(self, nombre):
        """El programa que corre a la vez el intérprete y lo generado en esa carpeta."""
        gen = os.path.join(self.dir.name, nombre)
        base = self.base + ["-DCON_GENERADO", "-I", gen, "-Wno-unused-label", "-Wno-unused-function"]
        fuentes = [PLACA] + FUENTES + [os.path.join(gen, n) for n in ARCHIVOS if n.endswith(".c")]

        def una(fuente):
            o = os.path.join(gen, os.path.basename(fuente) + ".o")
            c = ejecutar(*base, "-c", "-o", o, fuente)
            if c.returncode or ("clang" in os.path.basename(self.cc) and c.stderr.strip()):
                raise AssertionError("%s:\n%s" % (fuente, c.stderr))
            return o

        with concurrent.futures.ThreadPoolExecutor(4) as hilos:
            objetos = list(hilos.map(una, fuentes))
        exe = os.path.join(gen, "correr" + EXT)
        c = ejecutar(self.cc, "-o", exe, *objetos)
        self.assertEqual(c.returncode, 0, c.stderr)
        return exe

    def test_lo_generado_corre_como_el_interprete(self):
        """Con IM 2 y con IM 1: las mismas instrucciones, en los mismos ciclos, y ninguna de la ROM con el intérprete."""
        for im in (2, 1):
            with self.subTest(im=im):
                imagen = self.escribir("im%d.bin" % im, programa.programa(im))
                self.generar("im%d" % im, imagen=imagen)
                r = ejecutar(self.compilar("im%d" % im), imagen, "F0" if im == 2 else "00", 300)
                self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
                cuentas = dict(re.findall(r"(\w+) (\d+)", r.stdout.splitlines()[0]))
                self.assertEqual(cuentas["falta"], "0", r.stdout)
                for nombre in ("nativas", "ram", "espera", "entrada"):
                    self.assertGreater(int(cuentas[nombre]), 0, nombre)
                self.assertEqual(cuentas["interpretadas"], cuentas["ram"])
                self.assertGreater(int(cuentas["irq"]), 2900)
                self.assertEqual(int(cuentas["entrada"]), int(cuentas["irq"]) * (19 if im == 2 else 13))
                marcas = r.stdout.splitlines()[1].split()[1:]
                self.assertEqual(marcas[3:-1], ["01", "02", "03", "04", "77", "C3", "05", "06", "07", "08", "09", "0A", "0B"])
                self.assertIn(marcas[-1], ("10", "11"))
                # Al intérprete solo le queda la rutina de la RAM que no se le dijo al generador: tres instrucciones por vuelta
                self.assertLessEqual(abs(int(cuentas["ram"]) - 3 * int(marcas[1] + marcas[0], 16)), 3)
                # la última puede haber entrado sin que su manejador la haya contado todavía
                self.assertIn((int(cuentas["irq"]) - int(marcas[2], 16)) % 256, (0, 1))
                traza = {int(x, 16) for x in r.stdout.splitlines()[2].split()[1:]}
                self.assertTrue(set(programa.DESTINOS.values()) | set(programa.CON_TABLAS.values()) <= traza)
                self.assertTrue(all(a < 0x1000 or a >= 0x8000 for a in traza), "la traza es solo de la ROM")

    def test_lo_que_no_se_descubrio_lo_hace_el_interprete(self):
        self.generar("sin", "--no-tables")
        r = ejecutar(self.compilar("sin"), self.imagen, "F0", 20)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertNotIn(" falta 0 ", r.stdout)


if __name__ == "__main__":
    unittest.main()
