"""Pruebas de G1 (CPU y ROM), G2 (arranque contra el oráculo) y G4 (vídeo) de X-Men.

    python -m unittest discover -s juegos/xmen/tests -p "test_*.py"

Siempre corren (hace falta un compilador de C: clang, gcc o cc; sin él, se saltan las de C): las comprobaciones en C de
`test_xmen.c` (armado de las regiones, lista de sets, errores del cargador, bus, E/S, EEPROM, 68000 sobre el bus, IRQ y perro
guardián), que la tabla de CRC-32 y SHA-1 del cargador es exactamente la de `ficha.md`, y los finales de línea. Con variables de
entorno, además:

  XMEN_ROMS  carpeta del set padre `xmen` (los clones, en subcarpetas con su nombre): comprueba los 11 sets con el cargador (143
             archivos), que los archivos dañados, truncados o ausentes se rechazan con su mensaje, que el 68000 corre
             3 000 000 de instrucciones desde el reset de cada set sin detenerse ni dar ninguna excepción, que cada set
             arranca con un volcado válido y determinista y que una partida larga no reinicia el perro guardián, y
             que cada set juega con todos sus jugadores (G6).
  MAME_EXE   (con XMEN_ROMS, y con la carpeta llamada `xmen`) ejecuta MAME 0.289 con `mame/volcar_programa.lua`: compara, set
             por set, la ventana de ROM del 68000 (1 MB) y unas lecturas sin dispositivo, y en el padre además las regiones del
             Z80, de gráficos y de muestras. También compara el volcado del oráculo de cada set (volcado_cuadros.lua) y los
             ciclos de las IRQ y del perro guardián (medir_tiempos.lua), y las imágenes (captura.lua contra `xmenrun --png`,
             píxel a píxel). MAME busca en XMEN_ROMS y en su carpeta de arriba, o en MAME_ROMPATH si se define.
  SST_M68K   carpeta con los *.json.gz de las SingleStepTests del 68000 (testroms/680x0/68000/v1 de retrorecomp): las corre
             contra el núcleo común con la cabecera de la placa de X-Men (`tools/inventario/m68k_sst.py --host`).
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
sys.path.insert(0, os.path.join(RAIZ, "tools", "oraculo"))
import comun  # noqa: E402
import oraculo  # noqa: E402

NUCLEOS = ("bus/bus.c", "m68k/m68k.c", "m68k_irq/m68k_irq.c", "er5911/eeprom_er5911.c", "k052109/k052109.c",
           "k053247/k053247.c", "k053251/k053251.c", "png/png.c", "sha1/sha1.c", "crc32/crc32.c", "ym2151/opm.c", "ym2151/opm_temporizadores.c",
           "z80/z80.c", "k054321/k321.c", "k054539/k539.c", "remuestreo/lofi.c", "estado/estado.c")
FUENTES = [os.path.join(JUEGO, "src", n) for n in ("xmen_load.c", "xmen_bus.c", "xmen_placa.c", "xmen_oraculo.c",
                                                   "xmen_video.c", "xmen_sonido.c", "xmen_estado.c")] + [
    os.path.join(RAIZ, "nucleos", *n.split("/")) for n in NUCLEOS]
INCLUIR = [os.path.join(JUEGO, "src")] + [os.path.join(RAIZ, "nucleos", n.split("/")[0]) for n in NUCLEOS]
ORACULO = os.path.join(RAIZ, "tools", "oraculo", "oraculo.py")
SETS = ("xmen", "xmen2pa", "xmen2pe", "xmen2pj", "xmen2pu", "xmena", "xmenaa", "xmenj", "xmenja", "xmenu", "xmenua")
# Direcciones sin dispositivo (o de solo escritura) que se leen en MAME y en xmencheck (medidas: MAME devuelve 0 en todas)
LECTURAS = ("040000,07fffe,105000,108000,108020,108040,10a006,10a008,10c000,114000,180000,18bffe,198000,200000,400000,800000,"
            "fffffe")


def compilador():
    return shutil.which("clang") or shutil.which("gcc") or shutil.which("cc")


def compilar(cc, salida, principal):
    cmd = [cc, "-std=c99", "-Wall", "-Wextra", "-O2", "-D_CRT_SECURE_NO_WARNINGS"]
    for d in INCLUIR:
        cmd += ["-I", d]
    cmd += ["-o", salida, principal] + FUENTES + ([] if os.name == "nt" else ["-lm"])
    c = subprocess.run(cmd, capture_output=True, encoding="utf-8", errors="replace")
    if c.returncode != 0:
        raise AssertionError(c.stderr)
    if "clang" in os.path.basename(cc) and c.stderr.strip():
        raise AssertionError("avisos con clang -Wall -Wextra:\n" + c.stderr)


def ejecutar(exe, *args, **kw):
    return subprocess.run([exe] + [str(a) for a in args], capture_output=True, encoding="utf-8", errors="replace", **kw)


class Programas(unittest.TestCase):
    """Compila las pruebas en C y las herramientas xmencheck y xmenrun una vez."""

    @classmethod
    def setUpClass(cls):
        cls.cc = compilador()
        if not cls.cc:
            raise unittest.SkipTest("sin compilador de C")
        cls.dir = tempfile.TemporaryDirectory()
        ext = ".exe" if os.name == "nt" else ""
        cls.prueba = os.path.join(cls.dir.name, "test_xmen" + ext)
        cls.check = os.path.join(cls.dir.name, "xmencheck" + ext)
        cls.corre = os.path.join(cls.dir.name, "xmenrun" + ext)
        compilar(cls.cc, cls.prueba, os.path.join(AQUI, "test_xmen.c"))
        compilar(cls.cc, cls.check, os.path.join(JUEGO, "tools", "xmencheck.c"))
        compilar(cls.cc, cls.corre, os.path.join(JUEGO, "tools", "xmenrun.c"))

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
        self.assertEqual(ejecutar(self.check, ".", "--todos", "--set", "xmen").returncode, 2)
        self.assertEqual(ejecutar(self.check, ".", "--no-existe").returncode, 2)
        self.assertEqual(ejecutar(self.corre).returncode, 2)
        self.assertEqual(ejecutar(self.corre, ".", "--no-existe").returncode, 2)
        self.assertEqual(ejecutar(self.corre, ".", "--frames", "0").returncode, 2)

    def test_sin_roms_falla_con_su_mensaje(self):
        r = ejecutar(self.check, os.path.join(self.dir.name, "no_existe"))
        self.assertEqual(r.returncode, 1)
        self.assertIn("FALLA: no se pudo abrir", r.stdout)
        r = ejecutar(self.corre, os.path.join(self.dir.name, "no_existe"))
        self.assertEqual(r.returncode, 1)
        self.assertIn("no se pudo abrir", r.stderr)


class Driver(unittest.TestCase):
    """G7: driver.c (la ventana común) sin ventana. La prueba con ROM guarda, sigue, carga y compara."""

    def test_el_driver_guarda_y_carga_el_estado(self):
        cc = compilador()
        if not cc:
            self.skipTest("sin compilador de C")
        with tempfile.TemporaryDirectory() as tmp:
            exe = os.path.join(tmp, "test_driver" + (".exe" if os.name == "nt" else ""))
            cmd = [cc, "-std=c99", "-Wall", "-Wextra", "-O2", "-D_CRT_SECURE_NO_WARNINGS", "-I", os.path.join(RAIZ, "frontal")]
            for d in INCLUIR:
                cmd += ["-I", d]
            cmd += ["-o", exe, os.path.join(AQUI, "test_driver.c"), os.path.join(JUEGO, "driver.c")] + FUENTES
            cmd += [] if os.name == "nt" else ["-lm"]
            c = subprocess.run(cmd, capture_output=True, encoding="utf-8", errors="replace")
            self.assertEqual((c.returncode, c.stderr.strip() if "clang" in os.path.basename(cc) else ""), (0, ""), c.stderr)
            r = ejecutar(exe)
            self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
            carpeta = os.environ.get("XMEN_ROMS")
            if carpeta:
                r = ejecutar(exe, carpeta)
                self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
                self.assertIn(" 0 fallos", r.stdout)


def tabla_c():
    """({set: [(nombre, tam, crc, sha1)]}, [comunes]) leídos del código fuente del cargador"""
    with open(os.path.join(JUEGO, "src", "xmen_load.c"), encoding="utf-8") as f:
        texto = f.read()
    fila = re.compile(r'\{ "([^"]+)", 0x([0-9a-f]+), 0x([0-9a-f]{8})u, "([0-9a-f]{40})" \}')
    sets = {}
    cuerpo = texto.split("static const SetRom sets[", 1)[1].split("\n};", 1)[0]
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
            todos = sorted((r.nombre, r.tam, r.crc, r.sha1) for r in roms)
            self.assertEqual(sorted(self.sets_c[nombre] + self.comunes_c), todos,
                             "el cargador y la ficha difieren en el set %s" % nombre)

    def test_son_13_archivos_por_set_y_143_en_total(self):
        self.assertEqual(len(self.comunes_c), 10)
        self.assertEqual(sum(len(v) + len(self.comunes_c) for v in self.sets_c.values()), 143)


class Archivos(unittest.TestCase):
    def test_finales_de_linea_lf_y_nada_prohibido(self):
        textos = {".c", ".h", ".py", ".lua", ".md", ".json"}
        for raiz, _, nombres in os.walk(JUEGO):
            if "__pycache__" in raiz:
                continue
            for n in nombres:
                if n != "CMakeLists.txt":
                    self.assertIn(os.path.splitext(n)[1], textos, "archivo que no es de texto en juegos/xmen: %s" % n)
                with open(os.path.join(raiz, n), "rb") as f:
                    self.assertNotIn(b"\r", f.read(), os.path.join(raiz, n))


def roms():
    carpeta = os.environ.get("XMEN_ROMS")
    if not carpeta or not os.path.isdir(carpeta):
        raise unittest.SkipTest("define XMEN_ROMS con la carpeta del set xmen (los clones, en subcarpetas)")
    return carpeta


class ConRoms(Programas):
    def test_los_11_sets_coinciden_y_el_68000_arranca(self):
        carpeta = roms()
        r = ejecutar(self.check, carpeta, "--todos", "--instrucciones", 3000000)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertIn("11 de 11 sets coinciden", r.stdout)
        self.assertEqual(r.stdout.count("13 archivos verificados (tamaño, CRC-32 y SHA-1)"), 11)
        for s in SETS:
            self.assertIn("%s: reset SSP=114000 PC=000800 ciclos=40" % s, r.stdout)
            self.assertRegex(r.stdout, r"%s: 3000000 instrucciones: .* detenido=0 " % s)
        self.assertNotIn("excepciones vector", r.stdout, "el 68000 no tiene que dar ninguna excepción en el arranque")

    def copiar(self):
        carpeta = roms()
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        destino = os.path.join(tmp.name, "xmen")
        shutil.copytree(carpeta, destino)
        return destino

    def test_un_archivo_danado_se_rechaza(self):
        d = self.copiar()
        ruta = os.path.join(d, "065-eba04.10d")
        with open(ruta, "r+b") as f:
            f.seek(1234)
            b = f.read(1)
            f.seek(1234)
            f.write(bytes([b[0] ^ 0x01]))
        r = ejecutar(self.check, d, "--set", "xmen")
        self.assertEqual(r.returncode, 1)
        self.assertRegex(r.stdout, r"xmen: FALLA: 065-eba04\.10d: CRC-32 [0-9a-f]{8}, se esperaba 3588c5ec")

    def test_un_archivo_truncado_o_con_sobrante_se_rechaza(self):
        d = self.copiar()
        ruta = os.path.join(d, "065-a01.6f")
        with open(ruta, "r+b") as f:
            f.truncate(0x10000)
        r = ejecutar(self.check, d, "--set", "xmen")
        self.assertEqual(r.returncode, 1)
        self.assertIn("FALLA: 065-a01.6f: tamaño 65536, se esperaba 131072", r.stdout)
        with open(ruta, "r+b") as f:
            f.truncate(0x20001)            # un byte de más
        r = ejecutar(self.check, d, "--set", "xmen")
        self.assertEqual(r.returncode, 1)
        self.assertIn("FALLA: 065-a01.6f: tamaño 131073, se esperaba 131072", r.stdout)

    def test_un_archivo_ausente_se_rechaza_y_los_clones_buscan_en_su_carpeta(self):
        d = self.copiar()
        os.remove(os.path.join(d, "065-a06.1f"))
        r = ejecutar(self.check, d, "--set", "xmenj")
        self.assertEqual(r.returncode, 1)
        self.assertIn("FALLA: no se pudo abrir", r.stdout)
        self.assertIn("065-a06.1f", r.stdout)
        d = self.copiar()
        ruta = os.path.join(d, "xmenj", "065-jba04.10d")
        with open(ruta, "r+b") as f:
            f.write(b"\xff")
        r = ejecutar(self.check, d, "--set", "xmenj")
        self.assertEqual(r.returncode, 1)
        self.assertIn("065-jba04.10d: CRC-32", r.stdout)
        # y el clon de al lado no se ve afectado
        r = ejecutar(self.check, d, "--set", "xmena")
        self.assertEqual(r.returncode, 0, r.stdout)


class ConMame(Programas):
    def test_la_rom_las_regiones_y_las_lecturas_son_las_de_mame(self):
        carpeta = roms()
        mame = os.environ.get("MAME_EXE")
        if not mame or not os.path.isfile(mame):
            self.skipTest("define MAME_EXE con la ruta de mame.exe (0.289)")
        if os.path.basename(os.path.normpath(carpeta)) != "xmen":
            self.skipTest("la carpeta de ROMs tiene que llamarse xmen (el padre) para que MAME encuentre el padre y los clones")
        guion = os.path.join(JUEGO, "mame", "volcar_programa.lua")
        rompath = os.environ.get("MAME_ROMPATH") or "%s;%s" % (carpeta, os.path.dirname(os.path.normpath(carpeta)))
        for s in SETS:
            con_regiones = s == "xmen"
            with self.subTest(set=s), tempfile.TemporaryDirectory() as tmp:
                entorno = dict(os.environ, XMEN_SALIDA=os.path.join(tmp, "mame"), XMEN_LECTURAS=LECTURAS,
                               XMEN_REGIONES="1" if con_regiones else "0")
                m = subprocess.run([mame, s, "-rompath", rompath, "-video", "none", "-sound", "none", "-seconds_to_run", "1",
                                    "-skip_gameinfo", "-autoboot_delay", "0", "-autoboot_script", guion], cwd=tmp, env=entorno,
                                   capture_output=True, encoding="utf-8", errors="replace", timeout=180)
                self.assertEqual(m.returncode, 0, m.stdout + m.stderr)
                nuestra = os.path.join(tmp, "nuestra")
                extra = ["--volcar-regiones", nuestra] if con_regiones else []
                r = ejecutar(self.check, carpeta, "--set", s, "--volcar-rom", nuestra + ".rom", "--leer", LECTURAS, *extra)
                self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
                exts = [".rom"] + ([".zrom", ".tiles", ".sprites", ".pcm"] if con_regiones else [])
                for ext in exts:
                    with open(os.path.join(tmp, "mame" + ext), "rb") as a, open(nuestra + ext, "rb") as b:
                        ma, nu = a.read(), b.read()
                    self.assertTrue(ma == nu, "la región %s difiere de la de MAME en el set %s (%d y %d bytes)" %
                                    (ext, s, len(ma), len(nu)))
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
    if os.path.basename(os.path.normpath(carpeta)) != "xmen":
        prueba.skipTest("la carpeta de ROMs tiene que llamarse xmen (el padre) para que MAME encuentre el padre y los clones")
    rompath = os.environ.get("MAME_ROMPATH") or "%s;%s" % (carpeta, os.path.dirname(os.path.normpath(carpeta)))
    return carpeta, mame, rompath


def correr_mame(prueba, mame, rompath, s, guion, tmp, entorno, extra=()):
    """MAME con un guion, en una carpeta vacía: la EEPROM sale de la imagen de fábrica del set"""
    m = subprocess.run([mame, s, "-rompath", rompath, "-noreadconfig", "-video", "none", "-sound", "none", "-nothrottle",
                        "-skip_gameinfo", "-autoboot_delay", "0", "-seconds_to_run", "600", "-autoboot_script",
                        os.path.join(JUEGO, "mame", guion), *extra], cwd=tmp, env=dict(os.environ, **entorno),
                       capture_output=True, encoding="utf-8", errors="replace", timeout=900)
    prueba.assertEqual(m.returncode, 0, m.stdout + m.stderr)


def sin_el_ultimo_cuadro_del_z80(ruta, cuadros):
    """MAME cierra su volcado al entrar el 68000 en la última IRQ, antes de que el Z80 corra esa rebanada: las escrituras del
    Z80 del último cuadro no se comparan"""
    copia = ruta + ".z80"
    marca = "W %d audio " % cuadros
    with open(ruta, encoding="utf-8") as f, open(copia, "w", encoding="utf-8", newline="\n") as g:
        g.writelines(x for x in f if not x.startswith(marca))
    return copia


def comparar_todo(prueba, ref, nuestro, cuadros):
    """Los dos volcados del oráculo sin ninguna diferencia: memorias (incluida la RAM del Z80) y lo que observan el 68000 y el
    Z80 (las escrituras al K054539, al YM2151, al latch y al banco)"""
    c = subprocess.run([sys.executable, "-I", ORACULO, "comparar", "--json", sin_el_ultimo_cuadro_del_z80(ref, cuadros),
                        sin_el_ultimo_cuadro_del_z80(nuestro, cuadros)], capture_output=True, encoding="utf-8",
                       errors="replace")
    prueba.assertIn(c.returncode, (0, 1), c.stdout[-4000:] + c.stderr)
    j = json.loads(c.stdout)
    prueba.assertEqual(j["errores"], [])
    prueba.assertEqual({x["region"]: x["distintos"] for x in j["regiones"]},
                       {"ram": 0, "ram2": 0, "pal": 0, "zram": 0, "ram_sin_pila": 0})
    prueba.assertEqual(j["cuadros_comunes"], cuadros)
    for f in j["flujos"]:
        prueba.assertEqual((f["distintos"], f["eventos_a"]), (0, f["eventos_b"]), f["flujo"])
    prueba.assertGreater(sum(f["eventos_a"] for f in j["flujos"] if " audio " not in f["flujo"]), 2000)
    prueba.assertGreater(sum(f["eventos_a"] for f in j["flujos"] if " audio " in f["flujo"]), 2000)


def audio_distinto(suyo, nuestro):
    """'' si nuestro WAV es el de MAME muestra a muestra; si no, por qué. MAME 0.289 pierde parte de una mezcla cuando el juego
    reprograma el volumen del K054321, antes del primer sonido (medido: grabando hasta 15,13 s el WAV mide exacto y hasta
    15,141 s le faltan 388 muestras), así que se alinean por la primera muestra que suena"""
    def leer(ruta):
        with wave.open(ruta, "rb") as w:
            if (w.getnchannels(), w.getsampwidth(), w.getframerate()) != (2, 2, 48000):
                raise AssertionError("%s no es un WAV estéreo de 16 bits a 48000 Hz" % ruta)
            return array.array("h", w.readframes(w.getnframes()))
    a, b = leer(suyo), leer(nuestro)
    pa = next((i // 2 for i, v in enumerate(a) if v), None)
    pb = next((i // 2 for i, v in enumerate(b) if v), None)
    if pa is None:
        return "audio: MAME grabó silencio"
    if pb is None or not 0 <= pb - pa < 960:            # menos de una mezcla
        return "audio: el primer sonido de MAME está en la muestra %s y el nuestro en %s" % (pa, pb)
    resto_a, resto_b = a[2 * pa:], b[2 * pb:2 * pb + len(a) - 2 * pa]
    if len(resto_b) != len(resto_a):
        return "audio: MAME tiene %d muestras desde el primer sonido y nosotros %d" % (len(resto_a) // 2, len(resto_b) // 2)
    if resto_a != resto_b:
        i = next(i for i in range(len(resto_a)) if resto_a[i] != resto_b[i])
        return "audio distinto desde la muestra %d de MAME (%.3f s): MAME %d, nosotros %d" % (
            pa + i // 2, (pa + i // 2) / 48000, resto_a[i], resto_b[i])
    return ""


class ArranqueConRoms(Programas):
    def test_cada_set_arranca_con_un_volcado_valido_y_determinista(self):
        carpeta = roms()
        for s in SETS:
            with self.subTest(set=s), tempfile.TemporaryDirectory() as tmp:
                a, b = os.path.join(tmp, "a.txt"), os.path.join(tmp, "b.txt")
                for ruta in (a, b):
                    r = ejecutar(self.corre, carpeta, "--set", s, "--frames", 1500, "--dump-frames", ruta)
                    self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
                    self.assertIn("reinicios del perro guardián: 0;", r.stdout)
                    self.assertNotIn("excepciones del vector", r.stdout)
                    self.assertRegex(r.stdout, r"IRQ: nivel 3 (\d{3}), nivel 5 \1;")
                v = subprocess.run([sys.executable, "-I", ORACULO, "validar", a], capture_output=True, encoding="utf-8",
                                   errors="replace")
                self.assertEqual(v.returncode, 0, v.stdout + v.stderr)
                with open(a, "rb") as fa, open(b, "rb") as fb:
                    self.assertEqual(fa.read(), fb.read(), "dos corridas iguales dan el mismo volcado (%s)" % s)

    def test_una_partida_larga_no_reinicia_el_perro_guardian(self):
        r = ejecutar(self.corre, roms(), "--frames", 12000)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertIn("reinicios del perro guardián: 0;", r.stdout)
        self.assertNotIn("excepciones del vector", r.stdout)

    def test_cada_set_juega_con_todos_sus_jugadores_sin_reinicios(self):
        """G6: cada set arranca con su EEPROM de fábrica y la partida automática corre con todos sus jugadores"""
        carpeta = roms()
        for s in SETS:
            with self.subTest(set=s):
                jugadores = 2 if s.startswith("xmen2p") else 4
                r = ejecutar(self.corre, carpeta, "--set", s, "--frames", 12000, "--avanzar", "--jugadores", jugadores)
                self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
                self.assertIn("reinicios del perro guardián: 0;", r.stdout)
                self.assertNotIn("excepciones del vector", r.stdout)
                self.assertRegex(r.stdout, r"IRQ: nivel 3 (\d{5}), nivel 5 \1;")


class ArranqueConMame(Programas):
    def comparar_volcado(self, s, cuadros, avanzar=False, jugadores=1):
        """G3, G5 y G6: el volcado y el audio de una corrida son los de MAME"""
        carpeta, mame, rompath = mame_y_carpeta(self)
        with tempfile.TemporaryDirectory() as tmp:
            ref, nuestro = os.path.join(tmp, "mame.txt"), os.path.join(tmp, "nuestro.txt")
            suyo, mio = os.path.join(tmp, "mame.wav"), os.path.join(tmp, "nuestro.wav")
            entorno = {"MAME_VOLCADO": ref, "MAME_IRQS": str(cuadros)}
            if avanzar:
                entorno.update(MAME_ENTRADA="avanzar", MAME_JUGADORES=str(jugadores))
            correr_mame(self, mame, rompath, s, "volcado_cuadros.lua", tmp, entorno, ["-wavwrite", suyo])
            # el arranque dura hasta el fotograma 896; a partir de ahí, una entrada a la IRQ por fotograma
            r = ejecutar(self.corre, carpeta, "--set", s, "--frames", cuadros + 1200, "--dump-frames", nuestro,
                         "--dump-samples", cuadros, "--wav", mio,
                         *(["--avanzar", "--jugadores", jugadores] if avanzar else []), timeout=900)
            self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
            comparar_todo(self, ref, nuestro, cuadros)
            self.assertEqual(audio_distinto(suyo, mio), "")

    def test_el_volcado_del_padre_es_el_de_mame(self):
        self.comparar_volcado("xmen", 3000)

    def test_una_partida_avanzando_es_la_de_mame(self):
        self.comparar_volcado("xmen", 6000, avanzar=True)

    def test_una_partida_de_cuatro_es_la_de_mame(self):
        self.comparar_volcado("xmen", 6000, avanzar=True, jugadores=4)

    def test_el_volcado_de_cada_clon_es_el_de_mame(self):
        for s in SETS[1:]:
            with self.subTest(set=s):
                self.comparar_volcado(s, 600)

    def test_las_irq_y_el_watchdog_caen_en_los_ciclos_de_mame(self):
        carpeta, mame, rompath = mame_y_carpeta(self)
        with tempfile.TemporaryDirectory() as tmp:
            irq, wd = os.path.join(tmp, "mirq.txt"), os.path.join(tmp, "mwd.txt")
            correr_mame(self, mame, rompath, "xmen", "medir_tiempos.lua", tmp,
                        {"MAME_IRQ": irq, "MAME_WD": wd, "MAME_FOTOGRAMAS": "3000"})
            nirq, nwd = os.path.join(tmp, "nirq.txt"), os.path.join(tmp, "nwd.txt")
            r = ejecutar(self.corre, carpeta, "--frames", 3000, "--medir-irq", nirq, "--medir-watchdog", nwd)
            self.assertEqual(r.returncode, 0, r.stdout + r.stderr)

            def leer(ruta):
                with open(ruta, encoding="ascii") as f:
                    return [x.split() for x in f.read().splitlines()]
            a, b = leer(irq), leer(nirq)
            self.assertGreater(len(a), 4000)
            self.assertEqual(len(a), len(b))
            # Mismo nivel y PC apilada; el ciclo, 6 más aquí: se anota al terminar de leer el vector y MAME al empezar
            self.assertEqual([(x[1], x[3], int(y[2]) - int(x[2])) for x, y in zip(a, b)], [(x[1], x[3], 6) for x in a])
            a, b = leer(wd), leer(nwd)
            self.assertGreater(len(a), 2000)
            self.assertEqual(len(a), len(b))
            # El toque: 4 más aquí (MAME da la hora al empezar el acceso). Con CLR.B el núcleo común escribe 4 ciclos antes
            # dentro de la instrucción (la duración es la misma), así que ahí la diferencia es 0
            difs = [int(y[1]) - int(x[1]) for x, y in zip(a, b)]
            self.assertLessEqual(set(difs), {0, 4})
            self.assertGreater(difs.count(4), len(difs) * 9 // 10)


class VideoConMame(Programas):
    """G4: las capturas de MAME (captura.lua) contra las de `xmenrun --png`, píxel a píxel."""

    def comparar_capturas(self, s, frames, cada, prueba=False):
        carpeta, mame, rompath = mame_y_carpeta(self)
        with tempfile.TemporaryDirectory() as tmp:
            ref, nuestro = os.path.join(tmp, "mame"), os.path.join(tmp, "nuestro")
            os.makedirs(ref)
            os.makedirs(nuestro)
            correr_mame(self, mame, rompath, s, "captura.lua", tmp,
                        {"MAME_CADA": str(cada), "MAME_CUADROS": str(frames - 1), "MAME_DESDE": "0",
                         "MAME_PRUEBA": "1" if prueba else "0"})
            ref = os.path.join(tmp, "snap", s)
            r = ejecutar(self.corre, carpeta, "--set", s, "--frames", frames, "--png", nuestro, "--cada", cada,
                         *(["--prueba"] if prueba else []))
            self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
            res = oraculo.imagenes(ref, nuestro, cada)
            self.assertEqual(len(res["capturas"]), frames // cada)
            self.assertTrue(res["iguales"], [(c["archivo"], c["distintos"]) for c in res["capturas"] if c["distintos"]][:8]
                            or res["errores"])

    def test_una_partida_larga_es_la_de_mame(self):
        self.comparar_capturas("xmen", 12000, 150)

    def test_un_fotograma_tras_otro_es_el_de_mame(self):
        self.comparar_capturas("xmen", 600, 1)

    def test_el_modo_de_prueba_es_el_de_mame(self):
        self.comparar_capturas("xmen", 4000, 50, prueba=True)       # graba las 128 celdas de la EEPROM

    def test_las_capturas_de_cada_clon_son_las_de_mame(self):
        for s in SETS[1:]:
            with self.subTest(set=s):
                self.comparar_capturas(s, 3000, 100)


class SingleStepTests(unittest.TestCase):
    def correr(self, modo):
        carpeta = os.environ.get("SST_M68K")
        if not carpeta or not os.path.isdir(carpeta):
            self.skipTest("define SST_M68K con la carpeta testroms/680x0/68000/v1 de las SingleStepTests")
        cc = compilador()
        if not cc:
            self.skipTest("sin compilador de C")
        sst = os.path.join(RAIZ, "tools", "inventario", "m68k_sst.py")
        # la cabecera de la placa pide las de los chips
        cabeceras = [x for d in INCLUIR[1:] for x in ("--incluir", d)]
        with tempfile.TemporaryDirectory() as tmp:
            salida = os.path.join(tmp, "cuentas.json")
            r = subprocess.run([sys.executable, "-I", sst, "--sst", carpeta, "--nucleo", os.path.join(RAIZ, "nucleos", "m68k"),
                                "--host", os.path.join(JUEGO, "src"), *cabeceras, "--modo", modo, "--trabajo", tmp,
                                "--json", salida,
                                "--cc", os.path.basename(cc)], capture_output=True, encoding="utf-8", errors="replace")
            self.assertIn(r.returncode, (0, 1), "%s%s" % (r.stdout, r.stderr))
            with open(salida, encoding="utf-8") as f:
                cuentas = json.load(f)
        total = sum(c["pruebas"] for c in cuentas.values())
        pasan = sum(c["pasan"] for c in cuentas.values())
        self.assertEqual((total, len(cuentas)), (1000058, 124))
        return pasan

    def test_el_interprete_con_la_placa_de_xmen_pasa_todas(self):
        self.assertEqual(self.correr("interprete"), 1000058)


if __name__ == "__main__":
    unittest.main()
