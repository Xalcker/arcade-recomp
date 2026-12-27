"""Pruebas de tools/medir_juego.py sin ROM ni MAME: con gráficos, un mapeador y un CPS-B inventados se arma lo que dejaría MAME, y tiene que
salir el mismo reparto.

    python -m unittest discover -s placas/cps1/tests -p "test_medir_juego.py"
"""
import os
import random
import sys
import unittest

PLACA = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(PLACA, "tools"))
import medir_juego as medir  # noqa: E402
from comun import ErrorHerramienta  # noqa: E402

UNIDADES = 0x2000               # 512 KB de gráficos
# (tipos, ini, fin, banco) con bancos de 0x1000 unidades: el segundo tramo de sprites va antes en la ROM que el primero
MAPA = [("obj", 0x0000, 0x0FFF, 1), ("obj", 0x1000, 0x17FF, 0), ("s1", 0x1800, 0x1BFF, 0), ("s2", 0x2C00, 0x2DFF, 0), ("s3", 0x1E00, 0x1FFF, 0)]


def graficos(vacio=()):
    """ROM al azar, sin losetas repetidas ni vacías salvo en `vacio`: [(ini, fin)] en unidades."""
    azar = random.Random(1)
    gfx = bytearray(azar.getrandbits(UNIDADES * 64 * 8).to_bytes(UNIDADES * 64, "little"))
    for ini, fin in vacio:
        gfx[ini * 64:fin * 64] = b"\xff" * ((fin - ini) * 64)
    return bytes(gfx)


def pens(gfx, unidad, fila, derecha):
    """Los 8 píxeles de una fila de media unidad."""
    b = gfx[unidad * 64 + fila * 8 + (4 if derecha else 0):][:4]
    return [sum((b[p] >> 7 - x & 1) << p for p in range(4)) for x in range(8)]


def escenas(gfx, mapa=MAPA, banco=0x1000):
    """Lo que dejaría medir_video.lua: (las escenas, escenas.bin)."""
    lista, imagenes = [], []
    for tipo, (cols, filas, lado, unidades, _) in medir.TIPOS.items():
        total = 0x4000 // unidades
        tramo = medir.PASO // unidades
        codigos = [ini + k * tramo // 4 for ini in range(0, total, tramo) for k in range(4)]
        for n in range(0, len(codigos), cols * filas):
            trozo, imagen = codigos[n:n + cols * filas], bytearray(b"\xff" * (medir.ANCHO * medir.ALTO * 4))
            for i, codigo in enumerate(trozo):
                u = codigo * unidades
                r = next((r for r in mapa if r[0] == tipo and r[1] <= u <= r[2]), None)
                if not r:
                    continue
                base = r[3] * banco + u % banco
                for y in range(lado):
                    for k in range(lado // 8):
                        if lado == 8:
                            fila = pens(gfx, base, y, i % cols % 2 == 1)
                        else:           # cada fila de la loseta son 8 bytes por cada 16 píxeles
                            en_8 = y * (lado // 16) + k // 2
                            fila = pens(gfx, base + en_8 // 8, en_8 % 8, k % 2 == 1)
                        for x, pen in enumerate(fila):
                            imagen[((i // cols * lado + y) * medir.ANCHO + i % cols * lado + k * 8 + x) * 4 + 2] = pen * 17
            lista.append((tipo, tuple(trozo)))
            imagenes.append(bytes(imagen))
    return tuple(lista), b"".join(imagenes)


def banco_de(mapa, tam, tipo, unidad):
    """A qué unidad de la ROM lleva un mapeador, o None."""
    for tipos, ini, fin, b in mapa:
        if tipo in tipos and ini <= unidad <= fin:
            return b * tam + unidad % tam
    return None


class Mapeador(unittest.TestCase):
    def comprobar(self, gfx, mapa=MAPA):
        tam, sale = medir.mapa_de(*escenas(gfx, mapa), gfx)
        distintos = [(t, hex(u)) for t in medir.TIPOS for u in range(0, 0x4000, 0x80)
                     if banco_de(sale, tam, t, u) != banco_de([((t0,), *r) for t0, *r in mapa], 0x1000, t, u)]
        return tam, sale, distintos

    def test_sale_el_reparto_que_se_puso(self):
        tam, sale, distintos = self.comprobar(graficos())
        self.assertEqual(distintos, [])
        self.assertEqual(tam, 0x1000)
        self.assertEqual(len(sale), len(MAPA))

    def test_un_hueco_en_la_rom_no_parte_el_rango(self):
        # de 0x1200 a 0x1400 de los sprites del banco 0 no hay dibujo: se ve igual que si no llevara a ningún lado
        _, sale, distintos = self.comprobar(graficos([(0x200, 0x400)]))
        self.assertEqual(distintos, [])
        self.assertEqual(len(sale), len(MAPA))

    def test_los_bancos_son_los_mas_grandes_que_lo_explican(self):
        directo = [("obj", 0x0000, 0x0FFF, 0), ("s2", 0x1000, 0x1FFF, 1)]
        tam, sale, _ = self.comprobar(graficos(), directo)
        self.assertEqual((tam, sale), (0x20000, [(("obj",), 0x0000, 0x0FFF, 0), (("s2",), 0x1000, 0x1FFF, 0)]))

    def test_losetas_que_no_estan_en_la_rom(self):
        gfx = graficos()
        with self.assertRaisesRegex(ErrorHerramienta, "no hay un reparto"):
            medir.mapa_de(*escenas(gfx), bytes(len(gfx)))


VIDEO = "paleta 2a\ncapas 2e\nestrellas 00\nenciende 1 02\nenciende 2 04\nenciende 3 08\nescena 0 s1 0 40\n" \
        "prioridad 0 26\nprioridad 2 28\nprioridad 1 30\nprioridad 3 32\nfin\n"


class CpsB(unittest.TestCase):
    def test_los_registros(self):
        reg, lista = medir.leer_video(VIDEO)
        chip = medir.cpsb_de(reg)
        self.assertEqual(chip, (0x2E, (0x26, 0x30, 0x28, 0x32), 0x2A, (2, 4, 8)))
        self.assertEqual(medir.catalogo()[chip], "cps1_b04")
        self.assertEqual(lista, [("s1", [0, 0x40])])

    def test_una_medida_que_no_llego_al_final(self):
        with self.assertRaisesRegex(ErrorHerramienta, "no llegó al final"):
            medir.leer_video(VIDEO.replace("fin\n", ""))
        with self.assertRaisesRegex(ErrorHerramienta, "ningún registro"):
            medir.leer_video("error ningún registro del CPS-B enciende las capas\nfin\n")

    def test_falta_un_registro_de_prioridad(self):
        with self.assertRaisesRegex(ErrorHerramienta, "prioridad"):
            medir.cpsb_de(medir.leer_video(VIDEO.replace("prioridad 3 32\n", ""))[0])


def perfil(cpsb=None, botones=(), dip=(0xFF, 0xF4, 0x9F)):
    """Un perfil.txt con esos registros del CPS-B: {desplazamiento: (con los primos, con los primos por 257)}."""
    a, b = [0xFFFF] * 32, [0xFFFF] * 32
    for r, (x, y) in (cpsb or {}).items():
        a[r // 2], b[r // 2] = x, y
    es0 = [0xFFFF] * 4 + [0] * 8 + [0xFFFF] + [d << 8 | 0xFF for d in dip] + [0] * 144
    normales = ["boton p1.der 0c00 800000:ffff>fffe 800002:ffff>fffe", "boton p1.moneda 0000 ", "boton p1.moneda 0c00 800018:ffff>feff",
                "boton p1.start 0c00 800018:ffff>efff"]
    filas = [("cpsb140_a", a), ("cpsb1c0_a", [0] * 32), ("cpsb140_b", b), ("es0", es0)]
    return "\n".join([n + " " + " ".join("%04x" % v for v in f) for n, f in filas] + normales + list(botones) + ["fin"]) + "\n"


class ES(unittest.TestCase):
    def test_tres_botones_con_identificacion(self):
        es = medir.es_de(perfil({0x00: (9, 0x1209), 0x20: (4, 4)}))
        self.assertEqual((es["mul"], es["id_reg"], es["id"], es["in2_forma"]), ("CPS1_CUADRADO", "0x20", "0x0004", "CPS1_IN2_NADA"))
        self.assertEqual((es["in0"], es["in1"], es["dip"]), ("0x18", "0x0", "{ 0xFF, 0xF4, 0x9F }"))

    def test_seis_botones_con_multiplicador(self):
        # 3 x 5 en el registro 4 y su mitad alta en el 6; los botones 4 a 6, en el byte bajo de 0x36
        es = medir.es_de(perfil({0x04: (0x000F, 0x1E0F), 0x06: (0, 0x000F), 0x36: (0x00FF, 0x00FF)}, ["boton p1.b4 0c00 800176:00ff>00fe"]))
        self.assertEqual((es["mul"], es["id_reg"]), ("{ 0x00, 0x02, 0x04, 0x06 }", "CPS1_SIN"))
        self.assertEqual((es["in2"], es["in2_forma"]), ("0x176", "CPS1_IN2_BAJO"))

    def test_lo_que_la_placa_no_tiene(self):
        for boton, dice in (("boton p3.der 0c00 800176:ffff>fffe", "p3.der"), ("boton ?Dial 0c00 800176:ffff>fffe", "Dial")):
            with self.assertRaisesRegex(ErrorHerramienta, dice):
                medir.es_de(perfil({0x00: (9, 0x1209)}, [boton]))


class Archivo(unittest.TestCase):
    def test_los_sets_iguales_comparten_fila(self):
        es, mapa = (("cpsb", "0x140"),), (0x8000, ((("obj", "s1"), 0, 0x7FFF, 0),))
        b04, raro = (0x2E, (0x26, 0x30, 0x28, 0x32), 0x2A, (2, 4, 8)), (0x02, (0x04, 0x06, 0x08, 0x0A), 0x0E, (1, 2, 4))
        texto = medir.archivo("Mi juego", {"a": (es, b04, mapa, 0), "b": (es, raro, mapa, 0), "c": (es, b04, mapa, 0)}, 0x200000)
        self.assertIn('.sets = "a c"', texto)
        self.assertIn(".cpsb = &cps1_b04, .mapa = &MAPA", texto)
        self.assertIn("static const Cps1CpsB CPSB = { 0x02, { 0x04, 0x06, 0x08, 0x0A }, 0x0E, { 0x01, 0x02, 0x04 } };", texto)
        self.assertEqual(texto.count("static const Cps1Mapa"), 1)
        self.assertIn("{ CPS1_TILE_OBJ | CPS1_TILE_S1, 0x00000, 0x07FFF, 0 }", texto)


if __name__ == "__main__":
    unittest.main()
