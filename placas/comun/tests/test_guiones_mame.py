"""Pruebas de los guiones de MAME comunes (placas/comun/mame), sin las ROM de ningún juego.

    python -m unittest discover -s placas/comun/tests -p "test_*.py"

Con MAME_EXE se corre el volcado común dentro de MAME (su intérprete de Lua; no hace falta ninguna ROM) sobre una máquina
inventada. Que el volcado, las capturas y las entradas de cada juego son los de su programa lo comprueban las pruebas de cada uno.
"""
import glob
import os
import re
import subprocess
import tempfile
import unittest
import zlib

import chasis

AQUI = os.path.dirname(os.path.abspath(__file__))
GUIONES = os.path.join(chasis.COMUN, "mame")
RAIZ = os.path.dirname(os.path.dirname(chasis.COMUN))
ORACULO = os.path.join(RAIZ, "tools", "oraculo", "oraculo.py")


def leer(ruta):
    with open(ruta, encoding="utf-8") as f:
        return f.read()


class SinRepetir(unittest.TestCase):
    """El volcado, las capturas y las reglas de la entrada están escritos una vez."""

    def guiones(self, nombre="*.lua"):
        rutas = glob.glob(os.path.join(RAIZ, "juegos", "*", "mame", nombre)) + glob.glob(os.path.join(RAIZ, "placas", "*", "mame", nombre))
        return [r for r in rutas if os.path.dirname(os.path.abspath(r)) != os.path.abspath(GUIONES)]

    def test_cada_volcado_es_una_tabla_sobre_el_comun(self):
        rutas = self.guiones("volcado_cuadros.lua")
        self.assertGreaterEqual(len(rutas), 6)
        for r in rutas:
            with self.subTest(guion=os.path.relpath(r, RAIZ)):
                self.assertTrue(re.search(r'^dofile\(aqui \.\. "(\.\./)+(placas/)?comun/mame/volcado_cuadros\.lua"\) \{', leer(r), re.M))

    def test_nadie_mas_escribe_el_formato_ni_la_regla_de_la_ficha(self):
        for r in self.guiones():
            with self.subTest(guion=os.path.relpath(r, RAIZ)):
                codigo = re.sub(r"--[^\n]*", "", leer(r))
                self.assertNotIn("# oraculo", codigo)
                self.assertNotRegex(codigo, r"//\s*40\)\s*\*\s*7")


class ElVolcado(unittest.TestCase):
    def correr(self, maquina, **entorno):
        mame = os.environ.get("MAME_EXE")
        if not mame:
            self.skipTest("define MAME_EXE con el ejecutable de MAME")
        d = tempfile.TemporaryDirectory()
        self.addCleanup(d.cleanup)
        limpio = {c: v for c, v in os.environ.items() if not c.startswith("MAME_") or c == "MAME_EXE"}
        # `pong` no tiene ROM; el equipo vacío de MAME (___empty) no sale con exit()
        r = subprocess.run([mame, "pong", "-rompath", d.name, "-video", "none", "-sound", "none", "-nothrottle", "-skip_gameinfo",
                            "-seconds_to_run", "5", "-autoboot_delay", "0", "-autoboot_script", os.path.join(AQUI, "maquina_falsa.lua")],
                           cwd=d.name, capture_output=True, encoding="utf-8", errors="replace", timeout=60,
                           env=dict(limpio, MAQUINA=maquina, COMUN=GUIONES.replace(os.sep, "/"), MAME_SALIDA=d.name, **entorno))
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertIn("ERROR ninguno", r.stdout, r.stdout + r.stderr)
        self.assertNotIn("volcado_cuadros.lua: ERROR", r.stdout)
        with open(os.path.join(d.name, "volcado.txt"), "rb") as f:
            return d.name, f.read().decode("utf-8"), r.stdout

    def test_un_68000_con_su_z80(self):
        d, volcado, salida = self.correr("68000", MAME_IRQS="4", MAME_BINARIOS="1")
        ram = bytearray((i * 7 + i // 256) & 0xFF for i in range(0xC00))
        cuadros = []
        for cambio, valor, zram in ((None, 0, [0, 0, 0, 0]), (None, 0, [1, 2, 3, 4]), (0x500, 0xEE, [9, 2, 3, 4]),
                                    (0xBFF, 0x11, [9, 2, 3, 4])):
            if cambio is not None:
                ram[cambio] = valor
            n = len(cuadros) + 1
            with open(os.path.join(d, "cuadro_%05d.bin" % n), "rb") as f:
                self.assertEqual(f.read(), bytes(ram) + bytes(zram))        # sin la región que ya va dentro de otra
            cuadros.append("H %d %08x %08x %08x" % (n, zlib.adler32(ram), zlib.adler32(bytes(zram)), zlib.adler32(ram[0x10:0x600])))
        self.assertEqual(volcado.split("\n"), [
            "# oraculo 1", "# juego falso", "# set inventado", "# emisor mame 0.0", "# irq main 001234", "# hash adler32",
            "# region ram main 100000 c00", "# region zram audio 8000 4", "# region ram_sin_pila main 100010 5f0",
            "# nota una nota", "# entrada a mano",
            "# observa W main 300000 300003", "# observa W main 400000 400001", "# observa R main 500000 500001 primeras 2",
            "# observa W audio 0002 0004",
            "W 0 main 300000 abcd",
            cuadros[0], "W 1 main 300000 ab", "W 1 main 300003 cd", "W 1 main 400001 22", "R 1 main 500000 0001", "R 1 main 500000 0002",
            cuadros[1], "W 2 audio 0003 5a", cuadros[2], cuadros[3], "# fin cuadros 4 fotogramas 2", ""])
        self.assertIn("SALIO true\tENTRADAS 0,1", salida)

    def test_una_cpu_de_8_bits(self):
        d, volcado, salida = self.correr("ocho")
        self.assertEqual(volcado.split("\n"), [
            "# oraculo 1", "# juego ocho", "# set inventado", "# emisor mame 0.0", "# irq main 8010", "# hash fnv1a32",
            "# region ram main 4000 1", "# observa R main 1fc4 1fc4",
            "H 1 e40c292c",                                                 # el FNV-1a de «a»
            "R 1 main 1fc4 7f", "# fin cuadros 1 fotogramas 1", ""])
        self.assertIn("SALIO false", salida)

    def test_las_opciones_y_el_formato(self):
        completo = self.correr("68000", MAME_IRQS="4")[1]
        d, salteado, _ = self.correr("68000", MAME_IRQS="4", MAME_CADA="2")
        self.assertEqual(salteado, re.sub(r"H [13] .*\n", "", completo))
        self.assertEqual(glob.glob(os.path.join(d, "*.bin")), [])
        self.assertNotIn("\nH ", self.correr("68000", MAME_IRQS="4", MAME_CADA="0")[1])
        self.assertTrue(self.correr("68000", MAME_HASTA="1", MAME_IRQS="0")[1].endswith("# fin cuadros 2 fotogramas 2\n"))
        r = subprocess.run([chasis.sys.executable, ORACULO, "validar", os.path.join(d, "volcado.txt")], capture_output=True, encoding="utf-8",
                           errors="replace", env=dict(os.environ, PYTHONUTF8="1"))
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)


if __name__ == "__main__":
    unittest.main()
