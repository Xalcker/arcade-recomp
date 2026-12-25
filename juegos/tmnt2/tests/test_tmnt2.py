"""Pruebas de G1 (CPU y ROM), G2 (arranque) y G4 (vídeo) de TMNT2. Las de G3 (recompilación) están en test_tmnt2_recomp.py.

    python -m unittest discover -s juegos/tmnt2/tests -p "test_*.py"

Siempre corren (hace falta un compilador de C: clang, gcc o cc; sin él, se saltan las de C): las comprobaciones en C de
`test_tmnt2.c` (CRC-32, entrelazado, lista de sets, errores del cargador, bus, 68000 sobre el bus, E/S, EEPROM, IRQ, watchdog y
volcado del oráculo), que la tabla de CRC-32 y SHA-1 del cargador es exactamente la de `ficha.md`, y los finales de línea. Con
variables de entorno, además:

  TMNT2_ROMS   carpeta del set padre `tmnt2` (los clones, en subcarpetas con su nombre): comprueba los 7 sets con el cargador
               (91 archivos), que los archivos dañados, truncados o ausentes se rechazan con su mensaje, que el 68000 corre
               200 000 instrucciones desde el reset de cada set sin detenerse ni dar ninguna excepción, y que `tmnt2run` arranca
               cada set (IRQ de nivel 4 en cada cuadro, sin reinicios del watchdog) con un volcado válido y determinista.
  MAME_EXE     (con TMNT2_ROMS, y con la carpeta llamada `tmnt2`) ejecuta MAME 0.289: con `mame/volcar_programa.lua` compara, set por
               set, la ventana de ROM del 68000 (1 MB) y unas lecturas con las de `tmnt2check` (G1); con
               `mame/volcado_cuadros.lua`, 300 entradas a la IRQ de cada set contra el volcado de `tmnt2run` con `oraculo.py`
               (G2.1); y con `mame/medir_watchdog.lua`, los ciclos entre toques al watchdog (G2.2).
  SST_M68K     carpeta con los *.json.gz de las SingleStepTests del 68000 (testroms/680x0/68000/v1 de retrorecomp): las corre
               contra el núcleo común con la cabecera de la placa de TMNT2 (`tools/inventario/m68k_sst.py --host`).
"""
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import unittest

AQUI = os.path.dirname(os.path.abspath(__file__))
JUEGO = os.path.dirname(AQUI)
RAIZ = os.path.dirname(os.path.dirname(JUEGO))
sys.path.insert(0, os.path.join(RAIZ, "tools", "alta"))
import comun  # noqa: E402

NUCLEOS = os.path.join(RAIZ, "nucleos")
PLACA = os.path.join(RAIZ, "placas", "konami-tmnt2")
# Lo mismo que lleva la biblioteca tmnt2_core: la placa común, lo del juego y los núcleos
FUENTES = [os.path.join(PLACA, "src", n) for n in ("kt2_bus.c", "kt2_estado.c", "kt2_io.c", "kt2_load.c", "kt2_oraculo.c", "kt2_placa.c",
                                                   "kt2_sonido.c", "kt2_video.c")] + [
    os.path.join(JUEGO, "src", n) for n in ("kt2_formato.c", "kt2_sets.c", "tmnt2_prot.c")] + [
    os.path.join(NUCLEOS, *n.split("/")) for n in ("bus/bus.c", "crc32/crc32.c", "er5911/eeprom_er5911.c", "estado/estado.c",
                                                  "k052109/k052109.c", "k053251/k053251.c", "k053260/k260.c",
                                                  "m68k/m68k.c", "m68k/m68k_dis.c", "png/png.c", "sha1/sha1.c", "ym2151/opm.c",
                                                  "z80/z80.c")]
INCLUIR = [os.path.join(JUEGO, "src"), os.path.join(PLACA, "src"), os.path.join(PLACA, "tools")] + [
    os.path.join(NUCLEOS, n) for n in ("bus", "crc32", "er5911", "estado", "k052109", "k053251", "k053260", "m68k",
                                       "m68k_gen", "m68k_placa", "png", "sha1", "ym2151", "z80")]
# Los programas que llevan algo de la placa además de FUENTES
TMNT2RUN = [os.path.join(JUEGO, "tools", "tmnt2run.c"), os.path.join(PLACA, "tools", "kt2_diag.c")]
TMNT2RECOMP = [os.path.join(PLACA, "tools", "kt2recomp.c"), os.path.join(NUCLEOS, "m68k_gen", "m68k_gen.c")]
ORACULO = os.path.join(RAIZ, "tools", "oraculo", "oraculo.py")
SETS = ("tmnt2", "tmht22pe", "tmht24pe", "tmnt22pu", "tmnt24pu", "tmnt2a", "tmnt2o")
# Direcciones sin efectos que se leen en MAME y en tmnt2check (ni E/S ni chips: 0x1C0000-0x1C08FF, 0x5A0000-0x5C07FF, 0x600000-0x603FFF)
LECTURAS = "080000,0ffffe,100000,103ffe,108000,110000,200000,400000,800000,fffffe"


def compilador():
    return shutil.which("clang") or shutil.which("gcc") or shutil.which("cc")


def compilar(cc, salida, principal):
    """`principal` es un archivo o la lista de los que forman el programa"""
    cmd = [cc, "-std=c99", "-Wall", "-Wextra", "-O1", "-D_CRT_SECURE_NO_WARNINGS"]
    for d in INCLUIR:
        cmd += ["-I", d]
    principales = [principal] if isinstance(principal, str) else list(principal)
    cmd += ["-o", salida] + principales + FUENTES + ([] if os.name == "nt" else ["-lm"])     # -lm: la protección usa pow
    c = subprocess.run(cmd, capture_output=True, encoding="utf-8", errors="replace")
    if c.returncode != 0:
        raise AssertionError(c.stderr)
    if "clang" in os.path.basename(cc) and c.stderr.strip():
        raise AssertionError("avisos con clang -Wall -Wextra:\n" + c.stderr)


def ejecutar(exe, *args, **kw):
    return subprocess.run([exe] + [str(a) for a in args], capture_output=True, encoding="utf-8", errors="replace", **kw)


class Programas(unittest.TestCase):
    """Compila las pruebas en C y la herramienta tmnt2check una vez."""

    @classmethod
    def setUpClass(cls):
        cls.cc = compilador()
        if not cls.cc:
            raise unittest.SkipTest("sin compilador de C")
        cls.dir = tempfile.TemporaryDirectory()
        ext = ".exe" if os.name == "nt" else ""
        cls.prueba = os.path.join(cls.dir.name, "test_tmnt2" + ext)
        cls.check = os.path.join(cls.dir.name, "tmnt2check" + ext)
        cls.corre = os.path.join(cls.dir.name, "tmnt2run" + ext)
        compilar(cls.cc, cls.prueba, os.path.join(AQUI, "test_tmnt2.c"))
        compilar(cls.cc, cls.check, os.path.join(JUEGO, "tools", "tmnt2check.c"))
        compilar(cls.cc, cls.corre, TMNT2RUN)
        # (G3) el generador de la placa
        cls.recomp = os.path.join(cls.dir.name, "tmnt2recomp" + ext)
        compilar(cls.cc, cls.recomp, TMNT2RECOMP)

    @classmethod
    def tearDownClass(cls):
        cls.dir.cleanup()


class SinRom(Programas):
    def test_pruebas_en_c(self):
        r = ejecutar(self.prueba, self.dir.name)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertRegex(r.stdout, r"\d+ comprobaciones, 0 fallos")

    def test_uso_incorrecto(self):
        self.assertEqual(ejecutar(self.check).returncode, 2)
        self.assertEqual(ejecutar(self.check, ".", "--todos", "--set", "tmnt2").returncode, 2)
        self.assertEqual(ejecutar(self.check, ".", "--no-existe").returncode, 2)
        self.assertEqual(ejecutar(self.corre).returncode, 2)
        self.assertEqual(ejecutar(self.corre, ".", "--no-existe").returncode, 2)

    def test_tmnt2run_sin_el_codigo_recompilado_lo_dice_antes_de_cargar_nada(self):
        # (G3) el tmnt2run de aquí no trae el código generado: --mode recomp y validate fallan con su mensaje, sin tocar las ROM
        for modo in ("recomp", "validate"):
            r = ejecutar(self.corre, os.path.join(self.dir.name, "no_existe"), "--mode", modo)
            self.assertEqual(r.returncode, 1, modo)
            self.assertIn("no trae el código recompilado", r.stderr)
        self.assertEqual(ejecutar(self.corre, ".", "--mode", "otro").returncode, 2)
        self.assertEqual(ejecutar(self.corre, ".", "--mode", "recomp", "--trace", "t").returncode, 2)

    def test_tmnt2recomp_sin_roms_o_mal_usado_falla_con_su_mensaje(self):
        self.assertEqual(ejecutar(self.recomp).returncode, 2)
        self.assertEqual(ejecutar(self.recomp, ".").returncode, 2)                      # falta -o
        self.assertEqual(ejecutar(self.recomp, ".", "-o", self.dir.name, "--no-existe").returncode, 2)
        self.assertEqual(ejecutar(self.recomp, "-h").returncode, 0)
        destino = os.path.join(self.dir.name, "gen-sin-roms")
        r = ejecutar(self.recomp, os.path.join(self.dir.name, "no_existe"), "-o", destino)
        self.assertEqual(r.returncode, 1)
        self.assertIn("tmnt2recomp: no se pudo abrir", r.stderr)
        self.assertFalse(os.path.exists(destino), "sin ROM no escribe nada")

    def test_tmnt2run_sin_roms_falla_con_su_mensaje(self):
        r = ejecutar(self.corre, os.path.join(self.dir.name, "no_existe"))
        self.assertEqual(r.returncode, 1)
        self.assertIn("FALLA: no se pudo abrir", r.stderr)

    def test_sin_roms_falla_con_su_mensaje(self):
        r = ejecutar(self.check, os.path.join(self.dir.name, "no_existe"))
        self.assertEqual(r.returncode, 1)
        self.assertIn("FALLA: no se pudo abrir", r.stdout)


def tabla_c():
    """({set: [(nombre, tam, crc, sha1)]}, [comunes]) leídos del código fuente del cargador"""
    with open(os.path.join(JUEGO, "src", "kt2_sets.c"), encoding="utf-8") as f:
        texto = f.read()
    fila = re.compile(r'\{ "([^"]+)", 0x([0-9a-f]+), 0x([0-9a-f]{8})u, "([0-9a-f]{40})" \}')
    sets = {}
    cuerpo = texto.split("static const Kt2Set sets[", 1)[1].split("\n};", 1)[0]
    # Un set empieza en `    { "nombre",` y sigue hasta el siguiente
    partes = re.split(r'\n    \{ "([a-z0-9]+)",\n', "\n" + cuerpo)
    for i in range(1, len(partes), 2):
        sets[partes[i]] = [(n, int(t, 16), c, s) for n, t, c, s in fila.findall(partes[i + 1])]
    resto = texto.split("static const Kt2Archivo comunes[", 1)[1].split("\n};", 1)[0]
    comunes = [(n, int(t, 16), c, s) for n, t, c, s in fila.findall(resto)]
    return sets, comunes


class TablaDeSets(unittest.TestCase):
    """La tabla del cargador es la de la ficha (la ficha es la fuente única; el cargador es C)."""

    @classmethod
    def setUpClass(cls):
        with open(os.path.join(JUEGO, "ficha.md"), encoding="utf-8") as f:
            _, _, cls.ficha, errores = comun.parsear_ficha(f.read())
        assert not errores, errores
        cls.sets_c, cls.comunes_c = tabla_c()

    def test_los_mismos_sets_en_el_mismo_orden(self):
        self.assertEqual(tuple(self.ficha), SETS)
        self.assertEqual(tuple(self.sets_c), SETS)

    def test_cada_set_es_el_de_la_ficha(self):
        for nombre, (_, roms) in self.ficha.items():
            propios = [(r.nombre, r.tam, r.crc, r.sha1) for r in roms if r.region in ("maincpu", "eeprom")]
            self.assertEqual(len(propios), 5, nombre)
            self.assertEqual(self.sets_c[nombre], propios, "el cargador y la ficha difieren en el set %s" % nombre)

    def test_los_archivos_comunes_son_los_de_la_ficha_en_todos_los_sets(self):
        for nombre, (_, roms) in self.ficha.items():
            comunes = [(r.nombre, r.tam, r.crc, r.sha1) for r in roms if r.region not in ("maincpu", "eeprom")]
            self.assertEqual(self.comunes_c, comunes, "los archivos comunes del set %s no son los del cargador" % nombre)

    def test_son_13_archivos_por_set_y_91_en_total(self):
        self.assertEqual(len(self.comunes_c), 8)
        self.assertEqual(sum(len(v) + len(self.comunes_c) for v in self.sets_c.values()), 91)


class Archivos(unittest.TestCase):
    def test_finales_de_linea_lf_y_nada_prohibido(self):
        textos = {".c", ".h", ".py", ".lua", ".md"}
        for raiz, _, nombres in os.walk(JUEGO):
            if "__pycache__" in raiz:
                continue
            for n in nombres:
                if n != "CMakeLists.txt":
                    self.assertIn(os.path.splitext(n)[1], textos | {""}, "archivo que no es de texto en juegos/tmnt2: %s" % n)
                with open(os.path.join(raiz, n), "rb") as f:
                    self.assertNotIn(b"\r", f.read(), os.path.join(raiz, n))


def roms():
    carpeta = os.environ.get("TMNT2_ROMS")
    if not carpeta or not os.path.isdir(carpeta):
        raise unittest.SkipTest("define TMNT2_ROMS con la carpeta del set tmnt2 (los clones, en subcarpetas)")
    return carpeta


class ConRoms(Programas):
    def test_los_7_sets_coinciden_y_el_68000_arranca(self):
        carpeta = roms()
        r = ejecutar(self.check, carpeta, "--todos", "--instrucciones", 200000)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertIn("7 de 7 sets coinciden", r.stdout)
        self.assertEqual(r.stdout.count("13 archivos verificados (tamaño, CRC-32 y SHA-1)"), 7)
        for s in SETS:
            self.assertIn("%s: reset SSP=104B00 PC=001000 ciclos=40" % s, r.stdout)
            self.assertRegex(r.stdout, r"%s: 200000 instrucciones: .* detenido=0 " % s)
        self.assertNotIn("excepciones vector", r.stdout, "el 68000 no tiene que dar ninguna excepción en las primeras 200 000 instrucciones")

    def copiar(self):
        carpeta = roms()
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        destino = os.path.join(tmp.name, "tmnt2")
        shutil.copytree(carpeta, destino)
        return destino

    def test_un_archivo_danado_se_rechaza(self):
        d = self.copiar()
        ruta = os.path.join(d, "063uaa03.8g")
        with open(ruta, "r+b") as f:
            f.seek(1234)
            b = f.read(1)
            f.seek(1234)
            f.write(bytes([b[0] ^ 0x01]))
        r = ejecutar(self.check, d, "--set", "tmnt2")
        self.assertEqual(r.returncode, 1)
        self.assertRegex(r.stdout, r"tmnt2: FALLA: 063uaa03\.8g: CRC-32 [0-9a-f]{8}, se esperaba 0541fec9")

    def test_un_archivo_truncado_o_con_sobrante_se_rechaza(self):
        d = self.copiar()
        ruta = os.path.join(d, "063b01.2f")
        with open(ruta, "r+b") as f:
            f.truncate(0x8000)
        r = ejecutar(self.check, d, "--set", "tmnt2")
        self.assertEqual(r.returncode, 1)
        self.assertIn("FALLA: 063b01.2f: tamaño 32768, se esperaba 65536", r.stdout)
        with open(ruta, "r+b") as f:
            f.truncate(0x10001)           # un byte de más
        r = ejecutar(self.check, d, "--set", "tmnt2")
        self.assertEqual(r.returncode, 1)
        self.assertIn("FALLA: 063b01.2f: tamaño 65537, se esperaba 65536", r.stdout)

    def test_un_archivo_ausente_se_rechaza_y_los_clones_buscan_en_su_carpeta(self):
        d = self.copiar()
        os.remove(os.path.join(d, "063b06.1d"))
        r = ejecutar(self.check, d, "--set", "tmnt2a")
        self.assertEqual(r.returncode, 1)
        self.assertIn("FALLA: no se pudo abrir", r.stdout)
        self.assertIn("063b06.1d", r.stdout)
        # el archivo propio de un clon dañado: el mensaje dice cuál
        d = self.copiar()
        ruta = os.path.join(d, "tmnt2o", "063oaa04.10e")
        with open(ruta, "r+b") as f:
            f.write(b"\xff")
        r = ejecutar(self.check, d, "--set", "tmnt2o")
        self.assertEqual(r.returncode, 1)
        self.assertIn("063oaa04.10e: CRC-32", r.stdout)
        # y el clon de al lado no se ve afectado
        r = ejecutar(self.check, d, "--set", "tmnt2a")
        self.assertEqual(r.returncode, 0, r.stdout)

    def test_la_eeprom_danada_de_un_clon_se_rechaza(self):
        d = self.copiar()
        ruta = os.path.join(d, "tmht24pe", "tmnt2_eaa.nv")
        with open(ruta, "r+b") as f:
            f.write(b"\x00\x00")
        r = ejecutar(self.check, d, "--set", "tmht24pe")
        self.assertEqual(r.returncode, 1)
        self.assertIn("tmnt2_eaa.nv: CRC-32", r.stdout)


class ConMame(Programas):
    def test_la_rom_del_68000_y_las_lecturas_son_las_de_mame(self):
        carpeta = roms()
        mame = os.environ.get("MAME_EXE")
        if not mame or not os.path.isfile(mame):
            self.skipTest("define MAME_EXE con la ruta de mame.exe (0.289)")
        if os.path.basename(os.path.normpath(carpeta)) != "tmnt2":
            self.skipTest("la carpeta de ROMs tiene que llamarse tmnt2 (el padre) para que MAME encuentre el padre y los clones")
        guion = os.path.join(JUEGO, "mame", "volcar_programa.lua")
        rompath = "%s;%s" % (carpeta, os.path.dirname(os.path.normpath(carpeta)))
        for s in SETS:
            with self.subTest(set=s), tempfile.TemporaryDirectory() as tmp:
                entorno = dict(os.environ, TMNT2_SALIDA=os.path.join(tmp, "mame"), TMNT2_LECTURAS=LECTURAS)
                m = subprocess.run([mame, s, "-rompath", rompath, "-video", "none", "-sound", "none", "-seconds_to_run", "1",
                                    "-skip_gameinfo", "-autoboot_script", guion], cwd=tmp, env=entorno,
                                   capture_output=True, encoding="utf-8", errors="replace", timeout=120)
                self.assertEqual(m.returncode, 0, m.stdout + m.stderr)
                nuestra = os.path.join(tmp, "nuestra.rom")
                r = ejecutar(self.check, carpeta, "--set", s, "--volcar-rom", nuestra, "--leer", LECTURAS)
                self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
                with open(os.path.join(tmp, "mame.rom"), "rb") as a, open(nuestra, "rb") as b:
                    rom_mame, rom_nuestra = a.read(), b.read()
                self.assertEqual(len(rom_mame), 0x100000)
                self.assertTrue(rom_mame == rom_nuestra, "la ROM del 68000 de %s no es la que ve MAME" % s)
                with open(os.path.join(tmp, "mame.txt"), encoding="utf-8") as f:
                    lecturas_mame = [l for l in f.read().splitlines() if l.startswith("leer ")]
                lecturas_nuestras = [l for l in r.stdout.splitlines() if l.startswith("leer ")]
                self.assertEqual(len(lecturas_mame), len(LECTURAS.split(",")))
                self.assertEqual(lecturas_mame, lecturas_nuestras)


def python_oraculo(*args):
    return subprocess.run([sys.executable, "-I", ORACULO] + [str(a) for a in args], capture_output=True, encoding="utf-8", errors="replace")


class ArranqueConRoms(Programas):
    """G2 sin MAME: cada set arranca, con un volcado válido y determinista."""

    def test_cada_set_arranca_con_un_volcado_valido_y_determinista(self):
        carpeta = roms()
        for s in SETS:
            with self.subTest(set=s), tempfile.TemporaryDirectory() as tmp:
                a, b = os.path.join(tmp, "a.txt"), os.path.join(tmp, "b.txt")
                r = ejecutar(self.corre, carpeta, "--set", s, "--frames", 400, "--dump-frames", a, "--dump-samples", 100)
                self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
                m = re.search(r"IRQ de nivel 4: (\d+) \(reconocidas (\d+)\), toques al watchdog: (\d+), reinicios por watchdog: (\d+)", r.stdout)
                self.assertIsNotNone(m, r.stdout)
                self.assertEqual(m.group(1), m.group(2), "cada IRQ pedida se reconoce")
                self.assertGreaterEqual(int(m.group(1)), 100)
                self.assertEqual(m.group(4), "0", "el watchdog no reinicia")
                self.assertIn("detenido=0", r.stdout)
                self.assertNotIn("excepciones vector", r.stdout.replace("excepciones vector 28", ""), "solo la IRQ de nivel 4 (vector 28)")
                r2 = ejecutar(self.corre, carpeta, "--set", s, "--frames", 400, "--dump-frames", b, "--dump-samples", 100)
                self.assertEqual(r2.returncode, 0)
                with open(a, "rb") as fa, open(b, "rb") as fb:
                    self.assertEqual(fa.read(), fb.read(), "dos corridas dan el mismo volcado")
                v = python_oraculo("validar", a)
                self.assertEqual(v.returncode, 0, v.stdout + v.stderr)
                self.assertIn("100 H", v.stdout)

    def test_nvram_se_lee_y_se_exige_completa(self):
        carpeta = roms()
        with tempfile.TemporaryDirectory() as tmp:
            borrada = os.path.join(tmp, "borrada.nv")
            with open(borrada, "wb") as f:
                f.write(b"\xff" * 128)
            r = ejecutar(self.corre, carpeta, "--frames", 100, "--nvram", borrada)
            self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
            corta = os.path.join(tmp, "corta.nv")
            with open(corta, "wb") as f:
                f.write(b"\xff" * 10)
            r = ejecutar(self.corre, carpeta, "--frames", 100, "--nvram", corta)
            self.assertEqual(r.returncode, 1)
            self.assertIn("FALLA: no se pudieron leer 128 bytes", r.stderr)


class ArranqueConMame(Programas):
    """G2.1 y G2.2: el volcado y los ciclos de tmnt2run contra MAME 0.289."""

    def preparar(self):
        carpeta = roms()
        mame = os.environ.get("MAME_EXE")
        if not mame or not os.path.isfile(mame):
            self.skipTest("define MAME_EXE con la ruta de mame.exe (0.289)")
        if os.path.basename(os.path.normpath(carpeta)) != "tmnt2":
            self.skipTest("la carpeta de ROMs tiene que llamarse tmnt2 (el padre) para que MAME encuentre el padre y los clones")
        rompath = "%s;%s" % (carpeta, os.path.dirname(os.path.normpath(carpeta)))
        return carpeta, mame, rompath

    def mame(self, mame, rompath, s, guion, tmp, entorno):
        env = dict(os.environ, **entorno)
        m = subprocess.run([mame, s, "-rompath", rompath, "-video", "none", "-sound", "none", "-nothrottle", "-skip_gameinfo",
                            "-seconds_to_run", "100", "-autoboot_script", os.path.join(JUEGO, "mame", guion)], cwd=tmp, env=env,
                           capture_output=True, encoding="utf-8", errors="replace", timeout=300)
        self.assertEqual(m.returncode, 0, m.stdout + m.stderr)

    def test_el_volcado_de_cada_set_es_el_de_mame(self):
        carpeta, mame, rompath = self.preparar()
        for s in SETS:
            with self.subTest(set=s), tempfile.TemporaryDirectory() as tmp:
                ref = os.path.join(tmp, "mame.txt")
                self.mame(mame, rompath, s, "volcado_cuadros.lua", tmp, {"MAME_SALIDA": tmp, "MAME_VOLCADO": ref, "MAME_IRQS": "300"})
                nuestro = os.path.join(tmp, "nuestro.txt")
                r = ejecutar(self.corre, carpeta, "--set", s, "--frames", 100000, "--dump-frames", nuestro, "--dump-samples", 300)
                self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
                c = python_oraculo("comparar", "--json", ref, nuestro)
                self.assertIn(c.returncode, (0, 1), c.stdout + c.stderr)      # 1: la RAM entera difiere (las pilas), ver abajo
                j = json.loads(c.stdout)
                self.assertEqual(j["errores"], [])
                regiones = {r["region"]: r["distintos"] for r in j["regiones"]}
                # Lo que no depende de dónde llega la IRQ es idéntico en los 300 cuadros: la paleta, la RAM de sprites (que arma la
                # protección 053990: G4) y la RAM sin las pilas ni los registros que guarda el manejador
                # ...y la RAM del Z80 (G5, la del instante del vblank)
                for nombre in ("pal", "spr", "zram", "ram_baja_sin_pila", "ram_media_sin_pila", "ram_alta_sin_pila"):
                    self.assertEqual(regiones[nombre], 0, "la región %s difiere de MAME" % nombre)
                self.assertGreater(regiones["ram"], 0, "la RAM entera difiere en las pilas (si deja de hacerlo, hay que revisar las regiones)")
                # ...y también todo lo que el 68000 escribe en la EEPROM, el control y el sonido, sus 64 primeras lecturas y lo que el Z80
                # escribe en el YM2151, el K053260 y el aviso del NMI (G5): mismo orden, mismo valor y mismo cuadro
                flujos = {f["flujo"]: f for f in j["flujos"]}
                self.assertEqual(sorted(flujos), ["R main 1c0100-1c0103", "W audio f800-f801", "W audio fa00-fa2f", "W audio fc00",
                                                   "W main 1c0200-1c0201", "W main 1c0300-1c0301", "W main 5c0600-5c0605"])
                for nombre, f in flujos.items():
                    self.assertEqual(f["distintos"], 0, nombre)
                    self.assertEqual(f["eventos_a"], f["eventos_b"], nombre)
                self.assertEqual(flujos["R main 1c0100-1c0103"]["eventos_a"], 64)
                self.assertGreater(flujos["W main 1c0200-1c0201"]["eventos_a"], 10000)
                self.assertGreater(flujos["W audio f800-f801"]["eventos_a"], 3000)
                self.assertGreater(flujos["W audio fa00-fa2f"]["eventos_a"], 30000)

    def test_los_ciclos_entre_toques_al_watchdog_son_los_de_mame(self):
        carpeta, mame, rompath = self.preparar()
        for s in SETS:
            with self.subTest(set=s), tempfile.TemporaryDirectory() as tmp:
                ref = os.path.join(tmp, "mame.txt")
                self.mame(mame, rompath, s, "medir_watchdog.lua", tmp, {"MAME_MEDIDA": ref, "MAME_TOQUES": "800"})
                nuestro, volcado = os.path.join(tmp, "nuestro.txt"), os.path.join(tmp, "v.txt")
                r = ejecutar(self.corre, carpeta, "--set", s, "--frames", 500, "--medir-watchdog", nuestro, "--dump-frames", volcado)
                self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
                with open(volcado, encoding="utf-8") as f:
                    manejador = int(re.search(r"^# irq main ([0-9a-f]+)$", f.read(), re.M).group(1), 16)
                with open(ref, encoding="utf-8") as f:
                    mame_l = [l.split() for l in f if l.strip()]
                with open(nuestro, encoding="utf-8") as f:
                    nuestro_l = [l.split() for l in f if l.strip()][:len(mame_l)]
                self.assertEqual(len(mame_l), 800)
                self.assertEqual(len(nuestro_l), 800)
                fuera, dentro = set(), []
                for a, b in zip(mame_l, nuestro_l):
                    d = int(b[1]) - int(a[1])
                    pc = int(a[2], 16)
                    (dentro.append(d) if manejador <= pc < manejador + 0x80 else fuera.add(d))
                # Fuera de la IRQ, exacto: la misma diferencia de 10 ciclos en todos los toques (MAME da el tiempo del principio
                # de la instrucción y tmnt2run el del acceso, ya dentro de ella): los intervalos entre toques son idénticos
                self.assertEqual(fuera, {10}, "los ciclos entre toques fuera de la IRQ no son los de MAME")
                # Dentro del manejador cambia en qué punto del bucle de espera llega la IRQ (ver ficha.md): medido entre -31 y +13
                # ciclos de diferencia (con los 10 de arriba) en los 7 sets; se pide que siga dentro de -45 a +15
                self.assertTrue(dentro)
                self.assertTrue(all(-45 <= d <= 15 for d in dentro), "la entrada a la IRQ se separa más de lo medido: %s" % sorted(set(dentro)))


    def test_la_fase_del_vblank_es_la_de_mame(self):
        # El primer vblank cae a un periodo (270 336 ciclos) del reset y los siguientes cada periodo, sin deriva: el 68000 lee el
        # vector de la IRQ unas decenas de ciclos después del vblank, en MAME y en tmnt2run. Con la fase de 24 líneas mal puesta,
        # la entrada caería a 24 576 ciclos de la de MAME.
        carpeta, mame, rompath = self.preparar()
        for s in ("tmnt2", "tmnt2a"):
            with self.subTest(set=s), tempfile.TemporaryDirectory() as tmp:
                ref = os.path.join(tmp, "mame.txt")
                self.mame(mame, rompath, s, "medir_irq.lua", tmp, {"MAME_MEDIDA": ref, "MAME_IRQS": "200"})
                nuestro = os.path.join(tmp, "nuestro.txt")
                r = ejecutar(self.corre, carpeta, "--set", s, "--frames", 100000, "--dump-frames", os.path.join(tmp, "v.txt"),
                             "--dump-samples", 200, "--medir-irq", nuestro)
                self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
                with open(ref, encoding="utf-8") as f:
                    mame_l = [int(l.split()[1]) for l in f if l.strip()]
                with open(nuestro, encoding="utf-8") as f:
                    nuestro_l = [int(l.split()[1]) for l in f if l.strip()][:len(mame_l)]
                self.assertEqual(len(mame_l), 200)
                diferencias = [b - a for a, b in zip(mame_l, nuestro_l)]
                # Medido en 1000 entradas de tmnt2: entre -61 y -17 (tmnt2run anota el principio de la entrada, 28 ciclos antes de
                # que se lea el vector, y MAME el tiempo con la granularidad del bucle de espera)
                self.assertTrue(all(-100 <= d <= 20 for d in diferencias), "la entrada a la IRQ está a %s ciclos de la de MAME" % (
                    (min(diferencias), max(diferencias)),))


class SingleStepTests(unittest.TestCase):
    def correr(self, modo):
        carpeta = os.environ.get("SST_M68K")
        if not carpeta or not os.path.isdir(carpeta):
            self.skipTest("define SST_M68K con la carpeta testroms/680x0/68000/v1 de las SingleStepTests")
        cc = compilador()
        if not cc:
            self.skipTest("sin compilador de C")
        sst = os.path.join(RAIZ, "tools", "inventario", "m68k_sst.py")
        with tempfile.TemporaryDirectory() as tmp:
            salida = os.path.join(tmp, "cuentas.json")
            incluir = []
            for d in (os.path.join(JUEGO, "src"), os.path.join(NUCLEOS, "er5911"), os.path.join(NUCLEOS, "z80"),
                      os.path.join(NUCLEOS, "k053260"), os.path.join(NUCLEOS, "ym2151")):
                incluir += ["--incluir", d]
            r = subprocess.run([sys.executable, "-I", sst, "--sst", carpeta, "--nucleo", os.path.join(NUCLEOS, "m68k"),
                                "--host", os.path.join(PLACA, "src")] + incluir + ["--modo", modo, "--trabajo", tmp, "--json", salida,
                                "--cc", os.path.basename(cc)], capture_output=True, encoding="utf-8", errors="replace")
            self.assertIn(r.returncode, (0, 1), "%s%s" % (r.stdout, r.stderr))
            with open(salida, encoding="utf-8") as f:
                cuentas = json.load(f)
        total = sum(c["pruebas"] for c in cuentas.values())
        pasan = sum(c["pasan"] for c in cuentas.values())
        self.assertEqual((total, len(cuentas)), (1000058, 124))
        return pasan

    def test_el_interprete_con_la_placa_de_tmnt2_pasa_todas(self):
        self.assertEqual(self.correr("interprete"), 1000058)

    def test_el_codigo_generado_con_la_placa_de_tmnt2_pasa_todas(self):
        self.assertEqual(self.correr("recomp"), 1000058)


if __name__ == "__main__":
    unittest.main()
