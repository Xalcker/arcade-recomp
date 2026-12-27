"""Pruebas de tools/medir_juego.py, tools/cables.py y tools/automatico.py con ROM inventadas, sin MAME.

    python -m unittest discover -s placas/namco-pacman/tests -p "test_medir_juego.py"
"""
import os
import random
import sys
import unittest

AQUI = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, AQUI)
sys.path.insert(0, os.path.join(os.path.dirname(AQUI), "tools"))
import automatico  # noqa: E402
import cables  # noqa: E402
import medir_juego as medir  # noqa: E402
import pac_compuertas  # noqa: E402
from comun import ErrorHerramienta, Rom  # noqa: E402

CAMBIA_3_Y_5 = ((0, 1, 2, 5, 4, 3, 6, 7), 0)
MAPA = "".join("mapa program %s\n" % " ".join(f) for f in sorted(medir.MAPA | medir.SIN_CHIP | medir.ROM)) + (
    "mapa program 5040-505f af00 none delegate\nmapa program 5060-506f af00 none ram\nmapa io 0000-0000 0000 none delegate\n")
CHIPS = "".join("chip :c%d %s\n" % x for x in enumerate(sorted(medir.CHIPS))) + "chip : Demo\n"
MANDOS = ("puerto IN0 ff\npuerto IN1 ff\npuerto DSW1 c9\npuerto DSW2 00\n" + "".join(
    "mando IN%d %02x P%d %s\n" % (j, 1 << i, j + 1, d) for j in (0, 1) for i, d in enumerate(medir.PALANCA)) +
    "mando IN0 10 Rack Test (Cheat)\nmando IN0 20 Coin 1\nmando IN0 40 Coin 2\nmando IN0 80 Service 1\nmando IN1 10 Service Mode\n"
    "mando IN1 20 1 Player Start\nmando IN1 40 2 Players Start\nmando IN1 80 Cabinet\nmando DSW1 03 Coinage\n")


def al_azar(n, semilla=1):
    return random.Random(semilla).randbytes(n)


def cruzar(visto, desde, c):
    """Lo que habría que grabar para que la placa vea eso: se busca byte a byte, sin usar nada de cables.py."""
    orden, elige, bits, fila = c
    grupo = len(orden) or 1
    crudo = bytearray(len(visto))
    for i, dato in enumerate(visto):
        cual = sum(((desde + i) >> b & 1) << k for k, b in enumerate(elige))
        de, inv = bits[fila[cual]]
        dato ^= inv
        crudo[i - i % grupo + (orden[i % grupo] if orden else 0)] = sum((dato >> k & 1) << b for k, b in enumerate(de))
    return bytes(crudo)


class Cables(unittest.TestCase):
    def test_encuentra_los_de_cada_clase(self):
        por_direccion = (CAMBIA_3_Y_5, ((7, 6, 5, 4, 3, 2, 1, 0), 0x81), (tuple(range(8)), 0x40))
        for nombre, c, n, desde in (
                ("derechos", cables.IGUALES, 0x1000, 0),
                ("los datos", ((), (), (CAMBIA_3_Y_5,), (0,)), 0x4000, 0x8000),
                ("los datos, invertidos", ((), (), (((1, 0, 2, 3, 4, 5, 6, 7), 0xF0),), (0,)), 0x1000, 0),
                ("las direcciones", (tuple(range(8, 16)) + tuple(range(8)), (), (cables.DERECHOS,), (0,)), 0x1000, 0x1000),
                ("las dos cosas", ((0, 4, 2, 6, 1, 5, 3, 7), (), (((0, 1, 2, 3, 6, 5, 4, 7), 0),), (0,)), 0x2000, 0),
                ("según la dirección", ((), (0, 5), por_direccion, (0, 1, 2, 0)), 0x4000, 0)):
            with self.subTest(cruza=nombre):
                visto = al_azar(n)
                crudo = cruzar(visto, desde, c)
                self.assertEqual(cables.enderezar(crudo, desde, c), visto)
                self.assertEqual(cables.cables_de(crudo, visto, desde), c)

    def test_cada_mitad_con_los_suyos(self):
        visto, a, b = al_azar(0x2000), ((), (), (CAMBIA_3_Y_5,), (0,)), ((1, 0), (), (cables.DERECHOS,), (0,))
        crudo = cruzar(visto[:0x1000], 0, a) + cruzar(visto[0x1000:], 0x1000, b)
        self.assertEqual(cables.tramos_de(crudo, visto), [(0, 0x1000, a), (0x1000, 0x1000, b)])

    def test_lo_que_no_se_entiende_no_se_inventa(self):
        self.assertIsNone(cables.tramos_de(al_azar(0x1000, 1), al_azar(0x1000, 2)))


class Medidas(unittest.TestCase):
    def leer(self, texto):
        return medir.leer_medida(texto)

    def test_el_mapa_y_los_chips(self):
        mapa, chips, *_ = self.leer(MAPA + CHIPS)
        self.assertEqual(medir.mapa_de(mapa, chips, "Demo"), (False, 0x40, 0x60))
        alta = MAPA.replace("0000-3fff 8000 rom none", "0000-3fff 0000 rom none\nmapa program 8000-bfff 0000 rom none")
        self.assertEqual(medir.mapa_de(self.leer(alta)[0], chips, "Demo"), (True, 0x40, 0x60))
        # El sonido y los sprites en otro lugar, y sin las filas que no hacen nada ni el puerto del vector
        otro = MAPA.replace("5040-505f af00", "5080-509f af00").replace("5060-506f af00", "50a0-50af af00")
        otro = "".join(x + "\n" for x in otro.splitlines() if " nop" not in x and " io " not in x)
        self.assertEqual(medir.mapa_de(self.leer(otro)[0], chips, "Demo"), (False, 0x80, 0xA0))
        for texto, dice in ((MAPA.replace("5040-505f af00", "50b0-50cf af00"), "sobra 50b0-50cf"),
                            (MAPA.replace("5060-506f af00 none ram", "5060-506f af00 none nop"), "sobra 5060-506f"),
                            (MAPA.replace("4c00-4fef a000", "4c00-4fef 0000"), "falta 4c00-4fef .*sobra 4c00-4fef|sobra 4c00-4fef .*falta 4c00-4fef"),
                            (MAPA + "mapa io 0006-0007 0000 none delegate\n", "sus puertos no son"),
                            (MAPA + "mapa opcodes 0000-3fff 0000 rom none\n", "opcodes")):
            with self.assertRaisesRegex(ErrorHerramienta, dice):
                medir.mapa_de(self.leer(texto)[0], chips, "Demo")
        with self.assertRaisesRegex(ErrorHerramienta, "AY-3-8910"):
            medir.mapa_de(mapa, chips | {"AY-3-8910A PSG"}, "Demo")

    def test_los_mandos(self):
        puertos, mandos = self.leer(MANDOS)[2:4]
        self.assertEqual(medir.mandos_de(puertos, mandos, 2), (medir.DE_PACMAN, False))
        con_boton = MANDOS.replace("mando IN1 10 Service Mode", "mando IN1 10 P1 Button 1").replace("mando IN1 80 Cabinet", "mando IN1 80 P2 Button 1")
        self.assertEqual(medir.mandos_de(*self.leer(con_boton)[2:4], 2)[0]["boton"], (0x1000, 0x8000))
        # Sin Start ni mueble de mesa, el segundo mando es para jugar a la vez
        sin = "".join(x + "\n" for x in MANDOS.splitlines() if "Start" not in x and "Cabinet" not in x)
        self.assertTrue(medir.mandos_de(*self.leer(sin)[2:4], 2)[1])
        for texto, dice in ((MANDOS.replace("mando IN0 02 P1 Left", "mando IN0 04 P1 Left"), "P1 Left"),
                            (MANDOS + "mando IN2 0f Trackball X\n", "Trackball X"), (MANDOS + "mando IN1 10 P1 Button 2\n", "P1 Button 2")):
            with self.assertRaisesRegex(ErrorHerramienta, dice):
                medir.mandos_de(*self.leer(texto)[2:4], 2)

    def test_la_salida_del_latch_que_abre_la_irq(self):
        for texto, cual in (("latch 0 1499\nlatch 1 3\nlatch 3 2\n", 0), ("latch 0 40\nlatch 1 1499\n", 1)):
            self.assertEqual(medir.salida_de_la_irq(self.leer(texto)[2]["latch"]), cual)
        for veces in ({0: 0, 1: 0}, {0: 1400, 1: 0, 4: 1400}, {}):
            with self.assertRaisesRegex(ErrorHerramienta, "qué salida del latch abre la IRQ"):
                medir.salida_de_la_irq(veces)

    def test_las_salidas_del_sonido_y_del_volteo(self):
        def pasos(nada, *encendida):
            res = [nada] * 17
            for i, v in encendida:
                res[1 + 2 * i] = v
            return res
        imagen = pasos(b"derecha", (3, b"volteada"))
        self.assertEqual(medir.salidas(pasos(False, (1, True)), imagen), (1, 3))
        self.assertEqual(medir.salidas(pasos(True), pasos(b"derecha")), (medir.SIN_SALIDA, medir.SIN_SALIDA))
        for suena, ve in ((pasos(False), imagen), (pasos(False, (0, True), (1, True)), imagen), (pasos(False, (1, True)), imagen[:-1] + [b"otra"]),
                          (pasos(True, (2, False)), imagen)):
            with self.assertRaisesRegex(ErrorHerramienta, "salida del latch"):
                medir.salidas(suena, ve)
        self.assertEqual(medir.programa_del_latch(0x80).pasos, 17)

    def test_como_salen_los_sprites(self):
        de_pacman = [(144, 98)] * 3 + [(144, 97)] * 5 + [(136, 97), (144, 105)]
        de_birdiy = [(128, 112)] * 8 + [(136, 112), (128, 104)]
        self.assertEqual(medir.como_salen(de_pacman), (3, 0))
        self.assertEqual(medir.como_salen(de_birdiy), (0, 1))
        for mal in (de_pacman[3:4] + de_pacman[:3] + de_pacman[4:], de_birdiy[:8] + de_pacman[8:], [(144, 99)] + de_pacman[1:]):
            with self.assertRaisesRegex(ErrorHerramienta, "dónde salen los sprites"):
                medir.como_salen(mal)
        self.assertEqual(medir.programa_de_los_sprites(0xA0, 1, 2).pasos, 11)

    def test_el_sprite_que_mas_se_ve(self):
        gfx, proms = bytearray(0x2000), bytearray(0x120)
        with self.assertRaisesRegex(ErrorHerramienta, "ningún sprite se ve"):
            medir.sprite_visible(gfx, proms)
        gfx[0x1000 + 64 * 5:0x1040 + 64 * 5] = b"\x0F" * 64        # todo del número 1
        gfx[0x1000 + 64 * 9] = 0xFF
        proms[7] = 0x3F
        proms[0x20 + 4 * 2 + 1] = 7
        self.assertEqual(medir.sprite_visible(gfx, proms), (5, 2))

    def test_el_vector(self):
        self.assertEqual(medir.vector_de(1000, []), ((), (), 0))
        self.assertEqual(medir.vector_de(0, [(0xFA, 0x3F78, 0x30B0, 1), (0xFC, 0x3FFC, 0x8D, 1200)]), (((0xFA, 0x78),), (0x3F78, 0x3FFC), 0x3FFC))
        with self.assertRaisesRegex(ErrorHerramienta, "ninguna interrupción"):
            medir.vector_de(0, [])


class Roms(unittest.TestCase):
    def test_un_archivo_que_no_entra_seguido(self):
        """La segunda mitad de cada uno va en 0x8000, y los gráficos llevan los cables cruzados."""
        visto = {"rom": al_azar(0x4000, 1) + bytes(0x4000) + al_azar(0x4000, 2), "gfx1": al_azar(0x2000, 3), "proms": al_azar(0x120, 4),
                 "namco": al_azar(0x200, 5)}
        c = ((0, 4, 2, 6, 1, 5, 3, 7), (), (cables.DERECHOS,), (0,))
        archivos = {"p%d" % i: visto["rom"][0x2000 * i:0x2000 * (i + 1)] + visto["rom"][0x8000 + 0x2000 * i:0x8000 + 0x2000 * (i + 1)] for i in (0, 1)}
        archivos.update(g=cruzar(visto["gfx1"], 0, c), c=visto["proms"], n=visto["namco"])
        roms = [Rom("p%d" % i, 0x4000, "0", "0", "maincpu", "%x" % (0x2000 * i), "good", "") for i in (0, 1)]
        roms += [Rom(n, len(archivos[n]), "0", "0", r, "0", "good", "") for n, r in (("g", "gfx1"), ("c", "proms"), ("n", "namco"))]
        tramos, trozos = medir.rom_de(roms, archivos, visto, True)
        self.assertEqual(tramos, (("gfx1", 0, 0x2000, c),))
        self.assertEqual(trozos, {"p0": ((0, 0x2000, 0), (0x2000, 0x2000, 0x8000)), "p1": ((0, 0x2000, 0x2000), (0x2000, 0x2000, 0xA000))})
        self.assertIn('"p0": ((0x0000, 0x2000, 0x0000), (0x2000, 0x2000, 0x8000),)', medir.rarezas_en_python({"demo": trozos}))
        archivos["p0"] = al_azar(0x4000, 9)
        with self.assertRaisesRegex(ErrorHerramienta, "maincpu en 0x0000"):
            medir.rom_de(roms, archivos, visto, True)


class Archivo(unittest.TestCase):
    def medida(self, **otro):
        m = medir.Medida((0xC9, 0), dict(medir.DE_PACMAN), False, (), (), ((), 0), {}, False)
        return m._replace(**otro)

    def test_los_sets_iguales_van_en_la_misma_fila(self):
        programa = (("rom", 0, 0xC000, ((), (), (CAMBIA_3_Y_5,), (0,))),)
        im2 = dict(im2=((0x3FFA, 0x3FFC), 0x3FFC))
        medidas = {"demo": self.medida(**im2), "demoa": self.medida(), "demob": self.medida(rom_alta=True, tramos=programa),
                   "democ": self.medida(rom_alta=True, tramos=programa, vector=((0xFA, 0x78),), im2=((0x3F78, 0x3FFC), 0x3FFC))}
        texto = medir.archivo("Demo", medidas)
        self.assertIn("    { .dsw = { 0xC9 }, .vector_cuadro = 0xFC },\n", texto)           # el padre primero, sin nombres; demoa cabe con él
        self.assertNotIn("demoa", texto)
        self.assertIn('.sets = "demob", .dsw = { 0xC9 }, .rom_alta = 1, PAC_TRAMOS(TRAMOS)', texto)
        self.assertIn(".vector = { { 0xFA, 0x78 } }", texto)
        self.assertEqual(texto.count("static const PacCables"), 1)
        self.assertIn("VECTORES[] = { 0x3F78, 0x3FFA, 0x3FFC }", texto)
        self.assertNotIn(".mandos", texto)
        self.assertNotIn(".a_la_vez", texto)
        self.assertNotIn(".mapa", texto)
        self.assertIn(".sonido = 0x80, .sprites = 0xA0, .nadie = 0x00, .irq = 1, .altavoz = PAC_SIN_SALIDA, .volteo = 3, .girados = 1,\n};",
                      medir.archivo("Demo", {"demo": self.medida(mapa=(0x80, 0xA0, 0, 1, medir.SIN_SALIDA, 3, 0, 1))}))
        self.assertIn('["democ"] = 0x3FFC', medir.irq_lua(medidas))
        self.assertIn("return { rutina = 0x38 }", medir.irq_lua({"demoa": medidas["demoa"]}))
        self.assertIn("return { vector = 0x3FFC }", medir.irq_lua({"demo": medidas["demo"]}))

    def test_dos_vectores_de_cuadro_son_dos_filas(self):
        texto = medir.archivo("Demo", {"demo": self.medida(im2=((0x3FFC,), 0x3FFC)), "demoa": self.medida(im2=((0x40,), 0x40)),
                                       "demob": self.medida()})
        self.assertIn(".vector_cuadro = 0xFC }", texto)
        self.assertIn('.sets = "demoa", .dsw = { 0xC9 }, .vector_cuadro = 0x40 }', texto)
        self.assertIn('.sets = "demob", .dsw = { 0xC9 } }', texto)


class Automatico(unittest.TestCase):
    def test_corre_todas_las_pruebas_de_la_placa(self):
        """Ninguna de las que hay queda fuera sin que se note, salvo la del validador, que la corre auto.py, y la del 68000."""
        dichas = {p.rsplit(".", 1)[1] for c in automatico.COMPUERTAS for p in c.pruebas}
        solo_aqui = "test_g6_la_partida_larga_de_cada_set_es_la_de_mame"
        hay = {n for n in dir(pac_compuertas.Pac) if n.startswith("test_g") and not n.startswith("test_g0") and "68000" not in n}
        self.assertEqual(dichas, hay | {solo_aqui})
        for c in automatico.COMPUERTAS:
            self.assertLessEqual(set(c.contra_mame), {p.rsplit(".", 1)[1] for p in c.pruebas})

    def test_lo_hecho_a_mano_no_se_toca(self):
        self.assertFalse(automatico.es_automatico("puckman"))


if __name__ == "__main__":
    unittest.main()
