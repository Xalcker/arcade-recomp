"""Pruebas de ficha_desde_mame.py y validar_juego.py con un juego inventado (sin datos de ningún juego real).

    python -m unittest discover -s tools/alta -p "test_*.py"
"""
import contextlib
import datetime
import hashlib
import io
import os
import re
import shutil
import sys
import tempfile
import unittest
import xml.etree.ElementTree as ET
import zlib

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "oraculo"))
import comun  # noqa: E402
import dips  # noqa: E402
import ficha_desde_mame  # noqa: E402
import validar_juego  # noqa: E402

sys.path.insert(0, os.path.join(dips.RAIZ, "placas", "comun", "tools"))
import dips_menu  # noqa: E402

# Contenido inventado de las "ROMs" del juego de prueba
ROMS = {
    "demo": {"demo1.bin": b"A" * 64, "demo2.bin": b"B" * 32},
    "demoa": {"demoa1.bin": b"C" * 64},
}


def _rom_xml(nombre, datos, region, offset, merge=None):
    crc = "%08x" % (zlib.crc32(datos) & 0xFFFFFFFF)
    sha1 = hashlib.sha1(datos).hexdigest()
    m = ' merge="%s"' % merge if merge else ""
    return '\t\t<rom name="%s"%s size="%d" crc="%s" sha1="%s" region="%s" offset="%s"/>\n' % (
        nombre, m, len(datos), crc, sha1, region, offset)


def _maquina(nombre, roms_xml, cloneof=None, chips=None, driver="demo/demo.cpp"):
    chips = chips or [("cpu", "maincpu", "Motorola MC68000", "8000000"), ("cpu", "audiocpu", "Zilog Z80", "4000000"),
                      ("audio", "ymsnd", "YM2151 OPM", "3579545")]
    c = "".join('\t\t<chip type="%s" tag="%s" name="%s" clock="%s"/>\n' % x for x in chips)
    clon = ' cloneof="%s" romof="%s"' % (cloneof, cloneof) if cloneof else ""
    return (
        '\t<machine name="%s" sourcefile="%s"%s>\n\t\t<description>Demo %s</description>\n\t\t<year>1990</year>\n'
        '\t\t<manufacturer>Prueba</manufacturer>\n%s'
        '\t\t<device_ref tag=":maincpu" name="m68000"/>\n\t\t<device_ref tag=":eeprom" name="er5911_8"/>\n%s'
        '\t\t<display tag="screen" type="raster" rotate="0" width="288" height="224" refresh="59.18" pixclock="6000000" '
        'htotal="384" hbend="16" hbstart="304" vtotal="264" vbend="16" vbstart="240" />\n'
        '\t\t<input players="2" coins="2" service="yes">\n\t\t\t<control type="joy" player="1" buttons="2" ways="8"/>\n'
        '\t\t\t<control type="joy" player="2" buttons="2" ways="8"/>\n\t\t</input>\n'
        '\t\t<driver status="good" emulation="good" savestate="supported"/>\n\t</machine>\n'
        % (nombre, driver, clon, nombre, roms_xml, c)
    )


def xml_demo(con_bootleg=False):
    r_padre = _rom_xml("demo1.bin", ROMS["demo"]["demo1.bin"], "maincpu", "0") + \
        _rom_xml("demo2.bin", ROMS["demo"]["demo2.bin"], "audiocpu", "0")
    r_clon = _rom_xml("demoa1.bin", ROMS["demoa"]["demoa1.bin"], "maincpu", "0") + \
        _rom_xml("demo2.bin", ROMS["demo"]["demo2.bin"], "audiocpu", "0", merge="demo2.bin")
    cuerpo = _maquina("demo", r_padre) + _maquina("demoa", r_clon, cloneof="demo")
    if con_bootleg:
        cuerpo += _maquina("demob", _rom_xml("b.bin", b"Z" * 16, "maincpu", "0"), cloneof="demo",
                           chips=[("cpu", "maincpu", "Motorola MC68000", "8000000"), ("audio", "oki", "OKI6295", "1000000")])
    # un dispositivo, que debe omitirse
    cuerpo += '\t<machine name="m68000" isdevice="yes" runnable="no"><description>CPU</description></machine>\n'
    return '<?xml version="1.0"?>\n<mame build="0.289 (mame0289)">\n%s</mame>\n' % cuerpo


def ejecutar(modulo, args):
    """(código de salida, texto de stdout, texto de stderr)"""
    salida, error = io.StringIO(), io.StringIO()
    with contextlib.redirect_stdout(salida), contextlib.redirect_stderr(error):
        rc = modulo.main(args)
    return rc, salida.getvalue(), error.getvalue()


class Base(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.mkdtemp(prefix="alta_test_")
        self.addCleanup(shutil.rmtree, self.tmp, True)
        self.xml = os.path.join(self.tmp, "demo.xml")
        with open(self.xml, "w", encoding="utf-8", newline="\n") as f:
            f.write(xml_demo(con_bootleg=True))
        self.juegos = os.path.join(self.tmp, "juegos")
        self.carpeta = os.path.join(self.juegos, "demo")

    def generar(self, *extra):
        return ejecutar(ficha_desde_mame, ["demo", "--xml", self.xml, "--carpeta", self.juegos] + list(extra))

    def validar(self, *extra):
        return ejecutar(validar_juego, [self.carpeta] + list(extra))

    def leer(self, nombre):
        with open(os.path.join(self.carpeta, nombre), encoding="utf-8", newline="") as f:
            return f.read()

    def escribir(self, nombre, texto, binario=False):
        ruta = os.path.join(self.carpeta, nombre)
        os.makedirs(os.path.dirname(ruta), exist_ok=True)
        with open(ruta, "wb") as f:
            f.write(texto if binario else texto.encode("utf-8"))

    def cerrar_gate(self, gate, estado="hecha", evidencia="comando y resultado", fecha=None, pr="#1", pendiente=""):
        """Reescribe la fila de una compuerta en ESTADO.md."""
        fecha = fecha if fecha is not None else datetime.date.today().isoformat()
        lineas = self.leer("ESTADO.md").split("\n")
        for i, l in enumerate(lineas):
            if l.startswith("| %s " % comun.GATES[gate]):
                lineas[i] = "| %s | %s | %s | %s | %s | %s |" % (comun.GATES[gate], estado, evidencia, fecha, pr, pendiente)
        self.escribir("ESTADO.md", "\n".join(lineas))


class PruebasFicha(Base):
    def test_leer_xml_omite_dispositivos(self):
        version, maquinas = comun.leer_xml(xml_demo())
        self.assertIn("0.289", version)
        self.assertEqual([m.nombre for m in maquinas], ["demo", "demoa"])
        self.assertEqual(maquinas[1].cloneof, "demo")
        self.assertEqual(maquinas[0].displays[0].tipo, "raster")
        self.assertEqual(maquinas[0].chips[0].reloj, "8000000")
        self.assertEqual(maquinas[0].roms[0].crc, "%08x" % (zlib.crc32(b"A" * 64) & 0xFFFFFFFF))

    def test_las_rom_de_un_dispositivo_van_con_las_del_set(self):
        """MAME las lista aparte y las busca en el .zip del dispositivo: la del DSP del QSound, en qsound.zip."""
        chip = '\t<machine name="qsound_hle" isdevice="yes" runnable="no" romof="qsound">\n%s\t</machine>\n' % _rom_xml(
            "dl.bin", b"D" * 8, "dsp", "0", merge="dl.bin")
        xml = xml_demo().replace("</mame>", chip + "</mame>")
        antes = [m.roms for m in comun.leer_xml(xml)[1]]
        self.assertEqual(antes, [m.roms for m in comun.leer_xml(xml_demo())[1]], "un dispositivo que ningún set lleva")
        xml = xml.replace('<device_ref tag=":eeprom"', '<device_ref tag=":sonido" name="qsound_hle"/>\n\t\t<device_ref tag=":eeprom"')
        for m, roms in zip(comun.leer_xml(xml)[1], antes):
            self.assertEqual(m.roms[:-1], roms)
            self.assertEqual((m.roms[-1].nombre, m.roms[-1].region, m.roms[-1].merge, m.roms[-1].tam), ("qsound/dl.bin", "sonido:dsp", "", 8))
        self.assertEqual(comun.zips_de_dispositivo("qsound/dl.bin"), ["qsound", "../qsound"])
        self.assertEqual(comun.otros_nombres_de_dispositivo("qsound/dl.bin"), ["dl.bin", "../qsound/dl.bin"])
        self.assertEqual(comun.zips_de_dispositivo("a.bin") + comun.otros_nombres_de_dispositivo("a.bin"), [])

    def test_de_la_bios_solo_la_de_fabrica_y_con_su_zip(self):
        """MAME repite en cada juego de Neo Geo las ROM de la BIOS, con todas sus variantes, y las busca en neogeo.zip."""
        variantes = '\t\t<biosset name="euro"/>\n\t\t<biosset name="us"/>\n'
        bios = variantes + "".join(
            _rom_xml(nombre, datos, "bios", "0", merge=nombre).replace("/>", ' bios="%s"/>' % variante)
            for nombre, datos, variante in (("euro.bin", b"E" * 8, "euro"), ("us.bin", b"U" * 8, "us")))
        bios += _rom_xml("fija.bin", b"F" * 8, "fixed", "0", merge="fija.bin")
        xml = xml_demo()
        antes = [m.roms for m in comun.leer_xml(xml)[1]]
        # el padre cuelga de la BIOS (romof sin cloneof); el clon, del padre, y repite las mismas
        xml = xml.replace('<machine name="demo" ', '<machine name="demo" romof="placa" ', 1)
        for nombre in ("demo", "demoa"):
            fin = xml.index("</machine>", xml.index('<machine name="%s"' % nombre))
            xml = xml[:fin] + bios + xml[fin:]
        maquinas = comun.leer_xml(xml)[1]
        for m, roms in zip(maquinas, antes):
            self.assertEqual([r.nombre for r in m.roms], [r.nombre for r in roms] + ["placa/euro.bin", "placa/fija.bin"], m.nombre)
            self.assertEqual([r.merge for r in m.roms[-2:]], ["", ""])
        # con la marcada como `default`, esa y no la primera
        maquinas = comun.leer_xml(xml.replace('<biosset name="us"/>', '<biosset name="us" default="yes"/>'))[1]
        self.assertEqual([r.nombre for r in maquinas[0].roms[-2:]], ["placa/us.bin", "placa/fija.bin"])

    def test_un_control_sin_botones_tiene_cero(self):
        xml = xml_demo()
        for cambio, botones in ((' buttons="2"', "2"), ("", "0")):
            with self.subTest(botones=botones):
                m = comun.leer_xml(xml.replace(' buttons="2"', cambio))[1][0]
                self.assertEqual(comun.fila_de_set(m).botones, botones)
        self.assertEqual(comun.fila_de_set(m._replace(input=None)).botones, "?")

    def test_xml_invalido(self):
        with self.assertRaises(comun.ErrorHerramienta):
            comun.leer_xml("esto no es xml")

    def test_genera_ficha_completa_y_estado(self):
        rc, salida, error = self.generar("--clones", "todos")
        self.assertEqual(rc, 0, error)
        titulo, campos, sets, errores = comun.parsear_ficha(self.leer("ficha.md"))
        self.assertEqual(titulo, "Ficha: demo")
        self.assertEqual(errores, [])
        self.assertEqual([c for c, _ in comun.CAMPOS], list(campos))
        # el bootleg con otros chips no entra con `todos`
        self.assertEqual(sorted(sets), ["demo", "demoa"])
        self.assertIsNone(sets["demo"][0])
        self.assertEqual(sets["demoa"][0], "demo")
        self.assertEqual([r.nombre for r in sets["demoa"][1]], ["demoa1.bin", "demo2.bin"])
        self.assertEqual(sets["demoa"][1][1].merge, "demo2.bin")
        tabla, errores = comun.tabla_de_sets(campos["Sets"])
        self.assertEqual(errores, [])
        _, maquinas = comun.leer_xml(xml_demo())
        self.assertEqual(tabla, {m.nombre: comun.fila_de_set(m) for m in maquinas})
        self.assertEqual(tabla["demo"][1:6], (None, "1990", "Prueba", "2", "2"))
        self.assertEqual(tabla["demoa"].padre, "demo")
        self.assertIn("un tramo por cada lado", campos["Regiones del oráculo"])
        self.assertIn("er5911_8", campos["Almacenamiento"])
        self.assertIn(comun.PENDIENTE, campos["CPU principal"])
        self.assertIn("Motorola MC68000", campos["CPU principal"])
        self.assertIn("Zilog Z80", campos["CPU de sonido y chips"])
        self.assertIn("288x224", campos["Vídeo"])
        self.assertIn("raster", campos["Vídeo"])
        estado, errores = comun.parsear_estado(self.leer("ESTADO.md"))
        self.assertEqual(errores, [])
        self.assertEqual([f["compuerta"] for f in estado], list(comun.GATES))
        self.assertEqual(estado[0]["estado"], "en curso")

    def test_sin_clones_por_omision_y_lista_en_stderr(self):
        rc, _, error = self.generar()
        self.assertEqual(rc, 0)
        _, _, sets, _ = comun.parsear_ficha(self.leer("ficha.md"))
        self.assertEqual(list(sets), ["demo"])
        self.assertIn("demoa", error)
        self.assertIn("otro hardware", error)

    def test_clon_explicito_de_otro_hardware_y_desconocido(self):
        rc, _, _ = self.generar("--clones", "demob")
        self.assertEqual(rc, 0)
        _, _, sets, _ = comun.parsear_ficha(self.leer("ficha.md"))
        self.assertEqual(sorted(sets), ["demo", "demob"])
        shutil.rmtree(self.carpeta)
        rc, _, error = self.generar("--clones", "inventado")
        self.assertEqual(rc, 2)
        self.assertIn("inventado", error)

    def test_no_pisa_archivos(self):
        self.assertEqual(self.generar()[0], 0)
        self.escribir("ficha.md", "editada a mano\n")
        rc, _, error = self.generar()
        self.assertEqual(rc, 2)
        self.assertIn("--forzar", error)
        self.assertEqual(self.leer("ficha.md"), "editada a mano\n")
        self.assertEqual(self.generar("--forzar")[0], 0)
        self.assertNotEqual(self.leer("ficha.md"), "editada a mano\n")

    def test_salida_estandar_y_archivo(self):
        rc, salida, _ = ejecutar(ficha_desde_mame, ["demo", "--xml", self.xml])
        self.assertEqual(rc, 0)
        self.assertTrue(salida.startswith("# Ficha: demo"))
        destino = os.path.join(self.tmp, "ficha_suelta.md")
        self.assertEqual(ejecutar(ficha_desde_mame, ["demo", "--xml", self.xml, "-o", destino])[0], 0)
        self.assertEqual(ejecutar(ficha_desde_mame, ["demo", "--xml", self.xml, "-o", destino])[0], 2)

    def test_set_que_no_esta_en_el_xml(self):
        rc, _, error = ejecutar(ficha_desde_mame, ["otro", "--xml", self.xml])
        self.assertEqual(rc, 2)
        self.assertIn("otro", error)

    def test_mame_inexistente(self):
        anterior = os.environ.get("MAME_EXE")
        os.environ["MAME_EXE"] = os.path.join(self.tmp, "no_existe.exe")
        self.addCleanup(lambda: os.environ.__setitem__("MAME_EXE", anterior) if anterior else os.environ.pop("MAME_EXE", None))
        rc, _, error = ejecutar(ficha_desde_mame, ["demo"])
        self.assertEqual(rc, 2)
        self.assertIn("MAME", error)


DIPS_XML = '''<machine name="demo">
<dipswitch name="Lives" tag="DSW1" mask="3">
  <dipvalue name="3" value="3" default="yes"/><dipvalue name="5" value="1"/><dipvalue name="Infinite (Cheat)" value="0"/>
</dipswitch>
<dipswitch name="Game Mode" tag="DSW1" mask="128"><dipvalue name="Game" value="128" default="yes"/><dipvalue name="Test" value="0"/></dipswitch>
<dipswitch name="Coin A" tag="DSW2" mask="15">
  <dipvalue name="2 Coins/1 Credit" value="0"><condition tag="DSW1" mask="64" relation="eq" value="64"/></dipvalue>
  <dipvalue name="1 Coin/1 Credit" value="15" default="yes"><condition tag="DSW1" mask="64" relation="eq" value="64"/></dipvalue>
  <dipvalue name="1 Coin/6 Credits" value="15" default="yes"><condition tag="DSW1" mask="64" relation="eq" value="0"/></dipvalue>
</dipswitch>
<dipswitch name="Stage Select" tag="DSW1" mask="4">
  <condition tag="DSW1" mask="128" relation="eq" value="0"/><dipvalue name="Off" value="4" default="yes"/><dipvalue name="On" value="0"/>
</dipswitch>
<dipswitch name="Invulnerability" tag="DSW1" mask="8"><dipvalue name="Off" value="8" default="yes"/><dipvalue name="On" value="0"/></dipswitch>
<dipswitch name="Unused" tag="DSW1" mask="16"><dipvalue name="Off" value="16" default="yes"/><dipvalue name="On" value="0"/></dipswitch>
<dipswitch name="Service Mode" tag="IN0" mask="4"><dipvalue name="Off" value="4" default="yes"/><dipvalue name="On" value="0"/></dipswitch>
<dipswitch name="Turbo Lasers" tag="DSW2" mask="16"><dipvalue name="Off" value="16" default="yes"/><dipvalue name="On" value="0"/></dipswitch>
</machine>'''


class PruebasDips(unittest.TestCase):
    """De los <dipswitch> de MAME a la tabla de la ficha, de vuelta, y de ahí al menú."""

    def setUp(self):
        self.dips = dips.de_xml(ET.fromstring(DIPS_XML))

    def test_ida_y_vuelta(self):
        self.assertEqual([d.nombre for d in self.dips].count("Coin A"), 2)         # una fila por cada caso
        por_set = {"demo": self.dips, "demoa": self.dips, "demob": self.dips[:1], "democ": []}
        ficha = "- Antes.\n%s\n- Después." % dips.a_texto(por_set)
        self.assertEqual(dips.de_ficha(ficha), por_set)
        self.assertEqual(dips.poner_en_ficha(ficha, por_set), ficha)
        self.assertEqual(dips.poner_en_ficha("- Antes.\n- Interruptores DIP según MAME: Lives, Coin A.\n- Después.", por_set), ficha)

    def test_ninguno(self):
        self.assertEqual(dips.a_texto({"demo": []}), dips.NINGUNO)
        a_mano = "- Interruptores DIP: ninguno según MAME. Los ajustes están en la EEPROM."
        self.assertEqual(dips.de_ficha(a_mano), {})
        self.assertEqual(dips.poner_en_ficha(a_mano, {"demo": []}), a_mano)       # lo que se agregó se respeta
        self.assertIsNone(dips.de_ficha("- Interruptores DIP según MAME: Lives."))

    def test_una_fila_mal_formada(self):
        texto = dips.a_texto({"demo": self.dips})
        for viejo, nuevo in (("| DSW1 | 03 |", "| DSW1 | 3 |"), ("03* 3", "3"), ("`demo`:", "demo:")):
            with self.subTest(viejo=viejo), self.assertRaises(dips.ErrorDips):
                dips.de_ficha(texto.replace(viejo, nuevo))

    def test_lo_que_sale_en_el_menu(self):
        filas = dips_menu.filas(self.dips)
        self.assertEqual([(f.clave, f.nombre, f.solo_si) for f in filas], [
            ("vidas", "Vidas", None), ("monedas_a", "Monedas A", ("DSW1", 0x40, 0x40)),
            ("monedas_a", "Monedas A", ("DSW1", 0x40, 0)), ("turbo_lasers", "Turbo Lasers", None)])
        self.assertEqual(filas[0].valores, ((3, "3"), (1, "5")))                    # sin el truco
        self.assertEqual(filas[1].valores, ((0, "2 mon = 1 créd"), (15, "1 mon = 1 créd")))
        self.assertEqual(dips_menu.avisos(self.dips), ["sin traducir: Turbo Lasers"])
        self.assertEqual(dips_menu.bancos(self.dips), ["DSW1", "DSW2"])
        solo_c = [self.dips[0]._replace(banco="DSWC")]          # el lugar en la lista es el del byte en la placa, también si MAME no nombra los otros
        self.assertEqual(dips_menu.bancos(solo_c), ["DSWA", "DSWB", "DSWC"])
        self.assertEqual(dips_menu.bancos([]), [])
        self.assertNotIn("vidas", [f.clave for f in dips_menu.filas(self.dips, (("DSW1", 3),))])      # lo que ya mueve F2

    def test_el_modo_de_prueba_no_sale_si_enciende_ayudas(self):
        ayuda = next(d for d in self.dips if d.nombre == "Stage Select")       # solo vale en modo de prueba
        sin = [d for d in self.dips if d is not ayuda]
        for dips_, sale in ((self.dips, False), (sin, True), (sin + [ayuda._replace(nombre="Unused")], True)):
            with self.subTest(dips=[d.nombre for d in dips_]):
                self.assertEqual("modo" in [f.clave for f in dips_menu.filas(dips_)], sale)


class PruebasValidar(Base):
    def setUp(self):
        super().setUp()
        self.assertEqual(self.generar("--clones", "todos")[0], 0)

    def test_carpeta_recien_generada_pasa_con_avisos(self):
        rc, salida, _ = self.validar()
        self.assertEqual(rc, 0, salida)
        self.assertIn("AVISO: ficha.md: pendiente de completar", salida)
        self.assertIn("OK: ficha.md: 2 sets, 4 ROMs", salida)

    def test_estricto_convierte_lo_pendiente_en_error(self):
        rc, salida, _ = self.validar("--estricto")
        self.assertEqual(rc, 1)
        self.assertIn("modo estricto", salida)

    def test_g0_sin_evidencia_es_error_y_con_evidencia_pasa(self):
        self.cerrar_gate(0, evidencia="")
        rc, salida, _ = self.validar()
        self.assertEqual(rc, 1)
        self.assertIn("G0 Ficha está hecha y no trae evidencia", salida)
        self.cerrar_gate(0)
        rc, salida, _ = self.validar()
        self.assertEqual(rc, 0, salida)

    def test_fecha_mal_o_futura_y_pr_vacio(self):
        self.cerrar_gate(0, fecha="ayer")
        self.assertIn("no es AAAA-MM-DD", self.validar()[1])
        futuro = (datetime.date.today() + datetime.timedelta(days=3)).isoformat()
        self.cerrar_gate(0, fecha=futuro)
        self.assertIn("es futura", self.validar()[1])
        self.cerrar_gate(0, pr="")
        self.assertIn("no indica PR", self.validar()[1])
        self.cerrar_gate(0, pr="-")
        rc, salida, _ = self.validar()
        self.assertEqual(rc, 0)
        self.assertIn("se cerró sin PR", salida)

    def test_acotada_exige_explicacion(self):
        self.cerrar_gate(0, estado="acotada", pendiente="")
        self.assertIn("no explica qué difiere", self.validar()[1])
        self.cerrar_gate(0, estado="acotada", pendiente="difiere el cuadro 6 por la pila")
        self.assertEqual(self.validar()[0], 0)

    def test_estado_no_valido(self):
        self.cerrar_gate(0, estado="terminada")
        self.assertIn("no válido", self.validar()[1])

    def test_dependencias_entre_compuertas(self):
        self.cerrar_gate(0)
        self.cerrar_gate(3)
        rc, salida, _ = self.validar()
        self.assertEqual(rc, 1)
        self.assertIn("G3 Recompilación está hecha pero G2 Arranque no está cerrada", salida)

    def test_g6_necesita_g4_y_g5(self):
        for g in (0, 1, 2, 3, 4, 6):
            self.cerrar_gate(g)
        salida = self.validar()[1]
        self.assertIn("G6 Partida está hecha pero G5 Sonido no está cerrada", salida)
        self.assertNotIn("G6 Partida está hecha pero G4", salida)

    def test_compuertas_incompletas_en_estado(self):
        lineas = [l for l in self.leer("ESTADO.md").split("\n") if not l.startswith("| G7")]
        self.escribir("ESTADO.md", "\n".join(lineas))
        rc, salida, _ = self.validar()
        self.assertEqual(rc, 1)
        self.assertIn("faltan: G7 Cierre", salida)

    def test_g1_cerrada_con_cpu_pendiente_es_error(self):
        self.cerrar_gate(0)
        self.cerrar_gate(1)
        rc, salida, _ = self.validar()
        self.assertEqual(rc, 1)
        self.assertIn("«CPU principal» todavía tiene POR COMPLETAR (la compuerta G1 ya está cerrada)", salida)
        self.assertIn("«Procedencia»", salida)
        self.assertNotIn("«Vídeo» todavía", salida)

    def test_ficha_completa_pasa_g2(self):
        texto = self.leer("ficha.md").replace(comun.PENDIENTE, "dato")
        texto = texto.replace("- dato\n", "- ram main 0 100\n- ram_sin_pila main 0 80\n")
        self.escribir("ficha.md", texto)
        for g in (0, 1, 2):
            self.cerrar_gate(g)
        rc, salida, _ = self.validar()
        self.assertEqual(rc, 1)
        for falta in ("falta juego.json", "falta CMakeLists.txt", "falta README.md", "no hay ninguna prueba en tests/"):
            self.assertIn("G1 está cerrada y " + falta, salida)
        self.escribir_codigo()
        rc, salida, _ = self.validar()
        self.assertEqual(rc, 0, salida)
        self.assertIn("sin campos pendientes", salida)
        self.assertIn("G2 está cerrada y no se comprobó ningún volcado", salida)

    def escribir_codigo(self):
        """Lo mínimo que pide un juego con G2 cerrada."""
        self.escribir("juego.json", "{}\n")
        self.escribir("README.md", "# Demo\n")
        self.escribir("CMakeLists.txt", 'include("${CMAKE_CURRENT_SOURCE_DIR}/../../placas/comun/placa_propia.cmake")\n')
        self.escribir("tests/test_demo.py", "")
        self.escribir("mame/volcado_cuadros.lua", 'dofile(aqui .. "../../../placas/comun/mame/volcado_cuadros.lua") {}\n')

    def test_lo_que_queda_por_completar_de_una_compuerta_cerrada(self):
        self.escribir("src/demo_bus.c", "/* POR COMPLETAR (G1): el mapa */\n\n/* POR COMPLETAR (G4): la paleta */\n")
        rc, salida, _ = self.validar()
        self.assertEqual(rc, 0, salida)
        self.assertIn("AVISO: por completar en G1: src/demo_bus.c:1\n", salida)
        self.cerrar_gate(0)
        self.cerrar_gate(1)
        salida = self.validar()[1]
        self.assertIn("ERROR: G1 está cerrada y queda por completar: src/demo_bus.c:1\n", salida)
        self.assertIn("AVISO: por completar en G4: src/demo_bus.c:3\n", salida)
        self.assertIn("ERROR: queda por completar de G4 (modo estricto): src/demo_bus.c:3\n", self.validar("--estricto")[1])

    def test_el_codigo_se_apoya_en_lo_comun(self):
        for g in range(8):
            self.cerrar_gate(g)
        self.escribir_codigo()
        self.escribir("driver.c", '#include "arcade_juego.h"\n')
        estructura = r"chasis|volcado_cuadros|driver\.c|SDL|nucleos/"
        self.assertRegex(self.validar()[1], "OK: código: usa lo común de placas/ y nucleos/")
        for nombre, texto, dice in (
                ("CMakeLists.txt", "project(demo C)\n", "no usa el chasis ni una placa común"),
                ("mame/volcado_cuadros.lua", 'io.write("# oraculo 1")\n', "no hay un mame/volcado_cuadros.lua sobre el de placas/comun"),
                ("driver.c", "#include <SDL3/SDL.h>\n", "la placa y el driver no abren ventanas; usan SDL: driver.c"),
                ("src/z80.c", "", r"copia archivos de nucleos/ en vez de usarlos: src/z80\.c \(nucleos/z80\)")):
            with self.subTest(archivo=nombre):
                antes = self.leer(nombre) if os.path.isfile(os.path.join(self.carpeta, nombre)) else None
                self.escribir(nombre, texto)
                errores = [x for x in self.validar()[1].splitlines() if x.startswith("ERROR") and re.search(estructura, x)]
                self.assertEqual(len(errores), 1, errores)
                self.assertRegex(errores[0], dice)
                if antes is None:
                    os.remove(os.path.join(self.carpeta, nombre))
                else:
                    self.escribir(nombre, antes)
        os.remove(os.path.join(self.carpeta, "driver.c"))
        self.assertIn("G7 está cerrada y falta driver.c", self.validar()[1])

    def test_regiones_sin_region_sin_pila(self):
        texto = self.leer("ficha.md").replace(comun.PENDIENTE, "dato")
        texto = texto.replace("- dato\n", "- ram main 0 100\n")
        self.escribir("ficha.md", texto)
        rc, salida, _ = self.validar()
        self.assertEqual(rc, 1)
        self.assertIn("falta una región `*_sin_pila`", salida)
        self.escribir("ficha.md", texto.replace("- ram main 0 100\n", "- ram main 0 100\n\nSin pila: no aplica porque no usa IRQ.\n"))
        self.assertEqual(self.validar()[0], 0)

    def test_dos_tramos_sin_pila(self):
        # pila en medio de la RAM: un tramo por cada lado (el caso de Sunset)
        texto = self.leer("ficha.md").replace(comun.PENDIENTE, "dato")
        texto = texto.replace("- dato\n", "- ram_baja_sin_pila main 0 a00\n- ram_alta_sin_pila main e00 3200\n")
        self.escribir("ficha.md", texto)
        rc, salida, _ = self.validar()
        self.assertEqual(rc, 0, salida)
        self.assertEqual(
            [r[0] for r in comun.regiones_de_ficha(comun.parsear_ficha(texto)[1]["Regiones del oráculo"])],
            ["ram_baja_sin_pila", "ram_alta_sin_pila"],
        )

    def test_titulo_id_y_carpeta_deben_coincidir(self):
        self.escribir("ficha.md", self.leer("ficha.md").replace("# Ficha: demo", "# Ficha: otro"))
        self.assertIn("el título es «Ficha: otro»", self.validar()[1])

    def test_ficha_con_rom_mal_formada(self):
        texto = self.leer("ficha.md").replace("| demo1.bin | 64 | ", "| demo1.bin | 64 | zzzz", 1)
        self.escribir("ficha.md", texto)
        rc, salida, _ = self.validar()
        self.assertEqual(rc, 1)
        self.assertIn("CRC-32", salida)

    def test_faltan_archivos(self):
        os.remove(os.path.join(self.carpeta, "ESTADO.md"))
        rc, salida, _ = self.validar()
        self.assertEqual(rc, 1)
        self.assertIn("falta ESTADO.md", salida)

    def test_carpeta_inexistente_es_uso_incorrecto(self):
        rc, _, _ = ejecutar(validar_juego, [os.path.join(self.tmp, "nada")])
        self.assertEqual(rc, 2)

    def test_archivos_prohibidos(self):
        self.escribir("captura.png", b"x", binario=True)
        self.escribir("demo1.bin", b"A" * 64, binario=True)
        os.makedirs(os.path.join(self.carpeta, "generated"))
        rc, salida, _ = self.validar()
        self.assertEqual(rc, 1)
        self.assertIn("captura.png", salida)
        self.assertIn("demo1.bin", salida)
        self.assertIn("generated", salida)

    def test_finales_de_linea(self):
        self.escribir("notas.md", b"uno\r\ndos\r\n", binario=True)
        self.escribir("hacer.bat", b"echo hola\r\n", binario=True)
        rc, salida, _ = self.validar()
        self.assertEqual(rc, 1)
        self.assertIn("notas.md", salida)
        self.assertNotIn("hacer.bat", salida)
        os.remove(os.path.join(self.carpeta, "notas.md"))
        self.escribir("hacer.bat", b"echo hola\n", binario=True)
        salida = self.validar()[1]
        self.assertIn("hacer.bat", salida)

    def test_roms_en_disco(self):
        roms = os.path.join(self.tmp, "roms_demo")
        for nombre, archivos in ROMS.items():
            for a, datos in archivos.items():
                ruta = os.path.join(roms, nombre, a) if nombre == "demoa" else os.path.join(roms, a)
                os.makedirs(os.path.dirname(ruta), exist_ok=True)
                with open(ruta, "wb") as f:
                    f.write(datos)
        rc, salida, _ = self.validar("--roms", roms)
        self.assertEqual(rc, 0, salida)
        self.assertIn("OK: ROMs: 4 archivos coinciden", salida)

    def test_rom_alterada_o_ausente(self):
        roms = os.path.join(self.tmp, "roms_demo")
        os.makedirs(roms)
        with open(os.path.join(roms, "demo1.bin"), "wb") as f:
            f.write(b"A" * 63 + b"X")
        with open(os.path.join(roms, "demo2.bin"), "wb") as f:
            f.write(ROMS["demo"]["demo2.bin"])
        rc, salida, _ = self.validar("--roms", roms)
        self.assertEqual(rc, 1)
        self.assertIn("ROMs que no coinciden con la ficha: demo/demo1.bin", salida)
        self.assertIn("demoa/demoa1.bin", salida)
        # los faltantes pueden pasar a aviso, los alterados siguen siendo error
        rc, salida, _ = self.validar("--roms", roms, "--permitir-faltantes")
        self.assertEqual(rc, 1)
        os.remove(os.path.join(roms, "demo1.bin"))
        with open(os.path.join(roms, "demo1.bin"), "wb") as f:
            f.write(ROMS["demo"]["demo1.bin"])
        rc, salida, _ = self.validar("--roms", roms, "--permitir-faltantes")
        self.assertEqual(rc, 0, salida)
        self.assertIn("AVISO: ROMs que no están", salida)

    def test_roms_dentro_de_un_zip(self):
        import zipfile

        roms = os.path.join(self.tmp, "roms_zip")
        os.makedirs(roms)
        with zipfile.ZipFile(os.path.join(roms, "demo.zip"), "w") as z:
            for a, datos in ROMS["demo"].items():
                z.writestr(a, datos)
        with zipfile.ZipFile(os.path.join(roms, "demoa.zip"), "w") as z:
            z.writestr("demoa1.bin", ROMS["demoa"]["demoa1.bin"])
        rc, salida, _ = self.validar("--roms", roms)
        self.assertEqual(rc, 0, salida)
        # «merged»: todo en el del padre, con los clones en carpetas y un archivo con otro nombre
        os.remove(os.path.join(roms, "demoa.zip"))
        with zipfile.ZipFile(os.path.join(roms, "demo.zip"), "a") as z:
            z.writestr("demoa/otro nombre.bin", ROMS["demoa"]["demoa1.bin"])
        rc, salida, _ = self.validar("--roms", roms)
        self.assertEqual(rc, 0, salida)
        # Uno con el nombre bueno y otro contenido se sigue diciendo
        with zipfile.ZipFile(os.path.join(roms, "demo.zip"), "w") as z:
            for a, datos in ROMS["demo"].items():
                z.writestr(a, datos)
            z.writestr("demoa1.bin", b"otra cosa")
        rc, salida, _ = self.validar("--roms", roms)
        self.assertEqual(rc, 1)
        self.assertIn("ROMs que no coinciden con la ficha: demoa/demoa1.bin", salida)

    def test_contra_mame(self):
        rc, salida, _ = self.validar("--xml", self.xml)
        self.assertEqual(rc, 0, salida)
        self.assertIn("la ficha coincide con MAME en los 2 sets", salida)
        otro = self.leer("ficha.md").replace(
            "%08x" % (zlib.crc32(b"A" * 64) & 0xFFFFFFFF), "00000000", 1)
        self.escribir("ficha.md", otro)
        rc, salida, _ = self.validar("--xml", self.xml)
        self.assertEqual(rc, 1)
        self.assertIn("la ficha no coincide con MAME: demo: difiere en demo1.bin", salida)

    def _cambiar_fila(self, viejo, nuevo):
        """Cambia algo de la tabla de sets, que va antes que las listas de archivos."""
        tabla, corte, resto = self.leer("ficha.md").partition("\n### ")
        self.assertIn(viejo, tabla)
        self.escribir("ficha.md", tabla.replace(viejo, nuevo, 1) + corte + resto)

    def test_la_tabla_de_sets_contra_mame(self):
        self._cambiar_fila("| 1990 |", "| 1991 |")
        self.assertEqual(self.validar()[0], 0)      # sin MAME no hay con qué comparar el año
        rc, salida, _ = self.validar("--xml", self.xml)
        self.assertEqual(rc, 1)
        self.assertIn("la ficha no coincide con MAME: demo: difiere su fila en la tabla de sets", salida)

    def test_la_tabla_de_sets_y_las_listas_tienen_los_mismos(self):
        fila = next(li for li in self.leer("ficha.md").split("\n") if li.startswith("| demoa | demo |"))
        self._cambiar_fila(fila + "\n", "")
        rc, salida, _ = self.validar()
        self.assertEqual(rc, 1)
        self.assertIn("la tabla de sets y las listas de archivos no tienen los mismos: demoa", salida)

    def test_la_tabla_de_sets_con_otro_padre(self):
        self._cambiar_fila("| demoa | demo |", "| demoa | - |")
        rc, salida, _ = self.validar()
        self.assertEqual(rc, 1)
        self.assertIn("en la tabla de sets, el padre de demoa es «-» y en su lista de archivos es «demo»", salida)

    def test_una_fila_mal_formada_en_la_tabla_de_sets(self):
        fila = next(li for li in self.leer("ficha.md").split("\n") if li.startswith("| demoa | demo |"))
        for mala, dice in ((fila + " de más |", "mal formada"), (fila + "\n" + fila, "aparece más de una vez"),
                           (fila.replace("| 2 | 2 |", "| 2 | ? |"), "no dice cuántos jugadores o botones tiene demoa")):
            with self.subTest(dice=dice):
                self.assertNotEqual(mala, fila)
                self._cambiar_fila(fila, mala)
                rc, salida, _ = self.validar()
                self.assertEqual(rc, 1)
                self.assertIn(dice, salida)
                self._cambiar_fila(mala, fila)

    def _completar_regiones(self):
        texto = self.leer("ficha.md").replace(comun.PENDIENTE, "dato")
        texto = texto.replace("- dato\n", "- ram main 0 100\n- ram_sin_pila main 0 80\n")
        self.escribir("ficha.md", texto)

    def _volcado(self, regiones, juego="demo", set_="demo"):
        ruta = os.path.join(self.tmp, "volcado.txt")
        cabecera = ["# oraculo 1", "# juego %s" % juego, "# set %s" % set_, "# emisor recomp prueba", "# hash fnv1a32"]
        cabecera += ["# region %s" % r for r in regiones]
        cuerpo = ["H 1 " + " ".join(["0000000a"] * len(regiones)), "# fin cuadros 1 fotogramas 1"]
        with open(ruta, "w", encoding="utf-8", newline="\n") as f:
            f.write("\n".join(cabecera + cuerpo) + "\n")
        return ruta

    def test_volcado_con_las_regiones_de_la_ficha(self):
        self._completar_regiones()
        ruta = self._volcado(["ram main 0 100", "ram_sin_pila main 0 80"])
        rc, salida, _ = self.validar("--volcado", ruta)
        self.assertEqual(rc, 0, salida)
        self.assertIn("volcado válido y con las regiones de la ficha", salida)

    def test_volcado_con_otras_regiones_o_de_otro_juego(self):
        self._completar_regiones()
        ruta = self._volcado(["ram main 0 100", "otra main 0 80"])
        rc, salida, _ = self.validar("--volcado", ruta)
        self.assertEqual(rc, 1)
        self.assertIn("faltan en el volcado: ram_sin_pila; sobran: otra", salida)
        ruta = self._volcado(["ram main 0 100", "ram_sin_pila main 0 80"], juego="otro", set_="xx")
        salida = self.validar("--volcado", ruta)[1]
        self.assertIn("el volcado es del juego «otro»", salida)
        self.assertIn("el set «xx» del volcado no está en la ficha", salida)

    def test_volcado_roto(self):
        ruta = os.path.join(self.tmp, "malo.txt")
        with open(ruta, "w") as f:
            f.write("esto no es un volcado\n")
        rc, salida, _ = self.validar("--volcado", ruta)
        self.assertEqual(rc, 1)
        self.assertIn("volcado no válido", salida)


if __name__ == "__main__":
    unittest.main()
