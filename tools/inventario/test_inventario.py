"""Pruebas de las partes de Python de tools/inventario (la clasificación de diferencias del Z80 y los cambios de texto del K053260).
No compilan nada ni necesitan los repos de los juegos.

    python -m unittest discover -s tools/inventario -p "test_*.py"
"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import k053260_variantes as kv  # noqa: E402
import z80_diff as zd  # noqa: E402

BASE = "cb36538f 15 cc00 c955 8ce9 6751 b780 baf0 eda2 a866 0100 636d 158e d484 cc cf 1 1 0 0 W1 6751=15 P0"


def con(linea, campo, valor):
    t = linea.split()
    t[zd.CAMPOS.index(campo)] = valor
    return " ".join(t)


class ClasificacionZ80(unittest.TestCase):
    def test_clase_de_instruccion(self):
        self.assertEqual(zd.clase("3e000000"), "3E")
        self.assertEqual(zd.clase("cb414e63"), "CB 41")
        self.assertEqual(zd.clase("ed5f5046"), "ED 5F")
        self.assertEqual(zd.clase("dd36e25a"), "DD 36")
        self.assertEqual(zd.clase("fdcbb4ab"), "FD CB op=AB")

    def test_solo_r(self):
        a, b = zd.analizar(BASE), zd.analizar(con(BASE, "r", "d0"))
        self.assertEqual(zd.categorias(a, b), {"R"})

    def test_solo_xy(self):
        a, b = zd.analizar(BASE), zd.analizar(con(BASE, "af", "cc08"))     # F pasa de 00 a 08 (bit 3)
        self.assertEqual(zd.categorias(a, b), {"XY"})

    def test_banderas_documentadas_son_semantica(self):
        a, b = zd.analizar(BASE), zd.analizar(con(BASE, "af", "cc01"))     # bit de acarreo
        self.assertEqual(zd.categorias(a, b), {"semantica"})

    def test_ciclos(self):
        a, b = zd.analizar(BASE), zd.analizar(con(BASE, "cyc", "19"))
        self.assertEqual(zd.categorias(a, b), {"ciclos"})

    def test_mismas_escrituras_en_otro_orden(self):
        x = "d5c7e438 11 4043 3327 689d 8c8e 42d7 6228 b8ff 7f35 402f 886f 235e b12b 80 a4 1 1 2 0 W2 235e=9d 235f=68 P0"
        y = "d5c7e438 11 4043 3327 689d 8c8e 42d7 6228 b8ff 7f35 402f 886f 235e b12b 80 a4 1 1 2 0 W2 235f=68 235e=9d P0"
        self.assertEqual(zd.categorias(zd.analizar(x), zd.analizar(y)), {"orden"})

    def test_otra_escritura_es_semantica(self):
        y = BASE.replace("6751=15", "6751=16")
        self.assertEqual(zd.categorias(zd.analizar(BASE), zd.analizar(y)), {"semantica"})

    def test_igual_no_tiene_categorias(self):
        self.assertEqual(zd.categorias(zd.analizar(BASE), zd.analizar(BASE)), set())


FUENTE_K053260 = """static const uint8_t pan_tab[8][2] = {
    { 0, 0 }, { 127, 0 }, { 116, 52 }, { 104, 73 }, { 90, 90 }, { 73, 104 }, { 52, 116 }, { 0, 127 }
};
static void key_on(K053260Voice *v)
{
    v->position = 0;
    v->counter = 0x1000 - 64;
}
            if (rising & (1 << i))
                key_on(&k->v[i]);
            else if (!(d & (1 << i)))
                k->v[i].playing = 0;
        }
        k->keyon = d;
            sl += (v->output * v->volume * pan_tab[v->pan][0]) >> 6;
            sr += (v->output * v->volume * pan_tab[v->pan][1]) >> 6;
"""


class CambiosDeTexto(unittest.TestCase):
    def test_sin_interruptores_no_cambia_nada(self):
        self.assertEqual(kv.variante(FUENTE_K053260, 0, 0, 0), FUENTE_K053260)

    def test_pan(self):
        t = kv.variante(FUENTE_K053260, 1, 0, 0)
        self.assertIn("int32_t pan_tab", t)
        self.assertIn("{ 59870, 26656 }", t)
        self.assertIn(">> 15;", t)
        self.assertNotIn(">> 6;", t)

    def test_keyon(self):
        self.assertIn("v->position = v->kadpcm ? 1 : 0;", kv.variante(FUENTE_K053260, 0, 1, 0))

    def test_keyoff(self):
        self.assertIn("k->v[i].position = 0; k->v[i].output = 0;", kv.variante(FUENTE_K053260, 0, 0, 1))

    def test_la_salida_del_arnes_se_reconoce(self):
        linea = ("modo 4 (+ADPCM): 200 escenarios; con alguna muestra distinta: 49 (24.5 %); "
                 "muestras distintas: 34885 de 433479 (8.05 %); diferencia máxima: 54790; primera diferencia en la muestra 1667 de media")
        self.assertIsNotNone(kv.PATRON.match(linea))


if __name__ == "__main__":
    unittest.main()
