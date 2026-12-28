"""Pruebas de tools/medir_juego.py sin ROM ni MAME: con gráficos, un mapeador y un CPS-B inventados se arma lo que dejaría MAME, y tiene que
salir el mismo reparto.

    python -m unittest discover -s placas/cps1/tests -p "test_medir_juego.py"
"""
import collections
import hashlib
import os
import random
import sys
import tempfile
import unittest

PLACA = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(PLACA, "tools"))
sys.path.insert(0, os.path.join(PLACA, "tests"))
import medir_juego as medir  # noqa: E402
import test_cps1 as placa  # noqa: E402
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


class Estrellas(unittest.TestCase):
    """Una sola estrella de cada capa, en la columna y la línea que se le diga."""
    VALORES = (0x121, 0, 0, 0, 0)       # el fotograma 289: el pen 2 (288 / 16 = 18, y 18 % 16)

    def setUp(self):
        self.gfx = bytearray(b"\x0f" * 0x8000)
        self.gfx[8 * (2 * 256 + 16)] = 0x23             # capa 1: x = 67, y = 16
        self.gfx[8 * (2 * 256 + 19) + 4] = 0xE5         # capa 2: x = 69, y = 19, y con el bit 7 el pen es el 18 % 15
        self.imagen = bytearray(b"\xff\xff\xbb\x00" * (medir.ANCHO * medir.ALTO))
        self.pintar(3, 0, 0x812)
        self.pintar(5, 3, 0xA73)

    def pintar(self, x, y, color):
        i = 4 * (y * medir.ANCHO + x)
        self.imagen[i:i + 3] = bytes(17 * (color >> k & 15) for k in (0, 4, 8))

    def test_las_que_dibuja_la_placa(self):
        otra = ("s1", (0, 0x40))
        medir.comprobar_estrellas([("estrellas", self.VALORES)], bytes(self.imagen), bytes(self.gfx))
        medir.comprobar_estrellas([otra, ("estrellas", self.VALORES)], bytes(len(self.imagen)) + bytes(self.imagen), bytes(self.gfx))
        medir.comprobar_estrellas([otra], b"", b"")

    def test_otras(self):
        self.pintar(4, 0, 0x812)
        with self.assertRaisesRegex(ErrorHerramienta, "se ven 3 y tendrían que ser 2"):
            medir.comprobar_estrellas([("estrellas", self.VALORES)], bytes(self.imagen), bytes(self.gfx))

    def test_van_en_el_perfil_y_no_estorban_a_las_losetas(self):
        gfx = graficos()
        lista, imagenes = escenas(gfx)
        self.assertEqual(medir.mapa_de((("estrellas", self.VALORES),) + lista, bytes(self.imagen) + imagenes, gfx), medir.mapa_de(lista, imagenes, gfx))
        medidas = {"a": ((), (1, (2, 3, 4, 5), 6, (7, 8, 9)), (0x8000, ((("obj",), 0, 0x7FFF, 0),)), 0x30, ())}
        self.assertIn(".mapa = &MAPA, .estrellas = 0x30 } }", medir.archivo("Mi juego", medidas, 0x200000))


def perfil(cpsb=None, botones=(), dip=(0xFF, 0xF4, 0x9F)):
    """Un perfil.txt con esos registros del CPS-B: {desplazamiento: (con los primos, con los primos por 257)}."""
    a, b = [0xFFFF] * 32, [0xFFFF] * 32
    for r, (x, y) in (cpsb or {}).items():
        a[r // 2], b[r // 2] = x, y
    es0 = [0xFFFF] * 4 + [0] * 8 + [0xFFFF] + [d << 8 | 0xFF for d in dip] + [0] * 144
    normales = ["boton p1.der 0c00 800000:ffff>fffe 800002:ffff>fffe", "boton p1.moneda 0000 ", "boton p1.moneda 0c00 800018:ffff>feff",
                "boton p1.start 0c00 800018:ffff>efff", "boton prueba 0c00 800018:ffff>bfff"]
    if not any(b.startswith("boton p1.b1 ") for b in botones):
        normales += ["boton p1.b1 0c00 800000:ffff>ffef", "boton p1.b2 0c00 800000:ffff>ffdf", "boton p1.b3 0c00 800000:ffff>ffbf"]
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

    def test_un_registro_que_no_se_leyo(self):
        # sin IN2, el 0x36 del CPS-B sale «----» en las dos ventanas: ni inventa un espejo ni esconde que el CPS-B no contesta
        def sin_leer(texto):
            return "\n".join(" ".join(p[:28] + ["----"] + p[29:]) if p[0].startswith("cpsb") else " ".join(p)
                             for p in (x.split() for x in texto.splitlines())) + "\n"
        es = medir.es_de(sin_leer(perfil({0x00: (9, 0x1209), 0x20: (4, 4)})))
        self.assertEqual((es["id_reg"], es["id"]), ("0x20", "0x0004"))
        self.assertNotIn("cpsb_espejo", es)
        with self.assertRaisesRegex(ErrorHerramienta, "no contesta"):
            medir.es_de(sin_leer(perfil({r: (0, 0) for r in range(0, 0x40, 2)})))

    def test_lo_que_la_placa_no_tiene(self):
        for boton, dice in (("boton p5.der 0c00 800176:ffff>fffe", "p5.der"), ("boton ?Dial 0c00 800176:ffff>fffe", "Dial"),
                            ("boton p3.der 0c00 800176:00ff>00fe", "el jugador 3 no va como la placa sabe")):
            with self.assertRaisesRegex(ErrorHerramienta, dice):
                medir.es_de(perfil({0x00: (9, 0x1209)}, [boton]))

    def test_tres_y_cuatro_jugadores(self):
        def jugador(j, dir_):
            return ["boton p%d.%s 0c00 %x:00ff>%04x" % (j, n, dir_, 0xFF ^ 1 << k)
                    for k, n in enumerate(("der", "izq", "aba", "arr", "b1", "b2", "moneda", "start"))]
        # el multiplicador de 7 por 11 no contesta su mitad alta
        cpsb = {0x02: (0x004D, 0x9A4D), 0x36: (0x00FF, 0x00FF), 0x38: (0x00FF, 0x00FF)}
        tres = medir.es_de(perfil({k: v for k, v in cpsb.items() if k < 0x38}, jugador(3, 0x800176)))
        self.assertEqual((tres["extra"], tres["mul"], tres["id_reg"]), ("{ 0x176, 0x0 }", "{ 0x04, 0x06, 0x02, CPS1_SIN }", "CPS1_SIN"))
        cuatro = medir.es_de(perfil(cpsb, jugador(3, 0x800176) + jugador(4, 0x800178)))
        self.assertEqual((cuatro["extra"], cuatro["id_reg"]), ("{ 0x176, 0x178 }", "CPS1_SIN"))
        self.assertNotIn("extra", medir.es_de(perfil({0x00: (9, 0x1209)})))

        # qué cierra sus monedas
        self.assertNotIn("extra_cierre", cuatro)
        def cerrar(*lineas):
            return medir.es_de(perfil(cpsb, jugador(3, 0x800176) + jugador(4, 0x800178) + list(lineas)))
        es = cerrar("cierra p3.moneda 800174:0002", "cierra p4.moneda 800174:0008")
        self.assertEqual((es["extra_cierre"], es["extra_abre"]), ("0x174", "{ 0x02, 0x08 }"))
        self.assertNotIn("extra_cierre", cerrar("cierra p3.moneda ", "cierra p4.moneda "))
        for otra in ("800172:0008", "800174:0800", "800174:0000", ""):
            with self.assertRaisesRegex(ErrorHerramienta, "no se cierran como la placa sabe"):
                cerrar("cierra p3.moneda 800174:0002", "cierra p4.moneda " + otra)

        # el botón 3, con los de P1 y P2 y en sus mismos espejos
        b3 = ["boton p3.b3 0c00 800000:ffff>ff7f 800002:ffff>ff7f", "boton p4.b3 0c00 800000:ffff>7fff 800002:ffff>7fff"]
        self.assertNotIn("extra_b3", cuatro)
        self.assertEqual(cerrar(*b3)["extra_b3"], "1")
        with self.assertRaisesRegex(ErrorHerramienta, "solo uno de los jugadores 3 y 4"):
            cerrar(b3[0])
        with self.assertRaisesRegex(ErrorHerramienta, "el jugador 4 no va como la placa sabe"):
            cerrar(b3[0], b3[1].replace("7fff", "ff7f"))
        # y en la placa QSound, fuera del CPS-B
        qs = medir.es_de(perfil({0x00: (9, 0x1209)}, jugador(3, 0xF1C000) + ["cierra p3.moneda f1c004:0002"]))
        self.assertEqual((qs["extra"], qs["extra_cierre"], qs["extra_abre"]), ("{ 0x71C000, 0x0 }", "0x71C004", "{ 0x02, 0x00 }"))

    def test_sin_interruptor_de_prueba(self):
        texto = perfil({0x00: (9, 0x1209)})
        self.assertNotIn("sin_prueba", medir.es_de(texto))
        self.assertEqual(medir.es_de(texto.replace("boton prueba 0c00 800018:ffff>bfff\n", ""))["sin_prueba"], "1")

    def test_menos_de_tres_botones(self):
        uno, dos, tres = ("boton p1.b%d 0c00 800000:ffff>ff%s" % x for x in ((1, "ef"), (2, "df"), (3, "bf")))
        self.assertNotIn("botones", medir.es_de(perfil({0x00: (9, 0x1209)}, [uno, dos, tres])))
        self.assertEqual(medir.es_de(perfil({0x00: (9, 0x1209)}, [uno, dos]))["botones"], "2")
        with self.assertRaisesRegex(ErrorHerramienta, "primeros de tres: p1.b1, p1.b3"):
            medir.es_de(perfil({0x00: (9, 0x1209)}, [uno, tres]))


DESCIFRA = r"""
#include <stdio.h>
#include "cps1_juego.h"
int main(int argc, char **argv)
{
    static u8 crudo[0x8000], dos[2][0x8000];
    for (u32 i = 0; i < sizeof crudo; i++) crudo[i] = (u8)(i * 73u + (i >> 8) * 11u);
    kabuki_descifrar(&cps1_kabuki_3, crudo, dos[0], dos[1], 0, sizeof crudo);
    FILE *f = argc > 1 ? fopen(argv[1], "wb") : NULL;
    return !f || fwrite(dos, 1, sizeof dos, f) != sizeof dos || fclose(f);
}
"""


class Qsound(unittest.TestCase):
    PERFIL = perfil({0x00: (9, 0x1209)})

    def test_la_clave_y_si_el_68000_lee_la_rom_del_z80(self):
        cc = placa.compilador()
        if not cc:
            self.skipTest("sin compilador de C")
        with tempfile.TemporaryDirectory() as d:
            fuente, exe, salida = (os.path.join(d, n) for n in ("descifra.c", "descifra.exe", "salida.bin"))
            with open(fuente, "w", encoding="utf-8") as f:
                f.write(DESCIFRA)
            placa.compilar(cc, exe, [fuente])
            self.assertEqual(placa.ejecutar([exe, salida]).returncode, 0)
            with open(salida, "rb") as f:
                codigo, datos = f.read(0x8000), f.read() + bytes(0x20000)
        con = lambda zrom: self.PERFIL.replace("fin\n", "esqs 00ff 00ff\nzrom %s\nfin\n" % zrom)
        cerrada, abierta = con(" ".join(["0000"] * 8)), con(" ".join(["ff12"] * 8))
        self.assertEqual(medir.qsound_de(cerrada, lambda: (codigo, datos)), (("kabuki", "&cps1_kabuki_3"),))
        self.assertEqual(medir.qsound_de(abierta, lambda: (codigo, datos)), (("kabuki", "&cps1_kabuki_3"), ("z80_abierto", "1")))
        with self.assertRaisesRegex(ErrorHerramienta, "no es de las que la placa conoce"):
            medir.qsound_de(cerrada, lambda: (codigo[:99] + bytes([codigo[99] ^ 1]) + codigo[100:], datos))

    def test_un_set_sin_ella(self):
        self.assertEqual(medir.qsound_de(self.PERFIL, None), ())


class OrdenDeBytes(unittest.TestCase):
    def test_las_que_entran_derechas(self):
        Rom = collections.namedtuple("Rom", "nombre tam sha1 region offset estado")
        datos = [bytes(random.Random(k).randbytes(64)) for k in range(4)]
        region = bytearray(256)
        region[0:128:2], region[1:128:2] = datos[0], datos[1]
        region[128:192] = datos[2]                                              # derecha
        region[192:256:2], region[193:256:2] = datos[3][1::2], datos[3][0::2]   # intercambiada
        roms = [Rom("r%d" % k, 64, hashlib.sha1(datos[k]).hexdigest(), "maincpu", "%x" % d, "good") for k, d in enumerate((0, 1, 128, 192))]
        self.assertEqual([r.nombre for r in medir.sueltas(roms + [roms[0]._replace(region="gfx")])], ["r2", "r3"])
        self.assertEqual(medir.derechas(roms, bytes(region)), ("r2",))
        texto = {}
        exec(medir.rarezas_en_python({"a": ("r2",)}), texto)
        self.assertEqual(texto["RAREZAS"], {"a": {"sin_intercambio": ("r2",)}})


class Archivo(unittest.TestCase):
    def test_los_sets_iguales_comparten_fila(self):
        es, mapa = (("cpsb", "0x140"),), (0x8000, ((("obj", "s1"), 0, 0x7FFF, 0),))
        b04, raro = (0x2E, (0x26, 0x30, 0x28, 0x32), 0x2A, (2, 4, 8)), (0x02, (0x04, 0x06, 0x08, 0x0A), 0x0E, (1, 2, 4))
        qs = (("kabuki", "&cps1_kabuki_4"), ("z80_abierto", "1"))
        texto = medir.archivo("Mi juego", {"a": (es, b04, mapa, 0, ()), "b": (es, raro, mapa, 0, ()), "c": (es, b04, mapa, 0, ()),
                                           "d": (es, b04, mapa, 0, qs)}, 0x200000)
        self.assertIn('.sets = "a c",\n      .es = {', texto)
        self.assertIn('.sets = "d",\n      .kabuki = &cps1_kabuki_4, .z80_abierto = 1,\n      .es = {', texto)
        self.assertIn(".cpsb = &cps1_b04, .mapa = &MAPA", texto)
        self.assertIn("static const Cps1CpsB CPSB = { 0x02, { 0x04, 0x06, 0x08, 0x0A }, 0x0E, { 0x01, 0x02, 0x04 } };", texto)
        self.assertEqual(texto.count("static const Cps1Mapa"), 1)
        self.assertIn("{ CPS1_TILE_OBJ | CPS1_TILE_S1, 0x00000, 0x07FFF, 0 }", texto)


if __name__ == "__main__":
    unittest.main()
