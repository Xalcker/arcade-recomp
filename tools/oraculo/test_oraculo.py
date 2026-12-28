"""Pruebas del comparador del oráculo. Solo biblioteca estándar:

    python -m unittest discover -s tools/oraculo -p "test_*.py"
"""
import json
import os
import random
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

    def test_un_set_que_empieza_con_cifra(self):
        texto = volcado(cuerpo=CUERPO_BASE).replace("# juego simpsons", "# juego 1941")
        self.assertEqual(self.leer("a.txt", texto).juego, "1941")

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


class DePaso(Base):
    """Comparar los eventos al leerlos da lo mismo que cargar los dos volcados."""

    def rutas(self, a, b):
        return self.escribir("a.txt", a), self.escribir("b.txt", b)

    def test_da_lo_mismo(self):
        cola = CUERPO_BASE + "W 4 main 1fc6 01\nR 4 main 1f81 01\n"          # el cuadro que quedó a medias no cuenta
        muchos = "W 0 main 1fc6 00\n" * 5 + "W 0 main 1fc7 -\n" + CUERPO_BASE.replace("R 0 main 1f81 ef\n", "")
        otro = lambda *x, **y: volcado(cuerpo=CUERPO_BASE.replace(*x), **y)
        a = volcado("mame", CUERPO_BASE)
        for a, b, iguales in (
                (a, volcado(cuerpo=CUERPO_BASE, pie="# fin cuadros 3 fotogramas 9\n"), True),
                (volcado("mame", cola), volcado(cuerpo=cola), True),
                (volcado("mame", muchos), volcado(cuerpo=muchos), True),
                (volcado("mame", muchos), volcado(cuerpo=muchos.replace("1fc7 -", "1fc7 12")), True),
                (a, volcado(cuerpo=CUERPO_BASE, pie="# fin cuadros 2 fotogramas 3\n"), True),
                (a, otro("R 1 main 1f81 ef", "R 1 main 1f81 00"), True),         # más allá de «primeras»
                (a, volcado(cuerpo=CUERPO_BASE, cabecera=CABECERA.replace("primeras 2", "primeras 1")), True),
                (a, otro("W 1 main 1fc6 80\nR 1 main 1f81 ff\n", "R 1 main 1f81 ff\nW 1 main 1fc6 80\n"), True),       # otro orden entre flujos
                (a, volcado(cuerpo=CUERPO_BASE + "R 3 main 1fca 00\n", cabecera=CABECERA + "# observa R main 1fca 1fca\n"), True),
                (a, otro("W 1 main 1fc6 80", "W 1 main 1fc6 81"), False),
                (a, otro("W 1 main 1fc6 80", "W 1 main 1fc6 0080"), False),
                (a, otro("W 1 main 1fc6 80\n", ""), False),
                (a, otro("W 1 main 1fc6 80\n", "W 1 main 1fc6 80\n" * 4), False),
                (a, volcado(cuerpo=CUERPO_BASE + "W 3 main 1fc6 81\n"), False),
                (a, otro("H 2 33333333", "H 2 33333334"), False),
                (a, otro("W 0 main 1fc6 00", "W 0 main 1fc6 01").replace("H 1 11111111", "H 1 11111112"), False),
                (a, volcado(cuerpo=CUERPO_BASE, cabecera=CABECERA.replace("fnv1a32", "adler32")), True),
                (a, volcado(cuerpo=CUERPO_BASE, cabecera=CABECERA.replace("simpsons", "ssriders")), False)):
            with self.subTest(b=b[-160:]):
                rutas = self.rutas(a, b)
                de_paso = oraculo._comparar_de_paso(*rutas)
                self.assertEqual(de_paso, oraculo.comparar(*map(oraculo.Volcado.leer, rutas)))
                self.assertEqual(de_paso["iguales"], iguales)

    def test_al_azar_da_lo_mismo(self):
        azar = random.Random(1)
        for caso in range(150):
            a = []
            for cuadro in range(6):
                a += ["%s %d main %s %02x\n" % (*x, azar.randrange(3)) for x in azar.choices(
                    [("W", cuadro, "1fc6"), ("W", cuadro, "1fc7"), ("R", cuadro, "1f81")], k=azar.randrange(5))]
                a.append("H %d 0000000%d 00000000\n" % (cuadro + 1, azar.randrange(2)))
            b = [x for x in a if azar.random() > 0.05 or x[0] == "H"]
            b = [x.replace("1fc6", "1fc7") if azar.random() < 0.05 else x for x in b]
            with self.subTest(caso=caso):
                # Una H cierra su cuadro: lo que sigue es del mismo número o de uno mayor
                rutas = self.rutas(*(volcado(e, "".join(x), "# fin cuadros %d fotogramas 9\n" % azar.randrange(3, 7)) for e, x in (("mame", a), ("recomp", b))))
                self.assertEqual(oraculo._comparar_de_paso(*rutas), oraculo.comparar(*map(oraculo.Volcado.leer, rutas)))

    def test_sin_pie_se_compara_como_siempre(self):
        rutas = self.rutas(volcado("mame", CUERPO_BASE), volcado(cuerpo=CUERPO_BASE, pie=""))
        self.assertIsNone(oraculo._comparar_de_paso(*rutas))
        self.assertTrue(any("incompleto" in x for x in oraculo.comparar_archivos(*rutas)["avisos"]))

    def test_lo_mal_formado_sigue_siendo_un_error(self):
        for malo in ("W 1 main 1fc6 8\n", "W 1 main 2000 80\n", "H 1 11111111\n", "W 1 main 1fc6 80\nW 0 main 1fc6 80\n", "X 1\n",
                     "H 1 11111111 22222222\nH 1 11111111 22222222\n", "W 1 main 1fc6 80\n# fin cuadros 1 fotogramas 1\nW 1 main 1fc6 80\n"):
            with self.subTest(malo=malo), self.assertRaises(oraculo.ErrorFormato):
                oraculo.comparar_archivos(*self.rutas(volcado("mame", malo), volcado("recomp", malo)))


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


def codificar_png(ancho, alto, rgb, filtros=(0,), color=2):
    """PNG de 8 bits con el filtro de cada fila tomado en ciclo de `filtros` (0 ninguno, 1 sub, 2 arriba, 3 media, 4 Paeth),
    para probar que `oraculo.leer_png` los deshace todos (los PNG de MAME usan los cinco)."""
    import struct
    import zlib
    bpp = 3 if color == 2 else 4
    if color == 6:
        rgb = b"".join(rgb[k:k + 3] + b"\xff" for k in range(0, len(rgb), 3))
    fila, previa, crudo = ancho * bpp, bytes(ancho * bpp), bytearray()
    for y in range(alto):
        cur = rgb[y * fila:(y + 1) * fila]
        f = filtros[y % len(filtros)]
        out = bytearray()
        for x in range(fila):
            a = cur[x - bpp] if x >= bpp else 0
            b = previa[x]
            c = previa[x - bpp] if x >= bpp else 0
            if f == 0:
                pred = 0
            elif f == 1:
                pred = a
            elif f == 2:
                pred = b
            elif f == 3:
                pred = (a + b) >> 1
            else:
                pa, pb, pc = abs(b - c), abs(a - c), abs(a + b - 2 * c)
                pred = a if pa <= pb and pa <= pc else (b if pb <= pc else c)
            out.append((cur[x] - pred) & 255)
        crudo += bytes([f]) + out
        previa = cur

    def trozo(tipo, datos):
        return struct.pack(">I", len(datos)) + tipo + datos + struct.pack(">I", zlib.crc32(tipo + datos) & 0xFFFFFFFF)

    return (b"\x89PNG\r\n\x1a\n" + trozo(b"IHDR", struct.pack(">IIBBBBB", ancho, alto, 8, color, 0, 0, 0)) +
            trozo(b"IDAT", zlib.compress(bytes(crudo))) + trozo(b"IEND", b""))


def imagen_de_prueba(ancho=7, alto=5, semilla=1):
    return bytes((x * 37 + y * 11 + c * 53 + semilla * 7) % 256 for y in range(alto) for x in range(ancho) for c in range(3))


class Imagenes(Base):
    """`oraculo.py imagenes`: capturas de MAME (0000.png...) contra las del programa del juego (cuadro_N.png)."""

    def carpetas(self):
        ref, otra = os.path.join(self.dir.name, "ref"), os.path.join(self.dir.name, "otra")
        os.makedirs(ref)
        os.makedirs(otra)
        return ref, otra

    def poner(self, carpeta, nombre, datos):
        with open(os.path.join(carpeta, nombre), "wb") as f:
            f.write(datos)

    def correr(self, *args):
        import contextlib
        import io
        salida, err = io.StringIO(), io.StringIO()
        with contextlib.redirect_stdout(salida), contextlib.redirect_stderr(err):
            rc = oraculo.main(["imagenes"] + list(args))
        return rc, salida.getvalue(), err.getvalue()

    def test_los_cinco_filtros_de_png_se_deshacen(self):
        img = imagen_de_prueba(9, 8)
        for filtros in ((0,), (1,), (2,), (3,), (4,), (1, 2, 3, 4, 0)):
            ruta = os.path.join(self.dir.name, "f.png")
            self.poner(self.dir.name, "f.png", codificar_png(9, 8, img, filtros))
            self.assertEqual(oraculo.leer_png(ruta), (9, 8, img), filtros)

    def test_rgba_se_lee_como_rgb(self):
        img = imagen_de_prueba(6, 4)
        self.poner(self.dir.name, "f.png", codificar_png(6, 4, img, (4,), color=6))
        self.assertEqual(oraculo.leer_png(os.path.join(self.dir.name, "f.png")), (6, 4, img))

    def test_escribir_y_leer_son_inversos(self):
        img = imagen_de_prueba(11, 3)
        ruta = os.path.join(self.dir.name, "e.png")
        oraculo.escribir_png(ruta, 11, 3, img)
        self.assertEqual(oraculo.leer_png(ruta), (11, 3, img))

    def test_capturas_identicas(self):
        ref, otra = self.carpetas()
        for j in range(3):
            img = imagen_de_prueba(semilla=j)
            self.poner(ref, "%04d.png" % j, codificar_png(7, 5, img, (4, 1, 3)))      # como MAME: filtros adaptativos
            self.poner(otra, "cuadro_%05d.png" % (250 * (j + 1)), codificar_png(7, 5, img))   # como el juego: sin filtro
        rc, salida, _ = self.correr(ref, otra)
        self.assertEqual(rc, 0, salida)
        self.assertIn("3 capturas comparadas: 3 idénticas, 0 distintas", salida)
        self.assertIn("IGUALES", salida)

    def test_un_pixel_distinto_se_cuenta_y_se_ubica(self):
        ref, otra = self.carpetas()
        img = bytearray(imagen_de_prueba(7, 5))
        self.poner(ref, "0000.png", codificar_png(7, 5, bytes(img), (2,)))
        img[(3 * 7 + 4) * 3 + 1] ^= 0x10                                       # el píxel (4, 3), canal verde
        self.poner(otra, "cuadro_00250.png", codificar_png(7, 5, bytes(img)))
        rc, salida, _ = self.correr(ref, otra, "--json")
        self.assertEqual(rc, 1)
        c = json.loads(salida)["capturas"][0]
        self.assertEqual((c["distintos"], c["maximo"], c["caja"]), (1, 16, [4, 3, 4, 3]))
        rc, salida, _ = self.correr(ref, otra)
        self.assertIn("1 píxeles distintos de 35", salida)
        self.assertIn("DIFERENCIAS", salida)

    def test_cada_y_primero_eligen_el_nombre(self):
        ref, otra = self.carpetas()
        img = imagen_de_prueba()
        self.poner(ref, "0000.png", codificar_png(7, 5, img))
        self.poner(ref, "0001.png", codificar_png(7, 5, img))
        self.poner(otra, "cuadro_01510.png", codificar_png(7, 5, img))
        self.poner(otra, "cuadro_01520.png", codificar_png(7, 5, img))
        self.assertEqual(self.correr(ref, otra, "--cada", "10", "--primero", "1510")[0], 0)
        self.assertEqual(self.correr(ref, otra, "--cada", "10", "--primero", "1510", "--n", "1")[0], 0)
        self.assertEqual(self.correr(ref, otra)[0], 2)                           # cuadro_00250.png no existe

    def test_tamanos_distintos_es_un_error(self):
        ref, otra = self.carpetas()
        self.poner(ref, "0000.png", codificar_png(7, 5, imagen_de_prueba(7, 5)))
        self.poner(otra, "cuadro_00250.png", codificar_png(8, 5, imagen_de_prueba(8, 5)))
        rc, salida, _ = self.correr(ref, otra)
        self.assertEqual(rc, 2)
        self.assertIn("7x5 contra 8x5", salida)

    def test_sin_capturas_o_con_un_archivo_que_no_es_png(self):
        ref, otra = self.carpetas()
        self.assertEqual(self.correr(ref, otra)[0], 2)                           # REF vacía
        self.poner(ref, "0000.png", b"no soy un png")
        self.poner(otra, "cuadro_00250.png", codificar_png(7, 5, imagen_de_prueba()))
        rc, _, err = self.correr(ref, otra)
        self.assertEqual(rc, 2)
        self.assertIn("no es un PNG", err)

    def test_diff_guarda_la_imagen_de_lo_que_difiere(self):
        ref, otra = self.carpetas()
        a, b = imagen_de_prueba(), bytearray(imagen_de_prueba())
        b[0] ^= 0xFF
        self.poner(ref, "0000.png", codificar_png(7, 5, a))
        self.poner(otra, "cuadro_00250.png", codificar_png(7, 5, bytes(b)))
        diff = os.path.join(self.dir.name, "diff")
        self.assertEqual(self.correr(ref, otra, "--diff", diff)[0], 1)
        ancho, alto, _ = oraculo.leer_png(os.path.join(diff, "cuadro_00250.png"))
        self.assertEqual((ancho, alto), (21, 5))                                # REF | OTRA | diferencia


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
