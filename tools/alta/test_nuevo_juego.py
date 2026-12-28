"""Pruebas de nuevo_juego.py y de las plantillas de placas/, con juegos inventados.

    python -m unittest discover -s tools/alta -p "test_*.py"

El esqueleto de una placa propia se crea en una copia del repo, se compila y pasa sus compuertas (todas las que no piden MAME) con unas
ROM que se arman aquí. Hace falta un compilador de C (clang, gcc o cc); sin él se saltan esas pruebas.
"""
import contextlib
import hashlib
import io
import os
import re
import shutil
import subprocess
import sys
import tempfile
import unittest
import unittest.mock
import zlib

AQUI = os.path.dirname(os.path.abspath(__file__))
RAIZ = os.path.dirname(os.path.dirname(AQUI))
sys.path.insert(0, AQUI)
sys.path.insert(0, os.path.join(RAIZ, "placas", "comun", "tests"))
import comun  # noqa: E402
import compuertas  # noqa: E402
import nuevo_juego  # noqa: E402

LOGICA = b"x" * 7
M68K, Z80 = ("cpu", "maincpu", "Motorola MC68000", "8000000"), ("cpu", "soundcpu", "Zilog Z80", "4000000")
Z80_PRINCIPAL = ("cpu", "maincpu", "Zilog Z80", "3072000")
YM = ("audio", "ymsnd", "YM2151 OPM", "3579545")
RAW = 'pixclock="6000000" htotal="384" hbend="16" hbstart="304" vtotal="264" vbend="16" vbstart="240"'


def rom(nombre, datos, region, offset):
    return (nombre, len(datos), "%08x" % zlib.crc32(datos), hashlib.sha1(datos).hexdigest(), region, "%x" % offset)


def maquina(nombre, roms, padre=None, chips=(M68K, Z80, YM), dispositivos=("m68000", "z80", "ym2151"), driver="demo/demo.cpp", rotar=0,
            pantalla=RAW, control=("joy", 2), jugadores=2, extra="", refresco="59.185606", titulo=None):
    """Un <machine> de `mame -listxml`."""
    return "".join([
        '<machine name="%s" sourcefile="%s"%s>' % (nombre, driver, ' cloneof="%s"' % padre if padre else ""),
        "<description>%s</description><year>1990</year><manufacturer>Prueba</manufacturer>" % (titulo or "Demo (%s)" % nombre),
        "".join('<rom name="%s" size="%d" crc="%s" sha1="%s" region="%s" offset="%s"/>' % r for r in roms),
        "".join('<device_ref name="%s"/>' % d for d in dispositivos + ("screen", "palette", "speaker", "generic_latch_8")),
        "".join('<chip type="%s" tag="%s" name="%s" clock="%s"/>' % c for c in chips), '<chip type="audio" tag="mono" name="Speaker"/>',
        '<display tag="screen" type="raster" rotate="%d" width="288" height="224" refresh="%s" %s/>' % (rotar, refresco, pantalla),
        '<input players="%d" coins="2"><control type="%s" player="1" buttons="%d" ways="8"/></input>' % (jugadores, *control),
        '<driver status="good"/>', extra, "</machine>"])


def xml(*maquinas):
    return '<mame build="0.289 (inventado)">%s</mame>' % "".join(maquinas)


def en_parejas(datos, n):
    return [datos[i::n] for i in range(n)]


PROGRAMA = compuertas.programa(ram=0x100000, pila=0x104000, desde=0x400, irqs={4: None})
PARES, IMPARES = en_parejas(PROGRAMA, 2)
SONIDO = bytes(range(256)) * 4
GRAFICOS = bytes(i * 7 & 0xFF for i in range(0x1000))
ARCHIVOS = {"p0.bin": PARES, "p1.bin": IMPARES, "s.bin": SONIDO, "logica.bin": LOGICA,
            "g0.bin": b"".join(GRAFICOS[i:i + 2] for i in range(0, 0x1000, 4)), "g1.bin": b"".join(GRAFICOS[i:i + 2] for i in range(2, 0x1000, 4))}
ROMS = [rom("p0.bin", ARCHIVOS["p0.bin"], "maincpu", 0), rom("p1.bin", ARCHIVOS["p1.bin"], "maincpu", 1), rom("s.bin", SONIDO, "soundcpu", 0),
        rom("g0.bin", ARCHIVOS["g0.bin"], "gfx1", 0), rom("g1.bin", ARCHIVOS["g1.bin"], "gfx1", 2), rom("logica.bin", LOGICA, "plds", 0)]
# Lo mismo con un Z80: 4 KB de programa en dos chips, y otro chip en 0x4000. En los huecos, la RAM va en 0x1000 y el perro, en 0x2000
PROGRAMA_Z80 = compuertas.programa_z80(ram=0x1000, pila=0x2000)
ALTA = bytes(range(255, -1, -1)) * 8
DEL_CLON = PROGRAMA[:-2] + b"\x4E\x71"
CLON = [rom("c0.bin", DEL_CLON[0::2], "maincpu", 0), rom("c1.bin", DEL_CLON[1::2], "maincpu", 1)] + ROMS[2:]


class Informe(unittest.TestCase):
    """Qué camino y qué avisos da cada clase de juego. Los drivers son los de MAME de los juegos que ya están en el repo."""

    def informe(self, *maquinas, placa=None):
        return nuevo_juego.Informe(comun.leer_xml(xml(*maquinas))[1], placa)

    def test_el_camino_sale_del_driver_y_de_la_cpu(self):
        for driver, chips, camino, dice in (
                ("demo/demo.cpp", (M68K,), "propia", "placa propia, un 68000"),
                ("demo/demo.cpp", (Z80_PRINCIPAL,), "propia", "placa propia, un Z80"),
                ("pacman/pacman.cpp", (Z80_PRINCIPAL,), "namco-pacman", "placa existente, placas/namco-pacman"),
                ("pacman/pengo.cpp", (Z80_PRINCIPAL,), "de otro juego", "la tiene pengo en su carpeta"),
                ("capcom/cps1.cpp", (M68K, Z80), "cps1", "placa existente, placas/cps1"),
                ("konami/tmnt2.cpp", (M68K, Z80), "konami-tmnt2", "no tiene plantilla"),
                ("kaneko/snowbros.cpp", (M68K, Z80), "de otro juego", "la tiene snowbros en su carpeta"),
                ("technos/ddragon.cpp", (("cpu", "maincpu", "Hitachi HD6309E", "3000000"), Z80), "technos-ddragon", "placas/technos-ddragon"),
                ("konami/vendetta.cpp", (("cpu", "maincpu", "KONAMI CPU", "12000000"),), "ninguna", "juegos/simpsons"),
                ("demo/demo.cpp", (("cpu", "maincpu", "Motorola MC6809E", "1500000"),), "ninguna", "juegos/ddragon"),
                ("sega/shinobi.cpp", (("cpu", "maincpu", "Motorola MC68010", "10000000"),), "ninguna", "sin esqueleto")):
            with self.subTest(driver=driver):
                i = self.informe(maquina("demo", ROMS, chips=chips, driver=driver))
                self.assertEqual(i.camino, camino)
                self.assertIn(dice, i.texto())
                self.assertEqual(bool(i.con_esqueleto()), camino in ("propia", "cps1", "namco-pacman"))
        self.assertEqual(self.informe(maquina("demo", ROMS, driver="kaneko/snowbros.cpp"), placa="propia").camino, "propia")
        with self.assertRaisesRegex(comun.ErrorHerramienta, "no hay ninguna placa cps3"):
            self.informe(maquina("demo", ROMS), placa="cps3")

    def test_una_placa_que_ya_esta_no_pide_esqueleto(self):
        """Con la CPU que sea: es el caso de Double Dragon II. El YM3812 no lo tiene ningún juego de esa placa."""
        i = self.informe(maquina("demo", ROMS, chips=(("cpu", "maincpu", "Hitachi HD6309E", "3000000"), Z80, ("cpu", "sub", "Zilog Z80", "4000000")),
                                 dispositivos=("hd6309e", "z80", "ym3812"), driver="technos/ddragon.cpp"))
        self.assertEqual([n for _, n, _ in i.chips], ["m6809", "ym3812", "z80"])
        self.assertEqual(i.nuevos, ["ym3812"])
        self.assertEqual(len(i.avisos), 1)
        self.assertIn("2 Z80", i.avisos[0])

    def test_los_otros_juegos_del_driver(self):
        salidas = {"-listclones": "Name:            Clone of:\nuno2             uno\n",
                   "-listsource": "uno              technos/a.cpp\nuno2             technos/a.cpp\ndos              technos/a.cpp\notro             b.cpp\n"}
        with unittest.mock.patch.object(comun, "_ejecutar_mame", lambda mame, args: salidas[args[0]]):
            self.assertEqual(comun.mame_del_driver("mame", "technos/a.cpp"), ["uno", "dos"])

    def test_los_chips_y_lo_que_falta(self):
        i = self.informe(maquina("demo", ROMS, dispositivos=("m68000", "er5911_8", "kaneko_pandora", "k053246", "ym9999"),
                                 driver="kaneko/snowbros.cpp"))
        self.assertEqual([(d, n) for d, n, _ in i.chips], [("er5911_8", "er5911"), ("k053246", "k053247"), ("kaneko_pandora", None),
                                                           ("m68000", "m68k"), ("ym9999", None)])
        self.assertEqual(i.nuevos, ["er5911_8", "k053246", "ym9999"])
        self.assertEqual([nuevo_juego.nucleo_de(d) for d in ("93c46_8", "qsound_hle", "93c46_16")], ["er5911", "qsound", None])
        self.assertRegex(i.texto(), r"kaneko_pandora +no está en nucleos/; lo tiene la placa de snowbros\n")
        self.assertRegex(i.texto(), r"ym9999 +FALTA: ")

    def test_los_chips_de_un_juego_del_repo_salen_de_su_ficha(self):
        with tempfile.TemporaryDirectory() as d, unittest.mock.patch.object(nuevo_juego, "RAIZ", d):
            os.makedirs(os.path.join(d, "juegos", "demo"))
            with open(os.path.join(d, "juegos", "demo", "ficha.md"), "w", encoding="utf-8") as f:
                f.write("# Ficha: demo\n\n## CPU de sonido y chips\n\n- Dispositivos según MAME: `z80`, `93c46_8`, `qsound_hle`.\n")
            self.assertEqual(nuevo_juego.DelRepo("demo", None).dispositivos, {"z80", "93c46_8", "qsound_hle"})

    def test_lo_que_no_cabe_se_dice(self):
        self.assertEqual(self.informe(maquina("demo", ROMS)).avisos, [])
        self.assertEqual(self.informe(maquina("demo", ROMS, rotar=90)).avisos, [], "la ventana gira la imagen")
        for cambio, dice in (
                (dict(control=("paddle", 1)), "paddle"), (dict(control=("joy", 7)), "7 botones"),
                (dict(jugadores=6), "6 jugadores"), (dict(extra='<disk name="d"/>'), "CHD"),
                (dict(chips=(M68K, ("cpu", "sub", "Motorola MC68000", "8000000"))), "2 MC68000"),
                (dict(chips=(Z80_PRINCIPAL, Z80)), "2 Z80"), (dict(chips=(M68K, Z80, ("cpu", "otro", "Zilog Z80", "4000000"))), "2 Z80"),
                (dict(chips=(M68K,) + tuple(("audio", "c%d" % i, "Chip", "1") for i in range(6))), "caben 6")):
            with self.subTest(cambio=cambio):
                avisos = self.informe(maquina("demo", ROMS, **cambio)).avisos
                self.assertEqual(len(avisos), 1, avisos)
                self.assertIn(dice, avisos[0])
        self.assertEqual(self.informe(maquina("demo", ROMS, chips=(Z80_PRINCIPAL,))).avisos, [])
        con_bancos = ROMS + [rom("b", bytes(0x4000), "maincpu", 0x10000)]
        self.assertRegex(self.informe(maquina("demo", con_bancos, chips=(Z80_PRINCIPAL,))).avisos[0], "bancos")


class Regiones(unittest.TestCase):
    def test_el_modo_y_el_tamano_salen_de_los_desplazamientos(self):
        for offsets, modo, tam in (((0,), "ROM_LINEAL", 16), ((0, 16, 32), "ROM_LINEAL", 48), ((0, 1), "ROM_BYTE", 32),
                                   ((1, 0, 32, 33), "ROM_BYTE", 64), ((0, 2), "ROM_PALABRA32", 32), ((0, 2, 4, 6), "ROM_PALABRA64", 64),
                                   ((0, 2, 4, 6, 64, 66, 68, 70), "ROM_PALABRA64", 128), (range(8), "ROM_BYTE64", 128),
                                   ((0, 1, 2, 3), None, 20), ((0, 1, 64), None, 80), ((0, 8), None, 24), ((0, 0, 32), None, 48)):
            with self.subTest(offsets=offsets):
                roms = [rom("r%d" % i, bytes(16), "x", o) for i, o in enumerate(offsets)]
                maquinas = comun.leer_xml(xml(maquina("demo", ROMS + roms)))[1]
                region = nuevo_juego.Region("x", maquinas)
                self.assertEqual((region.modo, region.tam), (modo, tam))


class MapaZ80(unittest.TestCase):
    def test_los_tramos_de_rom_y_los_huecos(self):
        for trozos, tramos, libres in (
                (((0, 0x1000), (0x1000, 0x1000), (0x8000, 0x800)), [[0, 0x1FFF], [0x8000, 0x87FF]], [0x2000, 0x3000, 0x4000]),
                (((0, 0xC000), (0xE000, 0x2000)), [[0, 0x7FFF]], [0x8000, 0x9000, 0xA000]),         # solo dos huecos: se recorta
                (((0, 0x8000), (0x10000, 0x8000)), [[0, 0x7FFF]], [0x8000, 0x9000, 0xA000])):       # bancos
            with self.subTest(trozos=trozos):
                roms = [rom("r%d" % o, bytes(n), "maincpu", o) for o, n in trozos]
                self.assertEqual(nuevo_juego.mapa_z80(comun.leer_xml(xml(maquina("demo", roms)))[1]), (tramos, libres))


class Escribir(unittest.TestCase):
    def crear(self, *args):
        error = io.StringIO()
        with contextlib.redirect_stdout(io.StringIO()), contextlib.redirect_stderr(error):
            return nuevo_juego.main(list(args)), error.getvalue()

    def test_no_pisa_un_juego_que_ya_esta_ni_acepta_un_nombre_que_no_sirve(self):
        with tempfile.TemporaryDirectory() as d:
            ruta = os.path.join(d, "x.xml")
            with open(ruta, "w", encoding="utf-8") as f:
                f.write(xml(maquina("snowbros", ROMS, driver="kaneko/snowbros.cpp"), maquina("demoa", ROMS, padre="demo"),
                            maquina("1demo", ROMS), maquina("1941", ROMS, driver="capcom/cps1.cpp")))
            codigo, error = self.crear("snowbros", "--xml", ruta)
            self.assertEqual(codigo, 2)
            self.assertIn("juegos/snowbros ya tiene CMakeLists.txt, ESTADO.md, README.md", error)
            self.assertEqual(self.crear("demoa", "--xml", ruta), (2, "error: demoa es un clon de demo: el alta se hace con el padre\n"))
            self.assertEqual(self.crear("nada", "--xml", ruta), (2, "error: el set nada no está en los datos de MAME\n"))
            self.assertIn("lleva minúsculas, cifras y _", self.crear("Demo", "--xml", ruta)[1])
            # Con cifra delante, solo si el nombre no acaba en el código C: en una placa propia sí acaba y en CPS1 no
            self.assertIn("no puede empezar con una cifra", self.crear("1demo", "--xml", ruta)[1])
            self.assertEqual(self.crear("1941", "--xml", ruta, "--informe")[0], 0)

    def test_lo_fijo_de_un_juego_de_cps1_es_lo_de_final_fight(self):
        roms = [rom("p", b"p" * 64, "maincpu", 0)] + [rom("g%d" % i, b"g" * 32 + bytes([i]), "gfx", i) for i in (0, 2, 4, 6)]
        sets = ["ffight"] + ["ffight" + x for x in "a u u1 ua ub uc j j1 j2 j3 j4 jh".split()]
        maquinas = comun.leer_xml(xml(*(maquina(s, roms, padre=None if s == "ffight" else "ffight", driver="capcom/cps1.cpp", control=("joy", 3),
                                                titulo="Final Fight (World)") for s in sets)))[1]
        archivos = nuevo_juego.esqueleto(maquinas, nuevo_juego.Informe(maquinas))
        self.assertEqual(sorted(archivos), ["CMakeLists.txt", "README.md", "driver.c", "src/ffight_juego.c", "tests/test_ffight.py"])
        for n in ("CMakeLists.txt", "driver.c"):
            with open(os.path.join(RAIZ, "juegos", "ffight", n), encoding="utf-8") as f:
                self.assertEqual(archivos[n], f.read(), n)
        with open(os.path.join(RAIZ, "juegos", "ffight", "tests", "test_ffight.py"), encoding="utf-8") as f:
            codigo = lambda t: t[t.index("import os"):]
            self.assertEqual(codigo(archivos["tests/test_ffight.py"]), codigo(f.read()))
        # ...y lo que hay que medir compila: los 13 sets en el perfil y los tres botones
        juego = archivos["src/ffight_juego.c"]
        self.assertEqual(" ".join(re.search(r"\.sets = ((?:\"[^\"]*\"\s*)+),", juego).group(1).replace('"', "").split()), " ".join(sets))
        self.assertIn("CPS1_ES_3_BOTONES", juego)
        cc = shutil.which("clang") or shutil.which("gcc") or shutil.which("cc")
        if not cc:
            self.skipTest("sin compilador de C")
        with tempfile.TemporaryDirectory() as d:
            with open(os.path.join(d, "ffight_juego.c"), "w", encoding="utf-8") as f:
                f.write(juego)
            incluir = [os.path.join(RAIZ, "placas", "cps1", "src")] + compuertas.chasis.INCLUIR
            incluir += [os.path.join(RAIZ, "nucleos", n) for n in ("bus", "kabuki", "m68k", "m68k_irq", "m68k_placa", "okim6295", "remuestreo",
                                                                   "ym2151", "z80")]
            r = subprocess.run([cc, "-std=c99", "-Wall", "-Wextra", "-fsyntax-only"] + [x for i in incluir for x in ("-I", i)] +
                               [os.path.join(d, "ffight_juego.c")], capture_output=True, encoding="utf-8", errors="replace")
            self.assertEqual((r.returncode, r.stderr), (0, ""))


class PlacaPropia(unittest.TestCase):
    """De un XML inventado a un juego que pasa sus compuertas, en una copia del repo."""
    ROMS, CLON, CHIPS, DISPOSITIVOS = ROMS, CLON, (M68K, Z80, YM), ("m68000", "z80", "ym2151")
    ARCHIVOS = dict(ARCHIVOS, **{"demoa/c0.bin": DEL_CLON[0::2], "demoa/c1.bin": DEL_CLON[1::2]})
    CPU, NIVEL, RAM = "68000", 4, (0x100000, 0x4000)
    REGIONES = ('"maincpu": ("DEMO_REG_PROG", "ROM_BYTE"),', '"soundcpu": ("DEMO_REG_SOUNDCPU", "ROM_LINEAL"),',
                '"gfx1": ("DEMO_REG_GFX1", "ROM_PALABRA32"),')
    TAMANOS = [("DEMO_ROM_TAM", "0x1000u"), ("DEMO_SOUNDCPU_TAM", "0x400u"), ("DEMO_GFX1_TAM", "0x1000u"), ("DEMO_RAM_TAM", "0x4000u")]

    @classmethod
    def setUpClass(cls):
        if not (shutil.which("clang") or shutil.which("gcc") or shutil.which("cc")):
            raise unittest.SkipTest("sin compilador de C")
        cls.dir = tempfile.TemporaryDirectory()
        cls.addClassCleanup(cls.dir.cleanup)
        cls.repo = os.path.join(cls.dir.name, "repo")
        for c in ("nucleos", "placas", "juegos", "frontal", os.path.join("tools", "alta"), os.path.join("tools", "oraculo")):
            shutil.copytree(os.path.join(RAIZ, c), os.path.join(cls.repo, c), ignore=shutil.ignore_patterns("__pycache__", "roms"))
        cls.xml, cls.roms = os.path.join(cls.dir.name, "demo.xml"), os.path.join(cls.dir.name, "demo")
        with open(cls.xml, "w", encoding="utf-8") as f:
            f.write(xml(*(maquina(s, roms, padre=padre, chips=cls.CHIPS, dispositivos=cls.DISPOSITIVOS)
                          for s, roms, padre in (("demo", cls.ROMS, None), ("demoa", cls.CLON, "demo")))))
        os.makedirs(os.path.join(cls.roms, "demoa"))
        for ruta, datos in cls.ARCHIVOS.items():
            with open(os.path.join(cls.roms, ruta), "wb") as f:
                f.write(datos)
        r = cls.correr("tools/alta/nuevo_juego.py", "demo", "--xml", cls.xml, "--clones", "todos")
        assert r.returncode == 0, r.stdout + r.stderr
        cls.salida = r.stdout
        cls.juego = os.path.join(cls.repo, "juegos", "demo")

    @classmethod
    def correr(cls, *orden, **entorno):
        limpio = {c: v for c, v in os.environ.items() if not re.search(r"_ROMS$|^MAME|^SST_", c)}
        return subprocess.run([sys.executable, *orden], cwd=cls.repo, capture_output=True, encoding="utf-8", errors="replace",
                              env=dict(limpio, PYTHONUTF8="1", **entorno))

    def leer(self, nombre):
        with open(os.path.join(self.juego, *nombre.split("/")), encoding="utf-8") as f:
            return f.read()

    def escribir(self, nombre, texto):
        with open(os.path.join(self.juego, *nombre.split("/")), "w", encoding="utf-8", newline="\n") as f:
            f.write(texto)

    def test_1_recien_creado_cumple_con_todo_por_completar(self):
        self.assertIn("CAMINO: placa propia, un " + self.CPU, self.salida)
        self.assertIn("juego.json: 2 sets", self.salida.replace("\\", "/"))
        for raiz, _, nombres in os.walk(self.juego):
            for n in nombres if os.path.basename(raiz) != "__pycache__" else ():
                with open(os.path.join(raiz, n), encoding="utf-8", newline="") as f:
                    texto = f.read()
                self.assertNotRegex(texto, r"@[A-Z_]+@|(?i:mijuego)|\r", n)
                if self.CPU == "Z80" and n not in ("ficha.md", "ESTADO.md"):
                    self.assertNotRegex(texto, r"68000|m68k", n)
        self.assertEqual(sorted(os.listdir(os.path.join(self.juego, "mame"))),
                         ["captura.lua", "entrada.lua", "medir_tiempos.lua", "volcado_cuadros.lua", "volcar_programa.lua"])
        r = self.correr("tools/alta/validar_juego.py", "juegos/demo", "--roms", self.roms, "--xml", self.xml)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        for g in range(1, 8):
            self.assertRegex(r.stdout, r"AVISO: por completar en G%d: \S+:\d+" % g)
        self.assertIn("REGIONES = {\n    %s\n}" % "\n    ".join(self.REGIONES), self.leer("tools/regiones.py"))
        self.assertEqual(re.findall(r"^#define (DEMO_\w*TAM) +(\w+)$", self.leer("src/demo.h"), re.MULTILINE), self.TAMANOS)
        r = self.correr("tools/alta/nuevo_juego.py", "demo", "--xml", self.xml)
        self.assertEqual(r.returncode, 2, "no pisa lo que ya está")

    def test_2_el_esqueleto_pasa_sus_compuertas(self):
        """Con la ficha y los huecos completos y las ocho compuertas cerradas: el validador y todas las pruebas que no piden MAME."""
        ficha = self.leer("ficha.md")
        antes = "240, hasta que la CPU la atiende.»"
        self.assertIn(antes, ficha)
        ficha = re.sub(r"^- Las IRQ y el perro guardián.*$", "- IRQ de nivel %d en la línea 240, hasta que la CPU la atiende.\n"
                       "- Perro guardián de 3 s." % self.NIVEL, ficha, flags=re.MULTILINE)
        base, tam = self.RAM
        ficha = ficha.replace("- " + comun.PENDIENTE, "- ram main %x %x\n- ram_sin_pila main %x %x" % (base, tam, base, tam - 0x200))
        ficha = ficha.replace(comun.PENDIENTE, "medido")
        self.escribir("ficha.md", ficha)
        estado = self.leer("ESTADO.md")
        for g in comun.GATES:
            estado = re.sub(r"^\| %s \|.*$" % g, "| %s | hecha | la prueba | 2026-01-01 | - | |" % g, estado, flags=re.MULTILINE)
        self.escribir("ESTADO.md", estado)
        r = self.correr("tools/alta/validar_juego.py", "juegos/demo")
        self.assertEqual(r.returncode, 1)
        self.assertEqual(sorted(set(re.findall(r"ERROR: G(\d) está cerrada y queda por completar: ", r.stdout))), list("1234567"))
        for raiz, _, nombres in os.walk(self.juego):
            for n in nombres:
                rel = os.path.relpath(os.path.join(raiz, n), self.juego).replace(os.sep, "/")
                if not rel.endswith((".pyc", ".json")):
                    self.escribir(rel, re.sub(comun.PENDIENTE + r" \(G\d\)", "Medido", self.leer(rel)))
        r = self.correr("tools/alta/validar_juego.py", "juegos/demo")
        self.assertEqual(r.returncode, 0, r.stdout)

        r = self.correr("-m", "unittest", "discover", "-s", "juegos/demo/tests", "-v", DEMO_ROMS=self.roms)
        # Lo único que no puede cumplir sin escribirle el vídeo y el sonido: que la imagen cambie y que haya muestras de audio
        self.assertEqual(re.findall(r"^(test_\w+) .*\.\.\. (?:FAIL|ERROR)$", r.stderr, re.MULTILINE), ["test_g7_el_driver_guarda_y_carga_el_estado"],
                         r.stdout + r.stderr)
        fallos = re.findall(r"FALLO línea \d+: (.*)$", r.stderr, re.MULTILINE)
        self.assertEqual([f.split("(")[0].strip() for f in fallos], ["imagen_crc", ""], fallos)
        self.assertIn("muestras1 > ", fallos[1])
        pasan = set(re.findall(r"^(test_\w+) .*\.\.\. ok$", r.stderr, re.MULTILINE))
        self.assertLessEqual({"test_g0_la_carpeta_pasa_el_validador", "test_g1_las_rom_de_cada_set_y_la_cpu_desde_el_reset",
                              "test_g2_cada_set_arranca_y_dos_corridas_dan_lo_mismo", "test_g3_un_programa_inventado_corre_igual_recompilado",
                              "test_g3_cada_set_recompilado_corre_como_el_interprete", "test_g6_cada_set_juega_una_partida_larga_sin_reinicios",
                              "test_g7_el_driver_cumple_el_contrato", "test_la_tabla_de_sets_es_la_de_la_ficha"}, pasan, r.stderr)
        # y las que recorren todos los juegos del repo lo toman sin que nadie lo anote
        r = self.correr("-m", "unittest", "discover", "-s", "placas/comun/tests", "-p", "test_[cd]*.py", "-k", "Describir", "-k", "Tablas", "-k", "Capas")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)


class PlacaPropiaZ80(PlacaPropia):
    """Lo mismo, con un Z80 como CPU principal."""
    CHIPS, DISPOSITIVOS = (Z80_PRINCIPAL, YM), ("z80", "ym2151")
    ARCHIVOS = {"p0.bin": PROGRAMA_Z80[:0x800], "p1.bin": PROGRAMA_Z80[0x800:], "p2.bin": ALTA, "g.bin": GRAFICOS,
                "demoa/c1.bin": PROGRAMA_Z80[0x800:-1] + b"\x01"}
    ROMS = [rom("p0.bin", ARCHIVOS["p0.bin"], "maincpu", 0), rom("p1.bin", ARCHIVOS["p1.bin"], "maincpu", 0x800),
            rom("p2.bin", ALTA, "maincpu", 0x4000), rom("g.bin", GRAFICOS, "gfx1", 0)]
    CLON = [ROMS[0], rom("c1.bin", ARCHIVOS["demoa/c1.bin"], "maincpu", 0x800)] + ROMS[2:]
    CPU, NIVEL, RAM = "Z80", 1, (0x1000, 0x1000)
    REGIONES = ('"maincpu": ("DEMO_REG_PROG", "ROM_LINEAL"),', '"gfx1": ("DEMO_REG_GFX1", "ROM_LINEAL"),')
    TAMANOS = [("DEMO_ROM_TAM", "0x4800u"), ("DEMO_GFX1_TAM", "0x1000u"), ("DEMO_RAM_TAM", "0x1000u")]


if __name__ == "__main__":
    unittest.main()
