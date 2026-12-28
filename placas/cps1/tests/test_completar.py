"""Pruebas de tools/completar.py sin ROM ni MAME: que no quede nada pendiente y que lo escrito a mano no se toque.

    python -m unittest discover -s placas/cps1/tests -p "test_completar.py"
"""
import os
import sys
import unittest

AQUI = os.path.dirname(os.path.abspath(__file__))
RAIZ = os.path.dirname(os.path.dirname(os.path.dirname(AQUI)))
sys.path.insert(0, os.path.join(RAIZ, "tools", "alta"))
sys.path.insert(0, os.path.join(os.path.dirname(AQUI), "tools"))
import completar  # noqa: E402
import comun  # noqa: E402
import nuevo_juego  # noqa: E402
import test_nuevo_juego as inventado  # noqa: E402

DESCRIBE = "demo: imagen de 384x224\n  262 líneas por cuadro, vblank en la 240\n  IRQ de nivel 2 en la línea 240, hasta que la CPU la atiende\n1 sets:\n"
PILAS = "demo: IRQ de vblank: 2999, atendidas: 2888\ndemo: pilas: supervisor FF7FA6-FF7FFC, usuario FF029E-FF07E2\n"
CABECERA = ("# oraculo 1\n# irq main 000cca\n# region ram main ff0000 10000\n# region ram_baja_sin_pila main ff0000 7f00\n"
            "# region ram_alta_sin_pila main ff8000 8000\n")
PERFIL = """    { .sets = "%s",
      .es = { .cpsb = 0x140, .mul = CPS1_CUADRADO, .id_reg = %s, .id = %s, .in2_forma = CPS1_IN2_NADA,
              .in0 = 0x18, .in1 = 0x0, .dip = { 0xFF, %s, 0x9F }, .latch = 0x180 },
      .video = { .cpsb = &cps1_b11, .mapa = &MAPA } },
"""


class Completar(unittest.TestCase):
    def archivos(self):
        """La ficha y el README que nuevo_juego.py deja para un juego inventado de CPS1."""
        roms = [inventado.rom("p", b"p" * 64, "maincpu", 0)]
        roms += [inventado.rom("g%d" % i, b"g" * 32 + bytes([i]), "gfx", i) for i in (0, 2, 4, 6)]
        maquinas = comun.leer_xml(inventado.xml(inventado.maquina("demo", roms, chips=(inventado.M68K, inventado.Z80, inventado.YM),
                                                                 driver="capcom/cps1.cpp")))[1]
        ficha = nuevo_juego.ficha_desde_mame.generar_ficha("0.289", maquinas, "demo")
        return ficha, nuevo_juego.esqueleto(maquinas, nuevo_juego.Informe(maquinas))["README.md"]

    def nuevos(self, ficha, *filas):
        return completar.renglones("demo", ficha, completar.lo_que_se_midio(DESCRIBE, PILAS, CABECERA),
                                   completar.perfiles("".join(PERFIL % f for f in filas or [("demo", "0x32", "0x0401", "0xFC")])))

    def test_no_queda_nada_pendiente(self):
        ficha, readme = self.archivos()
        self.assertIn(comun.PENDIENTE, comun.parsear_ficha(ficha)[1]["Regiones del oráculo"])
        campos = comun.parsear_ficha(completar.cambiar(ficha, self.nuevos(ficha)))[1]
        self.assertEqual([c for c, _ in comun.CAMPOS if comun.PENDIENTE in campos.get(c, "")], [])
        self.assertEqual([r[0] for r in comun.regiones_de_ficha(campos["Regiones del oráculo"])], ["ram", "ram_baja_sin_pila", "ram_alta_sin_pila"])
        self.assertIn("nace en 0xFF8000 y no bajó de 0xFF7FA6", campos["Regiones del oráculo"])
        self.assertIn("Se deja fuera 0xFF7F00-0xFF7FFF", campos["Regiones del oráculo"])
        self.assertNotIn(comun.PENDIENTE, completar.cambiar(readme, completar.del_readme(2, 3)))

    def test_lo_escrito_a_mano_se_queda(self):
        ficha, _ = self.archivos()
        ficha = ficha.replace("- Reloj efectivo del bus: " + comun.PENDIENTE, "- Reloj efectivo del bus: lo medí yo")
        self.assertIn("- Reloj efectivo del bus: lo medí yo", completar.cambiar(ficha, self.nuevos(ficha)))

    def test_si_los_sets_contestan_distinto_se_dice_cual(self):
        ficha, _ = self.archivos()
        texto = completar.cambiar(ficha, self.nuevos(ficha, ("demo demob", "0x32", "0x0401", "0xFC"), ("democ", "CPS1_SIN", "0", "0xFE")))
        self.assertIn("contesta 0x0401 en su registro 0x32 en `demo`, `demob`; no contesta ninguna identificación en `democ`", texto)
        self.assertIn("A 0xFF, B 0xFC y C 0x9F en `demo`, `demob`; A 0xFF, B 0xFE y C 0x9F en `democ`", texto)
        # y si contestan lo mismo, aunque sus perfiles difieran en otra cosa, una sola vez
        texto = completar.cambiar(ficha, self.nuevos(ficha, ("demo", "0x32", "0x0401", "0xFC"), ("demob", "0x32", "0x0401", "0xFC")))
        self.assertIn("contesta 0x0401 en su registro 0x32 (medido", texto)
        self.assertIn("A 0xFF, B 0xFC y C 0x9F.\n", texto)

    def test_el_mapa_dice_donde_van_los_jugadores_3_y_4(self):
        self.assertEqual(completar.mapa_con_extras(PERFIL), completar.MAPA_68000)
        tres, cuatro = (completar.mapa_con_extras(".extra = { 0x176, %s }" % x) for x in ("0x0", "0x178"))
        self.assertIn("| 0x800176 | Entradas de P3: joystick, botones 1 y 2, moneda y Start |\n  | 0x800180-0x80018F |", tres)
        self.assertIn("| 0x800178 | Entradas de P4: joystick, botones 1 y 2, moneda y Start |\n  | 0x800180-0x80018F |", cuatro)
        cierre = completar.mapa_con_extras(".extra = { 0x176, 0x178 }, .extra_cierre = 0x174,")
        self.assertIn("| 0x800174 | Bloqueo de monedas de P3 y P4 |\n  | 0x800176 |", cierre)

    def test_la_placa_qsound(self):
        roms = [inventado.rom("p", b"p" * 64, "maincpu", 0)]
        chips = (inventado.M68K, inventado.Z80, ("audio", "qsound", "QSound (HLE)", "60000000"))
        maquinas = comun.leer_xml(inventado.xml(inventado.maquina("demo", roms, chips=chips, dispositivos=("m68000", "z80", "93c46_8", "qsound_hle"),
                                                                 driver="capcom/cps1.cpp")))[1]
        ficha = nuevo_juego.ficha_desde_mame.generar_ficha("0.289", maquinas, "demo")
        juego = (PERFIL % ("demo", "0x32", "0x0401", "0xFC")).replace(
            ".es = {", ".kabuki = &cps1_kabuki_4, .z80_abierto = 1,\n .es = { .extra = { 0x71C000, 0x71C002 }, .extra_b3 = 1, .extra_cierre = 0x71C004,")
        medido = completar.lo_que_se_midio(DESCRIBE, PILAS, CABECERA + "# region comun_1 audio c000 1000\n# region comun_2 audio f000 1000\n")
        texto = completar.cambiar(ficha, completar.renglones("demo", ficha, medido, completar.perfiles(juego), juego))
        campos = comun.parsear_ficha(texto)[1]
        self.assertEqual([c for c, _ in comun.CAMPOS if comun.PENDIENTE in campos.get(c, "")], [])
        mapa = [x.split("|")[1].strip() for x in campos["CPU principal"].splitlines() if x.startswith("  | 0x")]
        self.assertEqual(mapa, sorted(mapa))
        self.assertEqual(mapa[-9:], ["0x900000-0x92FFFF", "0xF00000-0xF0FFFF", "0xF18000-0xF19FFF", "0xF1C000", "0xF1C002", "0xF1C004", "0xF1C006",
                                     "0xF1E000-0xF1FFFF", "0xFF0000-0xFFFFFF"])
        self.assertIn("| La ROM del Z80 como viene, cifrada", texto)
        self.assertIn("moneda y Start; el botón 3, en 0x800000 |", texto)
        self.assertNotIn("Latches de sonido", texto)
        self.assertIn("cps1_qsound.h`", campos["CPU de sonido y chips"])
        self.assertIn("EEPROM (128 bytes) sale borrada", campos["Almacenamiento"])
        self.assertIn("`comun_1` y `comun_2`", campos["Regiones del oráculo"])
        self.assertIn("La ROM del Z80, que este juego no deja leer", completar.mapa_con_extras(juego.replace(".z80_abierto = 1,", "")))
        self.assertIn("La placa tiene una EEPROM", "".join(completar.del_readme(3, 2, True).values()))

    def test_la_pila_arriba_del_todo_y_fuera_de_la_ram(self):
        for cabecera, dice in (("# irq main 10\n# region ram_baja_sin_pila main ff0000 ff00\n", "nace en 0x1000000 y no bajó"),
                               ("# irq main 10\n# region ram_baja_sin_pila main ff0000 10000\n", "no nace en la RAM de trabajo")):
            self.assertIn(dice, completar.regiones_y_pila(completar.lo_que_se_midio(DESCRIBE, PILAS, cabecera)))

    def test_lo_que_no_se_entiende_es_un_error(self):
        for hacer in (lambda: completar.lo_que_se_midio(DESCRIBE, "", CABECERA), lambda: completar.perfiles("nada"),
                      lambda: completar.perfiles(PERFIL.replace(".dip", ".otro") % ("demo", "0x32", "1", "0"))):
            self.assertRaises(comun.ErrorHerramienta, hacer)


if __name__ == "__main__":
    unittest.main()
