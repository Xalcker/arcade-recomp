"""Pruebas de familias.py con un `mame -listxml` inventado: no necesitan MAME.

    python -m unittest discover -s tools/alta -p "test_familias.py"
"""
import contextlib
import io
import os
import re
import sys
import tempfile
import unittest

AQUI = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, AQUI)
import comun  # noqa: E402
import familias  # noqa: E402

Z80, M68K, M6502 = "Zilog Z80", "Motorola MC68000", "MOS Technology 6502"


def maquina(nombre, cpus, mas="", estado="good", control="joy", monedas=2, archivo="uno/uno.cpp"):
    return ('<machine name="%s" sourcefile="%s"%s>%s<chip type="audio" name="YM2151"/><input players="2" coins="%d"><control type="%s"/></input>'
            '<driver status="%s"/></machine>') % (nombre, archivo, mas, "".join('<chip type="cpu" name="%s"/>' % c for c in cpus), monedas, control, estado)


def leer(*maquinas):
    return familias.leer(io.BytesIO(("<mame>%s</mame>" % "".join(maquinas)).encode()))


class Leer(unittest.TestCase):
    def test_solo_los_juegos_de_arcade_jugables(self):
        fuera = [maquina("clon", [Z80], ' cloneof="a"'), maquina("bios", [Z80], ' isbios="yes"'), maquina("chip", [Z80], ' isdevice="yes" runnable="no"'),
                 maquina("mecanico", [Z80], ' ismechanical="yes"'), maquina("preliminar", [Z80], estado="preliminary"), maquina("sin_monedas", [Z80], monedas=0),
                 maquina("mahjong", [Z80], control="mahjong"), maquina("botones", [Z80], control="only_buttons"),
                 maquina("pinball", [Z80], archivo="pinball/x.cpp"), maquina("sin_cpu", []), '<machine name="vacia" sourcefile="x.cpp"/>']
        juegos = leer(maquina("a", [M68K, Z80]), *fuera, maquina("b", [Z80], estado="imperfect"))
        self.assertEqual([j.nombre for j in juegos], ["a", "b"])
        self.assertEqual((juegos[0].cpus, juegos[0].principal), (["68000 / 68010", "Z80"], "68000 / 68010"))

    def test_las_familias(self):
        for chip, esperada in (("Motorola MC68EC020", "68020 a 68040"), ("Hitachi HD6309E", "6809 / 6309 / Konami"), ("KONAMI CPU", "6809 / 6309 / Konami"),
                               ("Hitachi HD63701Y0", "6800 / 6803 / HD6301"), ("Motorola MC68705P5", "6805"), ("Sega 315-5051", "Z80"),
                               ("Ricoh RP2A03", "6502 y variantes"), ("NEC V30", "8086 / NEC V20 a V53"), ("Algo Raro", "Algo Raro"), ("Atari C012294 POKEY", None)):
            with self.subTest(chip=chip):
                self.assertEqual(familias.familia(chip), esperada)

    def test_repite_la_principal(self):
        a, b = leer(maquina("a", [Z80, Z80]), maquina("b", [M68K, Z80, Z80]))
        self.assertEqual((a.repite, b.repite), (True, False))


class Tablas(unittest.TestCase):
    HAY = {"Z80": "recompilador", "68000 / 68010": "intérprete"}

    def setUp(self):
        self.juegos = leer(maquina("a", [Z80]), maquina("b", [Z80, Z80]), maquina("c", [M68K, Z80], archivo="dos/dos.cpp"),
                           maquina("d", [M6502, Z80], archivo="dos/dos.cpp"), maquina("e", ["Intel 8751"]))

    def test_primero_las_que_hay_y_luego_la_que_mas_suma(self):
        self.assertEqual(familias.orden(self.juegos, self.HAY, 10), [("Z80", 2), ("68000 / 68010", 3), ("6502 y variantes", 4), ("MCS-51", 5)])
        self.assertEqual(len(familias.orden(self.juegos, self.HAY, 1)), 3)
        filas = familias.tabla_cpu(self.juegos, self.HAY).split("\n")
        self.assertEqual(filas[2], "| Z80 | recompilador | 4 | 2 | 2 (40.0 %) |")
        self.assertEqual(filas[4], "| 6502 y variantes | no | 1 | 1 | 4 (80.0 %) |")

    def test_las_placas(self):
        filas = familias.tabla_placas(self.juegos, self.HAY, {"dos/dos.cpp": 1}).split("\n")
        self.assertEqual(filas[2:], ["| `uno/uno.cpp` | 3 | 2 | 1 | - |", "| `dos/dos.cpp` | 2 | 1 | 0 | 1 |"])

    def test_lo_que_hay_sale_de_nucleos(self):
        with tempfile.TemporaryDirectory() as d:
            for n in ("z80", "z80_gen", "hd6301"):
                os.makedirs(os.path.join(d, "nucleos", n))
            self.assertEqual(familias.en_el_repo(d), {"Z80": "recompilador", "6800 / 6803 / HD6301": "intérprete"})
        self.assertEqual(familias.en_el_repo()["68000 / 68010"], "recompilador")


class Guia(unittest.TestCase):
    def test_poner(self):
        texto = "a\n<!-- cpu -->\nviejo\n<!-- /cpu -->\nb\n"
        nuevo = familias.poner(texto, "cpu", "x\ny")
        self.assertEqual(nuevo, "a\n<!-- cpu -->\nx\ny\n<!-- /cpu -->\nb\n")
        self.assertEqual(familias.poner(nuevo, "cpu", "x\ny"), nuevo)
        with self.assertRaises(comun.ErrorHerramienta):
            familias.poner(texto, "placas", "x")

    def test_la_guia_tiene_las_marcas_y_lo_que_nombra_existe(self):
        with open(familias.GUIA, encoding="utf-8") as f:
            texto = f.read()
        for nombre in ("total", "cpu", "placas"):
            familias.poner(texto, nombre, "x")
            self.assertRegex(texto, r"<!-- %s -->\n[^<]" % nombre)          # y no están vacías
        for enlace in re.findall(r"\]\(([^)#:]+)(?:#[^)]*)?\)", texto):
            self.assertTrue(os.path.exists(os.path.join(os.path.dirname(familias.GUIA), enlace)), enlace)

    def test_un_listado_vacio_es_un_error(self):
        with tempfile.TemporaryDirectory() as d:
            ruta = os.path.join(d, "x.xml")
            with open(ruta, "w", encoding="utf-8") as f:
                f.write("<mame/>")
            with contextlib.redirect_stderr(io.StringIO()) as e:
                self.assertEqual(familias.main(["--xml", ruta]), 2)
            self.assertIn("no hay ningún juego", e.getvalue())


if __name__ == "__main__":
    unittest.main()
