"""Pruebas de G1 (CPU y ROM), G2 (arranque), G4 (vídeo), G5 (sonido), G6 (partida) y G7 (cierre) de Snow Bros.

    python -m unittest discover -s juegos/snowbros/tests -p "test_*.py"

Siempre corren (hace falta un compilador de C: clang, gcc o cc; sin él, se saltan las de C): las comprobaciones en C de
`test_snowbros.c` (entrelazado, lista de sets, errores del cargador, bus, E/S, 68000 sobre el bus, IRQ, perro guardián y
volcado del oráculo), que la tabla de CRC-32 y SHA-1 del cargador es exactamente la de `ficha.md`, y los finales de línea. Con
variables de entorno, además:

  SNOWBROS_ROMS  carpeta del set padre `snowbros` (los clones, en subcarpetas con su nombre): comprueba los 6 sets con el cargador
                 (24 archivos), que los archivos dañados, truncados o ausentes se rechazan con su mensaje, que el 68000 corre
                 200 000 instrucciones desde el reset de cada set sin detenerse ni dar ninguna excepción, y que `snowbrosrun`
                 arranca cada set (las tres IRQ en cada cuadro, sin reinicios del watchdog) con un volcado válido y determinista.
  MAME_EXE       (con SNOWBROS_ROMS, y con la carpeta llamada `snowbros`) ejecuta MAME 0.289: con `mame/volcar_programa.lua`
                 compara, set por set, la ventana de ROM del 68000 (256 KB) y unas lecturas con las de `snowbroscheck` (G1); con
                 `mame/volcado_cuadros.lua`, 600 entradas a la IRQ de cada set (6000 del padre) contra el volcado de `snowbrosrun`
                 con `oraculo.py` (G2.1); y con `mame/medir_tiempos.lua`, el PC y el ciclo de cada entrada a una IRQ y de cada
                 toque al watchdog del padre (G2.2). Con `--avanzar` (la entrada que camina, salta y dispara), además,
                 partidas de dos jugadores: 12 000 fotogramas de cada set sin reinicios del watchdog (no necesita MAME)
                 y, contra MAME, el volcado, el audio y las capturas de una partida del padre (G6).
  SST_M68K       carpeta con los *.json.gz de las SingleStepTests del 68000 (testroms/680x0/68000/v1 de retrorecomp): las corre
                 contra el núcleo común con la cabecera de la placa de Snow Bros (`tools/inventario/m68k_sst.py --host`).
"""
import array
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import unittest
import wave

AQUI = os.path.dirname(os.path.abspath(__file__))
JUEGO = os.path.dirname(AQUI)
RAIZ = os.path.dirname(os.path.dirname(JUEGO))
sys.path.insert(0, os.path.join(RAIZ, "tools", "alta"))
import comun  # noqa: E402

FUENTES = [os.path.join(JUEGO, "src", n) for n in ("snowbros_load.c", "snowbros_bus.c", "snowbros_placa.c",
                                                   "snowbros_oraculo.c", "snowbros_video.c", "snowbros_estado.c",
                                                   "snowbros_sonido.c")] + [
    os.path.join(RAIZ, "nucleos", "bus", "bus.c"),
    os.path.join(RAIZ, "nucleos", "z80", "z80.c"), os.path.join(RAIZ, "nucleos", "ym3812", "opl2_temporizadores.c"),
    os.path.join(RAIZ, "nucleos", "ym3812", "opl2.c"), os.path.join(RAIZ, "nucleos", "remuestreo", "lofi.c"),
    os.path.join(RAIZ, "nucleos", "png", "png.c"),
    os.path.join(RAIZ, "nucleos", "m68k", "m68k.c"), os.path.join(RAIZ, "nucleos", "m68k_irq", "m68k_irq.c"),
    os.path.join(RAIZ, "nucleos", "sha1", "sha1.c"), os.path.join(RAIZ, "nucleos", "crc32", "crc32.c"),
    os.path.join(RAIZ, "nucleos", "estado", "estado.c")]
INCLUIR = [os.path.join(JUEGO, "src"), os.path.join(RAIZ, "nucleos", "bus"),
           os.path.join(RAIZ, "nucleos", "m68k"), os.path.join(RAIZ, "nucleos", "m68k_irq"),
           os.path.join(RAIZ, "nucleos", "m68k_placa"), os.path.join(RAIZ, "nucleos", "png"), os.path.join(RAIZ, "nucleos", "z80"),
           os.path.join(RAIZ, "nucleos", "ym3812"), os.path.join(RAIZ, "nucleos", "remuestreo"),
           os.path.join(RAIZ, "nucleos", "sha1"), os.path.join(RAIZ, "nucleos", "crc32"), os.path.join(RAIZ, "nucleos", "estado")]
ORACULO = os.path.join(RAIZ, "tools", "oraculo", "oraculo.py")
sys.path.insert(0, os.path.dirname(ORACULO))
import oraculo  # noqa: E402
SETS = ("snowbros", "snowbrosa", "snowbrosb", "snowbrosc", "snowbrosd", "snowbrosj")
# Direcciones sin dispositivo que se leen en MAME y en snowbroscheck (medidas: MAME devuelve 0 en todas)
LECTURAS = "040000,080000,104000,400002,500006,c00000,fffffe"

# La partida de G6: dos jugadores con la entrada de avanzar e invulnerables (DSW2 = BF), en MAME y aquí
PARTIDA = {"MAME_ENTRADA": "avanzar", "MAME_JUGADORES": "2", "MAME_DSW2": "BF"}
PARTIDA_NUESTRA = ("--avanzar", "--jugadores", "2", "--dsw2", "BF")


def compilador():
    return shutil.which("clang") or shutil.which("gcc") or shutil.which("cc")


def compilar(cc, salida, principal):
    cmd = [cc, "-std=c99", "-Wall", "-Wextra", "-O1", "-D_CRT_SECURE_NO_WARNINGS"]
    for d in INCLUIR:
        cmd += ["-I", d]
    cmd += ["-o", salida, principal] + FUENTES
    c = subprocess.run(cmd, capture_output=True, encoding="utf-8", errors="replace")
    if c.returncode != 0:
        raise AssertionError(c.stderr)
    if "clang" in os.path.basename(cc) and c.stderr.strip():
        raise AssertionError("avisos con clang -Wall -Wextra:\n" + c.stderr)


def ejecutar(exe, *args, **kw):
    return subprocess.run([exe] + [str(a) for a in args], capture_output=True, encoding="utf-8", errors="replace", **kw)


class Programas(unittest.TestCase):
    """Compila las pruebas en C y las herramientas snowbroscheck y snowbrosrun una vez."""

    @classmethod
    def setUpClass(cls):
        cls.cc = compilador()
        if not cls.cc:
            raise unittest.SkipTest("sin compilador de C")
        cls.dir = tempfile.TemporaryDirectory()
        ext = ".exe" if os.name == "nt" else ""
        cls.prueba = os.path.join(cls.dir.name, "test_snowbros" + ext)
        cls.check = os.path.join(cls.dir.name, "snowbroscheck" + ext)
        cls.corre = os.path.join(cls.dir.name, "snowbrosrun" + ext)
        compilar(cls.cc, cls.prueba, os.path.join(AQUI, "test_snowbros.c"))
        compilar(cls.cc, cls.check, os.path.join(JUEGO, "tools", "snowbroscheck.c"))
        compilar(cls.cc, cls.corre, os.path.join(JUEGO, "tools", "snowbrosrun.c"))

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
        self.assertEqual(ejecutar(self.check, ".", "--todos", "--set", "snowbros").returncode, 2)
        self.assertEqual(ejecutar(self.check, ".", "--no-existe").returncode, 2)
        self.assertEqual(ejecutar(self.corre).returncode, 2)
        self.assertEqual(ejecutar(self.corre, ".", "--no-existe").returncode, 2)
        self.assertEqual(ejecutar(self.corre, ".", "--frames", "0").returncode, 2)
        self.assertEqual(ejecutar(self.corre, ".", "--jugadores", "2").returncode, 2)       # solo con --avanzar
        self.assertEqual(ejecutar(self.corre, ".", "--avanzar", "--jugadores", "3").returncode, 2)
        self.assertEqual(ejecutar(self.corre, ".", "--avanzar", "--sin-entrada").returncode, 2)

    def test_sin_roms_falla_con_su_mensaje(self):
        r = ejecutar(self.check, os.path.join(self.dir.name, "no_existe"))
        self.assertEqual(r.returncode, 1)
        self.assertIn("FALLA: no se pudo abrir", r.stdout)
        r = ejecutar(self.corre, os.path.join(self.dir.name, "no_existe"))
        self.assertEqual(r.returncode, 1)
        self.assertIn("FALLA: no se pudo abrir", r.stdout)


def tabla_c():
    """({set: [(nombre, tam, crc, sha1)]}, [comunes]) leídos del código fuente del cargador"""
    with open(os.path.join(JUEGO, "src", "snowbros_load.c"), encoding="utf-8") as f:
        texto = f.read()
    fila = re.compile(r'\{ "([^"]+)", 0x([0-9a-f]+), 0x([0-9a-f]{8})u, "([0-9a-f]{40})" \}')
    sets = {}
    cuerpo = texto.split("static const SetRom sets[", 1)[1].split("\n};", 1)[0]
    # Un set empieza en `    { "nombre",` y sigue hasta el siguiente
    partes = re.split(r'\n    \{ "([a-z0-9]+)",\n', "\n" + cuerpo)
    for i in range(1, len(partes), 2):
        sets[partes[i]] = [(n, int(t, 16), c, s) for n, t, c, s in fila.findall(partes[i + 1])]
    resto = texto.split("static const Archivo comunes[", 1)[1].split("\n};", 1)[0]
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
            propios = [(r.nombre, r.tam, r.crc, r.sha1) for r in roms if r.region == "maincpu"]
            self.assertEqual(len(propios), 2, nombre)
            self.assertEqual(self.sets_c[nombre], propios, "el cargador y la ficha difieren en el set %s" % nombre)

    def test_los_archivos_comunes_son_los_de_la_ficha_en_todos_los_sets(self):
        for nombre, (_, roms) in self.ficha.items():
            comunes = [(r.nombre, r.tam, r.crc, r.sha1) for r in roms if r.region != "maincpu"]
            self.assertEqual(self.comunes_c, comunes, "los archivos comunes del set %s no son los del cargador" % nombre)

    def test_son_4_archivos_por_set_y_24_en_total(self):
        self.assertEqual(len(self.comunes_c), 2)
        self.assertEqual(sum(len(v) + len(self.comunes_c) for v in self.sets_c.values()), 24)


class Archivos(unittest.TestCase):
    def test_finales_de_linea_lf_y_nada_prohibido(self):
        textos = {".c", ".h", ".py", ".lua", ".md", ".json"}
        for raiz, _, nombres in os.walk(JUEGO):
            if "__pycache__" in raiz:
                continue
            for n in nombres:
                if n != "CMakeLists.txt":
                    self.assertIn(os.path.splitext(n)[1], textos, "archivo que no es de texto en juegos/snowbros: %s" % n)
                with open(os.path.join(raiz, n), "rb") as f:
                    self.assertNotIn(b"\r", f.read(), os.path.join(raiz, n))


def roms():
    carpeta = os.environ.get("SNOWBROS_ROMS")
    if not carpeta or not os.path.isdir(carpeta):
        raise unittest.SkipTest("define SNOWBROS_ROMS con la carpeta del set snowbros (los clones, en subcarpetas)")
    return carpeta


class ConRoms(Programas):
    def test_los_6_sets_coinciden_y_el_68000_arranca(self):
        carpeta = roms()
        r = ejecutar(self.check, carpeta, "--todos", "--instrucciones", 200000)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertIn("6 de 6 sets coinciden", r.stdout)
        self.assertEqual(r.stdout.count("4 archivos verificados (tamaño, CRC-32 y SHA-1)"), 6)
        for s in SETS:
            self.assertIn("%s: reset SSP=103FFE PC=000822 ciclos=40" % s, r.stdout)
            self.assertRegex(r.stdout, r"%s: 200000 instrucciones: .* detenido=0 " % s)
        self.assertNotIn("excepciones vector", r.stdout, "el 68000 no tiene que dar ninguna excepción en las primeras 200 000 instrucciones")

    def copiar(self):
        carpeta = roms()
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        destino = os.path.join(tmp.name, "snowbros")
        shutil.copytree(carpeta, destino)
        return destino

    def test_un_archivo_danado_se_rechaza(self):
        d = self.copiar()
        ruta = os.path.join(d, "sn6.bin")
        with open(ruta, "r+b") as f:
            f.seek(1234)
            b = f.read(1)
            f.seek(1234)
            f.write(bytes([b[0] ^ 0x01]))
        r = ejecutar(self.check, d, "--set", "snowbros")
        self.assertEqual(r.returncode, 1)
        self.assertRegex(r.stdout, r"snowbros: FALLA: sn6\.bin: CRC-32 [0-9a-f]{8}, se esperaba 4899ddcf")

    def test_un_archivo_truncado_o_con_sobrante_se_rechaza(self):
        d = self.copiar()
        ruta = os.path.join(d, "sbros-4.29")
        with open(ruta, "r+b") as f:
            f.truncate(0x4000)
        r = ejecutar(self.check, d, "--set", "snowbros")
        self.assertEqual(r.returncode, 1)
        self.assertIn("FALLA: sbros-4.29: tamaño 16384, se esperaba 32768", r.stdout)
        with open(ruta, "r+b") as f:
            f.truncate(0x8001)            # un byte de más
        r = ejecutar(self.check, d, "--set", "snowbros")
        self.assertEqual(r.returncode, 1)
        self.assertIn("FALLA: sbros-4.29: tamaño 32769, se esperaba 32768", r.stdout)

    def test_un_archivo_ausente_se_rechaza_y_los_clones_buscan_en_su_carpeta(self):
        d = self.copiar()
        os.remove(os.path.join(d, "sbros-1.41"))
        r = ejecutar(self.check, d, "--set", "snowbrosa")
        self.assertEqual(r.returncode, 1)
        self.assertIn("FALLA: no se pudo abrir", r.stdout)
        self.assertIn("sbros-1.41", r.stdout)
        # el archivo propio de un clon dañado: el mensaje dice cuál
        d = self.copiar()
        ruta = os.path.join(d, "snowbrosj", "snowbros.3")
        with open(ruta, "r+b") as f:
            f.write(b"\xff")
        r = ejecutar(self.check, d, "--set", "snowbrosj")
        self.assertEqual(r.returncode, 1)
        self.assertIn("snowbros.3: CRC-32", r.stdout)
        # y el clon de al lado no se ve afectado
        r = ejecutar(self.check, d, "--set", "snowbrosa")
        self.assertEqual(r.returncode, 0, r.stdout)


class Driver(unittest.TestCase):
    """G7: driver.c (la ventana común) sin ventana. La prueba con ROM guarda, sigue, carga y compara."""

    def test_el_driver_guarda_y_carga_el_estado(self):
        cc = compilador()
        if not cc:
            self.skipTest("sin compilador de C")
        with tempfile.TemporaryDirectory() as tmp:
            exe = os.path.join(tmp, "test_driver" + (".exe" if os.name == "nt" else ""))
            cmd = [cc, "-std=c99", "-Wall", "-Wextra", "-O1", "-D_CRT_SECURE_NO_WARNINGS", "-I", os.path.join(RAIZ, "frontal")]
            for d in INCLUIR:
                cmd += ["-I", d]
            cmd += ["-o", exe, os.path.join(AQUI, "test_driver.c"), os.path.join(JUEGO, "driver.c")] + FUENTES
            c = subprocess.run(cmd, capture_output=True, encoding="utf-8", errors="replace")
            self.assertEqual((c.returncode, c.stderr.strip() if "clang" in os.path.basename(cc) else ""), (0, ""), c.stderr)
            r = ejecutar(exe)
            self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
            carpeta = os.environ.get("SNOWBROS_ROMS")
            if carpeta:
                r = ejecutar(exe, carpeta)
                self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
                self.assertIn(" 0 fallos", r.stdout)


class ConMame(Programas):
    def test_la_rom_del_68000_y_las_lecturas_son_las_de_mame(self):
        carpeta = roms()
        mame = os.environ.get("MAME_EXE")
        if not mame or not os.path.isfile(mame):
            self.skipTest("define MAME_EXE con la ruta de mame.exe (0.289)")
        if os.path.basename(os.path.normpath(carpeta)) != "snowbros":
            self.skipTest("la carpeta de ROMs tiene que llamarse snowbros (el padre) para que MAME encuentre el padre y los clones")
        guion = os.path.join(JUEGO, "mame", "volcar_programa.lua")
        rompath = "%s;%s" % (carpeta, os.path.dirname(os.path.normpath(carpeta)))
        for s in SETS:
            with self.subTest(set=s), tempfile.TemporaryDirectory() as tmp:
                entorno = dict(os.environ, SNOWBROS_SALIDA=os.path.join(tmp, "mame"), SNOWBROS_LECTURAS=LECTURAS)
                m = subprocess.run([mame, s, "-rompath", rompath, "-video", "none", "-sound", "none", "-seconds_to_run", "1",
                                    "-skip_gameinfo", "-autoboot_script", guion], cwd=tmp, env=entorno,
                                   capture_output=True, encoding="utf-8", errors="replace", timeout=120)
                self.assertEqual(m.returncode, 0, m.stdout + m.stderr)
                nuestra = os.path.join(tmp, "nuestra.rom")
                r = ejecutar(self.check, carpeta, "--set", s, "--volcar-rom", nuestra, "--leer", LECTURAS)
                self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
                with open(os.path.join(tmp, "mame.rom"), "rb") as a, open(nuestra, "rb") as b:
                    ma, nu = a.read(), b.read()
                self.assertEqual(len(ma), 0x40000, "MAME no volcó la ventana entera")
                self.assertTrue(ma == nu, "la ROM del 68000 difiere de la de MAME en el set %s" % s)
                with open(os.path.join(tmp, "mame.txt"), encoding="utf-8") as f:
                    lineas_mame = [x for x in f.read().splitlines() if x.startswith("leer ")]
                lineas = [x for x in r.stdout.splitlines() if x.startswith("leer ")]
                self.assertEqual(len(lineas), len(LECTURAS.split(",")))
                self.assertEqual(lineas, lineas_mame, "las lecturas sin dispositivo difieren en el set %s" % s)


def mame_y_carpeta(prueba):
    """(carpeta del padre, ejecutable de MAME, -rompath), o salta la prueba"""
    carpeta = roms()
    mame = os.environ.get("MAME_EXE")
    if not mame or not os.path.isfile(mame):
        prueba.skipTest("define MAME_EXE con la ruta de mame.exe (0.289)")
    if os.path.basename(os.path.normpath(carpeta)) != "snowbros":
        prueba.skipTest("la carpeta de ROMs tiene que llamarse snowbros (el padre) para que MAME encuentre el padre y los clones")
    return carpeta, mame, "%s;%s" % (carpeta, os.path.dirname(os.path.normpath(carpeta)))


def correr_mame(prueba, mame, rompath, s, guion, tmp, entorno, opciones=()):
    m = subprocess.run([mame, s, "-rompath", rompath, "-video", "none", "-sound", "none", "-nothrottle", "-skip_gameinfo",
                        "-seconds_to_run", "400", "-autoboot_script", os.path.join(JUEGO, "mame", guion), *opciones], cwd=tmp,
                       env=dict(os.environ, **entorno), capture_output=True, encoding="utf-8", errors="replace", timeout=600)
    prueba.assertEqual(m.returncode, 0, m.stdout + m.stderr)


class ArranqueConRoms(Programas):
    def test_cada_set_arranca_con_un_volcado_valido_y_determinista(self):
        carpeta = roms()
        for s in SETS:
            with self.subTest(set=s), tempfile.TemporaryDirectory() as tmp:
                a, b = os.path.join(tmp, "a.txt"), os.path.join(tmp, "b.txt")
                for ruta in (a, b):
                    r = ejecutar(self.corre, carpeta, "--set", s, "--frames", 800, "--dump-frames", ruta)
                    self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
                    self.assertIn("reinicios_watchdog=0", r.stdout)
                    self.assertNotIn("excepciones vector", r.stdout)
                    self.assertRegex(r.stdout, r"irq nivel 4 (\d+), nivel 3 \1, nivel 2 \1\b")
                v = subprocess.run([sys.executable, "-I", ORACULO, "validar", a], capture_output=True, encoding="utf-8",
                                   errors="replace")
                self.assertEqual(v.returncode, 0, v.stdout + v.stderr)
                with open(a, "rb") as fa, open(b, "rb") as fb:
                    self.assertEqual(fa.read(), fb.read(), "dos corridas iguales dan el mismo volcado (%s)" % s)

    def test_una_partida_larga_de_cada_set_no_reinicia_el_perro_guardian(self):
        carpeta = roms()
        for s in SETS:
            for dsw2 in ("FF", "BF"):           # los interruptores de fábrica y con invulnerabilidad
                with self.subTest(set=s, dsw2=dsw2):
                    r = ejecutar(self.corre, carpeta, "--set", s, "--frames", 12000, "--avanzar", "--jugadores", 2,
                                 "--dsw2", dsw2)
                    self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
                    self.assertIn("reinicios_watchdog=0", r.stdout)
                    self.assertNotIn("excepciones vector", r.stdout)


def audio_distinto(suyo, nuestro):
    """'' si el WAV de MAME (mono) y el nuestro (ese mono en los dos canales) son iguales muestra a muestra."""
    def leer(ruta):
        with wave.open(ruta, "rb") as w:
            return array.array("h", w.readframes(w.getnframes()))[::w.getnchannels()]
    a, b = leer(suyo), leer(nuestro)
    n = min(len(a), len(b))
    if abs(len(a) - len(b)) > 960:       # una mezcla: depende de en qué instante sale cada uno
        return "audio: MAME %d muestras, nosotros %d" % (len(a), len(b))
    if not any(a):
        return "audio: MAME grabó silencio"
    if a[:n] != b[:n]:
        i = next(i for i in range(n) if a[i] != b[i])
        return "audio distinto desde la muestra %d (%.3f s): MAME %d, nosotros %d" % (i, i / 48000, a[i], b[i])
    return ""


def comparar_todo(caso, ref, nuestro, cuadros):
    """Los dos volcados del oráculo, sin ninguna diferencia: regiones (incluida la RAM del Z80) y eventos (incluidas las
    escrituras del Z80 al YM3812)."""
    c = subprocess.run([sys.executable, "-I", ORACULO, "comparar", "--json", ref, nuestro], capture_output=True,
                       encoding="utf-8", errors="replace")
    caso.assertEqual(c.returncode, 0, c.stdout[-4000:] + c.stderr)
    j = json.loads(c.stdout)
    caso.assertEqual(j["errores"], [])
    caso.assertEqual({x["region"]: x["distintos"] for x in j["regiones"]},
                     {"ram": 0, "pal": 0, "spr": 0, "ram_sin_pila": 0, "zram": 0})
    caso.assertEqual(j["cuadros_comunes"], cuadros)
    for f in j["flujos"]:
        caso.assertEqual((f["distintos"], f["eventos_a"]), (0, f["eventos_b"]), f["flujo"])
    caso.assertGreater(sum(f["eventos_a"] for f in j["flujos"] if "audio" in f["flujo"]), 1000)


class ArranqueConMame(Programas):
    def test_el_volcado_y_el_audio_de_cada_set_son_los_de_mame(self):
        carpeta, mame, rompath = mame_y_carpeta(self)
        for s in SETS:
            cuadros = 6000 if s == "snowbros" else 600
            with self.subTest(set=s), tempfile.TemporaryDirectory() as tmp:
                ref, nuestro = os.path.join(tmp, "mame.txt"), os.path.join(tmp, "nuestro.txt")
                correr_mame(self, mame, rompath, s, "volcado_cuadros.lua", tmp, {"MAME_VOLCADO": ref, "MAME_IRQS": str(cuadros)},
                            ("-wavwrite", ref + ".wav"))
                r = ejecutar(self.corre, carpeta, "--set", s, "--frames", cuadros + 300, "--dump-frames", nuestro,
                             "--dump-samples", cuadros, "--wav", nuestro + ".wav")
                self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
                comparar_todo(self, ref, nuestro, cuadros)
                self.assertEqual(audio_distinto(ref + ".wav", nuestro + ".wav"), "")

    def test_una_partida_de_dos_jugadores_es_la_de_mame(self):
        carpeta, mame, rompath = mame_y_carpeta(self)
        with tempfile.TemporaryDirectory() as tmp:
            ref, nuestro = os.path.join(tmp, "mame.txt"), os.path.join(tmp, "nuestro.txt")
            correr_mame(self, mame, rompath, "snowbros", "volcado_cuadros.lua", tmp,
                        dict(PARTIDA, MAME_VOLCADO=ref, MAME_IRQS="6000"), ("-wavwrite", ref + ".wav"))
            r = ejecutar(self.corre, carpeta, "--frames", 6300, *PARTIDA_NUESTRA, "--dump-frames", nuestro,
                         "--dump-samples", 6000, "--wav", nuestro + ".wav")
            self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
            comparar_todo(self, ref, nuestro, 6000)
            self.assertEqual(audio_distinto(ref + ".wav", nuestro + ".wav"), "")

    def test_las_irq_y_el_watchdog_caen_en_los_ciclos_de_mame(self):
        carpeta, mame, rompath = mame_y_carpeta(self)
        with tempfile.TemporaryDirectory() as tmp:
            irq, wd = os.path.join(tmp, "mirq.txt"), os.path.join(tmp, "mwd.txt")
            correr_mame(self, mame, rompath, "snowbros", "medir_tiempos.lua", tmp,
                        {"MAME_IRQ": irq, "MAME_WD": wd, "MAME_FOTOGRAMAS": "1500"})
            nirq, nwd = os.path.join(tmp, "nirq.txt"), os.path.join(tmp, "nwd.txt")
            r = ejecutar(self.corre, carpeta, "--frames", 1500, "--medir-irq", nirq, "--medir-watchdog", nwd)
            self.assertEqual(r.returncode, 0, r.stdout + r.stderr)

            def leer(ruta):
                with open(ruta, encoding="ascii") as f:
                    return [x.split() for x in f.read().splitlines()]
            a, b = leer(irq), leer(nirq)
            self.assertGreater(len(a), 3000)
            self.assertEqual(len(a), len(b))
            # Mismo nivel y PC apilado; el ciclo, 6 más aquí: se anota al terminar de leer el vector y MAME al empezar
            self.assertEqual([(x[1], x[3], int(y[2]) - int(x[2])) for x, y in zip(a, b)], [(x[1], x[3], 6) for x in a])
            a, b = leer(wd), leer(nwd)
            self.assertGreater(len(a), 1000)
            self.assertEqual(len(a), len(b))
            # El toque, 4 más aquí (MAME da la hora al empezar el acceso); el PC de cada uno es el de su instrucción
            self.assertEqual({int(y[1]) - int(x[1]) for x, y in zip(a, b)}, {4})


class VideoConMame(Programas):
    """G4: las capturas de MAME (captura.lua) contra las de `snowbrosrun --png`, píxel a píxel."""

    def comparar_capturas(self, s, frames, cada, guion=None, opciones=(), entorno=None):
        carpeta, mame, rompath = mame_y_carpeta(self)
        with tempfile.TemporaryDirectory() as tmp:
            ref, nuestro = os.path.join(tmp, "mame"), os.path.join(tmp, "nuestro")
            os.makedirs(ref)
            os.makedirs(nuestro)
            if guion is None:
                guion = os.path.join(JUEGO, "mame", "captura.lua")
            m = subprocess.run([mame, s, "-rompath", rompath, "-video", "none", "-sound", "none", "-nothrottle",
                                "-skip_gameinfo", "-seconds_to_run", "400", "-snapshot_directory", ref,
                                "-autoboot_script", guion], cwd=tmp, capture_output=True, encoding="utf-8",
                               errors="replace", timeout=600,
                               env=dict(os.environ, MAME_CADA=str(cada), MAME_CUADROS=str(frames - 1), **(entorno or {})))
            self.assertEqual(m.returncode, 0, m.stdout + m.stderr)
            r = ejecutar(self.corre, carpeta, "--set", s, "--frames", frames, "--png", nuestro, "--cada", cada, *opciones)
            self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
            res = oraculo.imagenes(os.path.join(ref, s), nuestro, cada)
            self.assertEqual(len(res["capturas"]), frames // cada)
            self.assertTrue(res["iguales"], [(c["archivo"], c["distintos"]) for c in res["capturas"] if c["distintos"]][:8]
                            or res["errores"])

    def test_las_capturas_de_cada_set_son_las_de_mame(self):
        for s in SETS:
            with self.subTest(set=s):
                self.comparar_capturas(s, 3000, 100)

    def test_las_capturas_de_una_partida_de_dos_jugadores_son_las_de_mame(self):
        self.comparar_capturas("snowbros", 6000, 100, opciones=PARTIDA_NUESTRA, entorno=PARTIDA)

    def test_un_fotograma_tras_otro_es_el_de_mame(self):
        self.comparar_capturas("snowbros", 600, 1)

    def test_la_pantalla_volteada_es_la_de_mame(self):
        with tempfile.TemporaryDirectory() as tmp:
            guion = os.path.join(tmp, "volteada.lua")
            captura = os.path.join(JUEGO, "mame", "captura.lua").replace(os.sep, "/")
            with open(guion, "w", encoding="utf-8", newline="\n") as f:
                f.write("for _, c in pairs(manager.machine.ioport.ports[':DSW1'].fields) do\n"
                        "  if c.mask == 0x02 then c.user_value = 0 end\nend\ndofile([[%s]])\n" % captura)
            self.comparar_capturas("snowbros", 3000, 100, guion, ("--dsw1", "FC"))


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
            r = subprocess.run([sys.executable, "-I", sst, "--sst", carpeta, "--nucleo", os.path.join(RAIZ, "nucleos", "m68k"),
                                "--host", os.path.join(JUEGO, "src"), "--incluir", os.path.join(RAIZ, "nucleos", "z80"),
                                "--incluir", os.path.join(RAIZ, "nucleos", "ym3812"), "--incluir", os.path.join(RAIZ, "nucleos", "remuestreo"),
                                "--modo", modo, "--trabajo", tmp, "--json", salida,
                                "--cc", os.path.basename(cc)], capture_output=True, encoding="utf-8", errors="replace")
            self.assertIn(r.returncode, (0, 1), "%s%s" % (r.stdout, r.stderr))
            with open(salida, encoding="utf-8") as f:
                cuentas = json.load(f)
        total = sum(c["pruebas"] for c in cuentas.values())
        pasan = sum(c["pasan"] for c in cuentas.values())
        self.assertEqual((total, len(cuentas)), (1000058, 124))
        return pasan

    def test_el_interprete_con_la_placa_de_snowbros_pasa_todas(self):
        self.assertEqual(self.correr("interprete"), 1000058)


if __name__ == "__main__":
    unittest.main()
