"""Pruebas del comparador del oráculo. Solo biblioteca estándar:

    python -m unittest discover -s tools/oraculo -p "test_*.py"
"""
import os
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import oraculo  # noqa: E402

CABECERA = """# oraculo 1
# juego simpsons
# emisor {emisor}
# hash fnv1a32
# region ram main 4000 2000
# region zram audio f000 800
# observa W main 1fc6 1fc7
# observa R main 1f81 1f81 primeras 2
"""


def volcado(emisor="recomp", cuerpo="", pie="# fin cuadros 3 fotogramas 4\n", cabecera=CABECERA):
    return cabecera.format(emisor=emisor) + cuerpo + pie


CUERPO_BASE = """W 0 main 1fc6 00
R 0 main 1f81 ef
H 1 11111111 22222222
W 1 main 1fc6 80
R 1 main 1f81 ff
R 1 main 1f81 ef
H 2 33333333 44444444
H 3 55555555 66666666
"""


class Base(unittest.TestCase):
    def setUp(self):
        self.dir = tempfile.TemporaryDirectory()
        self.addCleanup(self.dir.cleanup)

    def escribir(self, nombre, texto, binario=False):
        ruta = os.path.join(self.dir.name, nombre)
        with open(ruta, "wb") as f:
            f.write(texto if binario else texto.encode("ascii"))
        return ruta

    def leer(self, nombre, texto):
        return oraculo.Volcado.leer(self.escribir(nombre, texto))


class Lectura(Base):
    def test_valido(self):
        v = self.leer("a.txt", volcado(cuerpo=CUERPO_BASE))
        self.assertEqual(v.juego, "simpsons")
        self.assertEqual(len(v.hashes), 3)
        self.assertEqual(v.fin, (3, 4))
        self.assertEqual(v.hashes[2], [0x33333333, 0x44444444])
        self.assertEqual(len(v.eventos), 5)

    def test_crlf(self):
        v = oraculo.Volcado.leer(self.escribir("a.txt", volcado(cuerpo=CUERPO_BASE).replace("\n", "\r\n")))
        self.assertEqual(len(v.hashes), 3)

    def test_sin_magia(self):
        with self.assertRaisesRegex(oraculo.ErrorFormato, "primera línea"):
            self.leer("a.txt", "# simpsons: IRQ en 0x8F43, hash FNV-1a de 32 bits\nW 0 1FC6 00\n")

    def test_hash_con_regiones_de_menos(self):
        with self.assertRaisesRegex(oraculo.ErrorFormato, "declara 2 regiones"):
            self.leer("a.txt", volcado(cuerpo="H 1 11111111\n"))

    def test_evento_fuera_de_observa(self):
        with self.assertRaisesRegex(oraculo.ErrorFormato, "ninguna «observa»"):
            self.leer("a.txt", volcado(cuerpo="W 1 main 1fc0 00\n"))

    def test_cuadro_decrece(self):
        with self.assertRaisesRegex(oraculo.ErrorFormato, "menor que el anterior"):
            self.leer("a.txt", volcado(cuerpo="H 2 11111111 22222222\nW 1 main 1fc6 00\n"))

    def test_registros_tras_el_pie(self):
        with self.assertRaisesRegex(oraculo.ErrorFormato, "después del pie"):
            self.leer("a.txt", volcado(cuerpo=CUERPO_BASE) + "H 4 11111111 22222222\n")

    def test_valor_mal_formado(self):
        with self.assertRaisesRegex(oraculo.ErrorFormato, "valor"):
            self.leer("a.txt", volcado(cuerpo="W 1 main 1fc6 8\n"))

    def test_clave_de_cabecera_tras_registros(self):
        with self.assertRaisesRegex(oraculo.ErrorFormato, "cabecera"):
            self.leer("a.txt", volcado(cuerpo="W 0 main 1fc6 00\n# hash adler32\n"))

    def test_sin_pie_es_incompleto(self):
        v = self.leer("a.txt", volcado(cuerpo=CUERPO_BASE, pie=""))
        self.assertFalse(v.completo)
        self.assertEqual(v.ultimo_cuadro(), 2)


class Comparacion(Base):
    def comparar(self, cuerpo_a, cuerpo_b, **kw):
        a = self.leer("a.txt", volcado("mame", cuerpo_a, **kw))
        b = self.leer("b.txt", volcado("recomp", cuerpo_b, **kw))
        return oraculo.comparar(a, b)

    def test_iguales(self):
        r = self.comparar(CUERPO_BASE, CUERPO_BASE)
        self.assertTrue(r["iguales"])
        self.assertIsNone(r["primera"])
        self.assertEqual(r["cuadros_iguales"], 3)

    def test_primera_region_que_difiere(self):
        b = CUERPO_BASE.replace("H 2 33333333 44444444", "H 2 33333333 44444445")
        r = self.comparar(CUERPO_BASE, b)
        self.assertFalse(r["iguales"])
        self.assertEqual(r["primera"]["cuadro"], 2)
        self.assertIn("zram", r["primera"]["que"])
        self.assertNotIn(" ram (", r["primera"]["que"])
        regiones = {g["region"]: g for g in r["regiones"]}
        self.assertIsNone(regiones["ram"]["primer_cuadro"])
        self.assertEqual(regiones["zram"]["primer_cuadro"], 2)

    def test_diferencia_en_un_evento(self):
        # el mismo W llega un cuadro más tarde: el flujo difiere y el cuadro es el menor de los dos
        b = """W 0 main 1fc6 00
R 0 main 1f81 ef
H 1 11111111 22222222
R 1 main 1f81 ff
R 1 main 1f81 ef
H 2 33333333 44444444
W 2 main 1fc6 80
H 3 55555555 66666666
"""
        r = self.comparar(CUERPO_BASE, b)
        self.assertEqual(r["primera"]["cuadro"], 1)
        self.assertIn("W main 1fc6-1fc7", r["primera"]["que"])

    def test_el_hash_gana_el_empate(self):
        a = CUERPO_BASE
        b = CUERPO_BASE.replace("H 1 11111111 22222222", "H 1 11111111 22222223").replace(
            "W 1 main 1fc6 80", "W 1 main 1fc6 81")
        r = self.comparar(a, b)
        self.assertEqual(r["primera"]["cuadro"], 1)
        self.assertIn("hash", r["primera"]["que"])

    def test_primeras_limita_la_comparacion(self):
        # R main 1f81 tiene «primeras 2»: lo que venga después no cuenta
        a = CUERPO_BASE
        b = CUERPO_BASE.replace("R 1 main 1f81 ef", "R 1 main 1f81 00")
        r = self.comparar(a, b)
        self.assertTrue(r["iguales"], r)

    def test_distinto_valor_dentro_de_primeras(self):
        b = CUERPO_BASE.replace("R 0 main 1f81 ef", "R 0 main 1f81 ee")
        r = self.comparar(CUERPO_BASE, b)
        self.assertEqual(r["primera"]["cuadro"], 0)

    def test_ancho_distinto_es_distinto(self):
        a = "W 1 main 1fc6 0080\nH 1 11111111 22222222\n"
        b = "W 1 main 1fc6 80\nH 1 11111111 22222222\n"
        r = self.comparar(a, b, pie="# fin cuadros 1 fotogramas 1\n")
        self.assertFalse(r["iguales"])

    def test_valor_sin_registrar_comodin(self):
        a = "W 1 main 1fc6 -\nH 1 11111111 22222222\n"
        b = "W 1 main 1fc6 80\nH 1 11111111 22222222\n"
        r = self.comparar(a, b, pie="# fin cuadros 1 fotogramas 1\n")
        self.assertTrue(r["iguales"])

    def test_solo_se_compara_hasta_el_ultimo_cuadro_comun(self):
        a = volcado("mame", CUERPO_BASE)
        b = volcado("recomp", CUERPO_BASE.replace("H 3 55555555 66666666\n", "") .replace(
            "H 2 33333333 44444444\n", "H 2 33333333 44444444\n"), pie="# fin cuadros 2 fotogramas 4\n")
        r = oraculo.comparar(self.leer("a.txt", a), self.leer("b.txt", b))
        self.assertTrue(r["iguales"])
        self.assertEqual(r["limite"], 2)
        self.assertEqual(r["cuadros_comunes"], 2)

    def test_incompleto_se_avisa(self):
        r = self.comparar(CUERPO_BASE, CUERPO_BASE, pie="")
        self.assertTrue(any("incompleto" in x for x in r["avisos"]))

    def test_algoritmos_distintos(self):
        a = self.leer("a.txt", volcado("mame", CUERPO_BASE))
        b = self.leer("b.txt", volcado("recomp", CUERPO_BASE, cabecera=CABECERA.replace("fnv1a32", "adler32")))
        r = oraculo.comparar(a, b)
        self.assertTrue(any("algoritmos" in x for x in r["avisos"]))
        self.assertEqual(r["cuadros_comunes"], 0)

    def test_juegos_distintos(self):
        a = self.leer("a.txt", volcado("mame", CUERPO_BASE))
        b = self.leer("b.txt", volcado("recomp", CUERPO_BASE, cabecera=CABECERA.replace("simpsons", "ssriders")))
        self.assertTrue(oraculo.comparar(a, b)["errores"])

    def test_flujo_que_solo_esta_en_uno(self):
        cab_b = CABECERA + "# observa R main 1fca 1fca\n"
        a = self.leer("a.txt", volcado("mame", CUERPO_BASE))
        b = self.leer("b.txt", volcado("recomp", CUERPO_BASE + "R 3 main 1fca 00\n", cabecera=cab_b))
        r = oraculo.comparar(a, b)
        self.assertTrue(r["iguales"])
        self.assertTrue(any("1fca" in x and "solo está" in x for x in r["avisos"]))


class Legado(Base):
    LEGADO_RECOMP = ("# simpsons (recompilador): hash FNV-1a de 32 bits\nW 0 1FC6 00\nW 0 1FC7 00\nI 0\n"
                     "H 1 0f3e92aa 91c0d3b7\nW 1 1FC6 80\nI 1\n# cuadros 1, fotogramas 3\n")
    LEGADO_MAME = LEGADO_RECOMP.replace("(recompilador)", "").replace("# simpsons : hash", "x").replace(
        "# simpsons x", "x")

    def test_ida_y_vuelta_recomp(self):
        origen = self.escribir("o.txt", self.LEGADO_RECOMP.replace("\n", "\r\n"))
        v1 = os.path.join(self.dir.name, "v1.txt")
        out = os.path.join(self.dir.name, "leg.txt")
        self.assertEqual(oraculo.main(["importar", origen, "-o", v1]), 0)
        self.assertEqual(oraculo.main(["validar", v1]), 0)
        self.assertEqual(oraculo.main(["legado", v1, "--crlf", "-o", out]), 0)
        with open(origen, "rb") as f1, open(out, "rb") as f2:
            self.assertEqual(f1.read(), f2.read())

    def test_ida_y_vuelta_mame(self):
        texto = self.LEGADO_RECOMP.replace("# simpsons (recompilador): hash", "# simpsons: IRQ en 0x8F43, hash")
        origen = self.escribir("o.txt", texto)
        v1 = os.path.join(self.dir.name, "v1.txt")
        out = os.path.join(self.dir.name, "leg.txt")
        oraculo.main(["importar", origen, "-o", v1])
        oraculo.main(["legado", v1, "-o", out])
        with open(origen, "rb") as f1, open(out, "rb") as f2:
            self.assertEqual(f1.read(), f2.read())

    def test_legado_ignora_lo_que_no_existia(self):
        # un volcado v1 con más regiones, flujos y lecturas da el mismo formato anterior
        cab = CABECERA + "# region extra main 0 10\n# observa W audio f800 f801\n# observa R main 1fc4 1fc4\n"
        cuerpo = ("W 0 main 1fc6 00\nR 0 main 1f81 ef\nH 1 0f3e92aa 91c0d3b7 00000001\nW 1 audio f800 05\n"
                  "W 1 main 1fc6 80\nR 1 main 1fc4 00\n")
        v = self.leer("v.txt", volcado("recomp", cuerpo, pie="# fin cuadros 1 fotogramas 3\n", cabecera=cab))
        self.assertEqual(oraculo.exportar_legado(v), [
            "# simpsons (recompilador): hash FNV-1a de 32 bits", "W 0 1FC6 00", "H 1 0f3e92aa 91c0d3b7",
            "W 1 1FC6 80", "I 1", "# cuadros 1, fotogramas 3"])

    def test_huella_no_depende_de_la_cabecera(self):
        a = self.leer("a.txt", volcado("mame", CUERPO_BASE))
        b = self.leer("b.txt", volcado("recomp", CUERPO_BASE).replace("# juego simpsons", "# juego simpsons\n# nota x"))
        self.assertEqual(oraculo.huella(a), oraculo.huella(b))


class Hashes(unittest.TestCase):
    def test_fnv1a32(self):
        self.assertEqual(oraculo.fnv1a32(b""), 0x811C9DC5)
        self.assertEqual(oraculo.fnv1a32(b"a"), 0xE40C292C)
        self.assertEqual(oraculo.fnv1a32(b"foobar"), 0xBF9CF968)

    def test_adler32(self):
        import zlib
        for datos in (b"", b"a", b"Wikipedia", bytes(range(256)) * 300):
            self.assertEqual(oraculo.adler32(datos), zlib.adler32(datos))


if __name__ == "__main__":
    unittest.main()
