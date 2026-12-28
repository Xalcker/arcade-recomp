"""Pruebas de G1 (CPU y ROM), G2 (arranque), G4 (vídeo) y G5 (sonido) de la placa CPS1, con todos los juegos que la usan.

    python -m unittest discover -s placas/cps1/tests -p "test_*.py"

Siempre corren (hace falta clang, gcc o cc; sin compilador se saltan): las comprobaciones en C de `test_cps1.c` (cargador
con un juego inventado, bus, 68000, E/S, IRQ, volcado, sonido y dibujo), que los perfiles de cada juego son los sets de su ficha (la
tabla de sets se comprueba en placas/comun/tests) y que la placa no nombra a ninguno. Con variables de entorno, además:

  CPS1_ROMS      carpeta que contiene la de cada juego: sf2/, sf2ce/... (cada una con sus clones en subcarpetas): carga y
                 comprueba todos los sets y corre 200 000 instrucciones desde el reset de cada uno.
  MAME_GUARDADO  (con MAME_EXE) dónde queda lo que deja MAME, para no repetirlo (placas/comun/tests/mame_guardado.py)
  MAME_EXE       (con CPS1_ROMS) compara, set por set, con MAME 0.289: las regiones del cargador
                 (`mame/volcar_regiones.lua`), qué direcciones son RAM, unas lecturas de direcciones sin dispositivo, lo que
                 contesta la E/S (`mame/perfil_es.lua`), el volcado por cuadro del arranque (`mame/volcado_cuadros.lua`, con la RAM
                 del Z80 y sus escrituras a los chips) y las capturas de pantalla (`mame/captura.lua`) con el audio. Tarda: unos minutos por cada comparación de todos los sets.
  CPS1_CUADROS   cuadros que compara el volcado (600)
  CPS1_CUADROS_VIDEO  fotogramas que recorren las capturas, una cada 100, y el audio (3000)
  MAME_ROMPATH   el -rompath de MAME, si no le bastan las carpetas de CPS1_ROMS (por ejemplo, un set «merged»).
  SST_M68K       carpeta con las SingleStepTests del 68000: las corre contra el núcleo con la cabecera de esta placa.
  CPS1_JUEGOS    solo estos juegos, separados por espacios. Es para dar uno de alta (tools/alta/auto.py); no cierra un cambio en la placa.

Un juego entra en las de cada compuerta cuando la empieza: mientras su ESTADO.md la dé por pendiente, no se prueba.
"""
import array
import concurrent.futures
import os
import re
import shutil
import subprocess
import sys
import tempfile
import unittest
import wave

AQUI = os.path.dirname(os.path.abspath(__file__))
PLACA = os.path.dirname(AQUI)
RAIZ = os.path.dirname(os.path.dirname(PLACA))
sys.path.insert(0, os.path.join(RAIZ, "tools", "alta"))
sys.path.insert(0, os.path.join(RAIZ, "tools", "oraculo"))
sys.path.insert(0, os.path.join(RAIZ, "placas", "comun", "tests"))
import chasis  # noqa: E402
import comun  # noqa: E402
import mame_guardado  # noqa: E402
import oraculo  # noqa: E402
NUCLEOS = os.path.join(RAIZ, "nucleos")
SOLO = os.environ.get("CPS1_JUEGOS", "").split()
JUEGOS = [j for j in chasis.juegos_de("cps1") if not SOLO or j in SOLO]
LUA = os.path.join(PLACA, "mame", "volcar_regiones.lua")
# Las que deja, con cada placa de sonido
REGIONES_DE_MAME = (["audiocpu", "gfx", "maincpu", "oki"], ["audiocpu", "codigo", "dsp", "gfx", "maincpu", "qsound"])
# Direcciones sin dispositivo ni efectos, fuera de la E/S
LECTURAS = "400000,7ffffe,800200,8ffffe,930000,a00000,f00000,fefffe"
# Lo que el 68000 lee en la ventana de ROM y no es la ROM: chips de protección de cuatro hackeos (medido en MAME 0.289;
# {dirección del byte: valor}). La placa los pone al encender (cps1_es_proteger), no al cargar: `check` no los muestra.
PROTECCION = {
    "sf2bhh": {0x201201: 0x02, 0x281201: 0x40},
    "sf2dongb": {0x180000: 0x02, 0x180001: 0x10, 0x1F7040: 0x02, 0x1F7041: 0x10},
    "sf2rb": {0x201201: 0x02, 0x281201: 0x40},
    "sf2rb2": {0x281201: 0x40},
}
# A sf2stt le falta por volcar la primera mitad del programa (los vectores incluidos): no arranca, tampoco en MAME
NO_ARRANCA = ("sf2stt",)
# A sf2amf le faltan dos chips del programa (0x100000-0x17FFFF). MAME pone ahí bytes suyos y el juego los copia a la RAM de
# vídeo; aquí hay ceros, así que sus volcados no se pueden comparar. Con esos mismos bytes puestos a mano, los 1200 primeros
# cuadros salieron iguales, y con sonido, los 3000 primeros fotogramas y su audio entero (medido el 2026-12-22)
RELLENO_DE_MAME = ("sf2amf",)


def sin_volcado(juego, s):
    """{región: [(desde, hasta, paso)]} de las ROM de ese set que MAME no tiene: ahí MAME rellena al azar y aquí hay ceros."""
    with open(os.path.join(RAIZ, "juegos", juego, "ficha.md"), encoding="utf-8") as f:
        _, _, sets, _ = comun.parsear_ficha(f.read())
    res = {}
    for r in sets[s][1]:
        if r.estado == "nodump" and r.region in ("maincpu", "gfx", "audiocpu", "oki", "qsound"):
            paso = 2 if r.region == "maincpu" else 1
            desde = int(r.offset or "0", 16)
            res.setdefault(r.region, []).append((desde, desde + paso * r.tam, paso))
    return res

FUENTES = [os.path.join(PLACA, "src", n + ".c")
           for n in ("cps1_bus", "cps1_es", "cps1_estado", "cps1_load", "cps1_maquina", "cps1_oraculo", "cps1_placa", "cps1_qsound",
                     "cps1_sonido", "cps1_video")]
FUENTES += [os.path.join(NUCLEOS, *n.split("/")) for n in (
    "bus/bus.c", "er5911/eeprom_er5911.c", "kabuki/kabuki.c", "m68k/m68k.c", "m68k/m68k_dis.c", "m68k_irq/m68k_irq.c", "okim6295/okim6295.c",
    "qsound/qsound.c", "remuestreo/lofi.c", "ym2151/opm.c", "ym2151/opm_temporizadores.c", "z80/z80.c")] + chasis.FUENTES
INCLUIR = [os.path.join(PLACA, "src")] + chasis.INCLUIR + [os.path.join(NUCLEOS, n) for n in (
    "bus", "er5911", "kabuki", "m68k", "m68k_irq", "m68k_placa", "okim6295", "qsound", "remuestreo", "ym2151", "z80", "z80_placa")]
# Los programas de un juego, sin lo que pone el juego (del_juego) ni lo de FUENTES
CPS1CHECK = [os.path.join(PLACA, "tools", "cps1check.c")]
CPS1RUN = [os.path.join(PLACA, "tools", "cps1run.c"), chasis.RUN]


def sin_girar(juego):
    """Lo que hay que decirle a MAME para que las capturas de un juego con el monitor de pie salgan como las dibuja la placa."""
    with open(os.path.join(RAIZ, "juegos", juego, "ficha.md"), encoding="utf-8") as f:
        giro = re.search(r"^- Pantalla .* rotación (\d+),", f.read(), re.MULTILINE)
    return ("-norotate",) if giro and giro.group(1) != "0" else ()


def con_eeprom(juego):
    """¿Lleva la EEPROM de la placa QSound?"""
    with open(os.path.join(RAIZ, "juegos", juego, "ficha.md"), encoding="utf-8") as f:
        return "`93c46_8`" in comun.parsear_ficha(f.read())[1].get("Almacenamiento", "")


def juegos_en(n):
    """Los juegos que ya empezaron la compuerta n, de los que se prueban."""
    return [j for j in chasis.juegos_en("cps1", n) if j in JUEGOS]


def del_juego(juego):
    """Lo que cada juego pone en sus programas: la tabla de sets y los perfiles."""
    return [os.path.join(RAIZ, "juegos", juego, "src", juego + n) for n in ("_sets.c", "_juego.c")]


def medido(juego):
    """¿Escribió tools/medir_juego.py sus perfiles?"""
    with open(del_juego(juego)[1], encoding="utf-8") as f:
        return "Lo escribió placas/cps1/tools/medir_juego.py" in f.read()


def sets_de_la_ficha(juego):
    with open(os.path.join(RAIZ, "juegos", juego, "ficha.md"), encoding="utf-8") as f:
        return comun.parsear_ficha(f.read())[2]


def aviso_bsd(ruta):
    """El aviso de licencia de un archivo con datos de MAME, desde el titular hasta el final, o None."""
    with open(ruta, encoding="utf-8") as f:
        texto = f.read()
    m = re.search(r"\nBSD 3-Clause License\. .*?SUCH DAMAGE\.\n", re.sub(r"^ \* ?", "", texto, flags=re.MULTILINE), re.DOTALL)
    empieza = texto.startswith("// license:BSD-3-Clause\n// copyright-holders:Paul Leaman\n")
    return m.group(0) if m and empieza else None


def compilador():
    return shutil.which("clang") or shutil.which("gcc") or shutil.which("cc")


def compilar(cc, salida, principales):
    cmd = [cc, "-std=c99", "-Wall", "-Wextra", "-O2", "-D_CRT_SECURE_NO_WARNINGS"]
    for d in INCLUIR:
        cmd += ["-I", d]
    cmd += ["-o", salida] + principales + FUENTES
    c = subprocess.run(cmd, capture_output=True, encoding="utf-8", errors="replace")
    if c.returncode != 0:
        raise AssertionError(c.stderr)
    if "clang" in os.path.basename(cc) and c.stderr.strip():
        raise AssertionError("avisos con clang -Wall -Wextra:\n" + c.stderr)


def ejecutar(cmd, **kw):
    return subprocess.run(cmd, capture_output=True, encoding="utf-8", errors="replace", **kw)


def audio_distinto(suyo, nuestro):
    """'' si el WAV de MAME y el nuestro son iguales muestra a muestra. El de MAME es mono, salvo en la placa QSound; el nuestro, siempre
    estéreo, con ese mono en los dos canales."""
    def leer(ruta):
        with wave.open(ruta, "rb") as w:
            todo, n = array.array("h", w.readframes(w.getnframes())), w.getnchannels()
            return [todo[c::n] for c in range(n)]
    canales, nuestros = leer(suyo), leer(nuestro)
    for c, b in enumerate(nuestros):
        a = canales[c % len(canales)]
        n = min(len(a), len(b))
        if abs(len(a) - len(b)) > 960:       # una mezcla: depende de en qué instante sale cada uno
            return "audio: MAME %d muestras, nosotros %d" % (len(a), len(b))
        if a[:n] != b[:n]:
            i = next(i for i in range(n) if a[i] != b[i])
            return "audio distinto desde la muestra %d (%.3f s) del canal %d: MAME %d, nosotros %d" % (i, i / 48000, c, a[i], b[i])
    return ""


class SinRom(unittest.TestCase):
    def test_en_c(self):
        cc = compilador()
        if not cc:
            self.skipTest("sin compilador de C")
        with tempfile.TemporaryDirectory() as d:
            exe = os.path.join(d, "test_cps1.exe" if os.name == "nt" else "test_cps1")
            compilar(cc, exe, [os.path.join(AQUI, "test_cps1.c")])
            roms = os.path.join(d, "roms")
            os.mkdir(roms)
            r = ejecutar([exe, roms])
            self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
            # La captura que escribe nucleos/png, leída por el comparador
            self.assertEqual(oraculo.leer_png(os.path.join(roms, "prueba.png")),
                             (2, 2, bytes((1, 2, 3, 4, 5, 6, 7, 8, 9, 250, 251, 252))))

    def test_cada_set_de_la_ficha_tiene_un_perfil(self):
        self.assertGreater(len(JUEGOS), 0 if SOLO else 4)
        for juego in JUEGOS:
            with self.subTest(juego=juego):
                with open(del_juego(juego)[1], encoding="utf-8") as f:
                    perfiles = re.findall(r'\.sets = ((?:"[^"]*"\s*)+)', f.read())
                sets = " ".join("".join(re.findall(r'"([^"]*)"', p)) for p in perfiles).split()
                self.assertEqual(sorted(sets), sorted(sets_de_la_ficha(juego)))

    def test_los_perfiles_llevan_el_aviso_de_licencia(self):
        """Qué CPS-B y qué mapeador lleva cada set sale de cps1_v.cpp de MAME (BSD-3-Clause), como el catálogo de la placa. Los que midió
        tools/medir_juego.py no llevan nada de ahí."""
        entero = aviso_bsd(os.path.join(PLACA, "src", "cps1_video.c"))
        self.assertIsNotNone(entero)
        self.assertEqual(len(entero.splitlines()), 15)
        for juego in juegos_en(4):
            with self.subTest(juego=juego):
                if not medido(juego):
                    self.assertEqual(aviso_bsd(del_juego(juego)[1]), entero)

    def test_la_placa_no_nombra_a_ningun_set(self):
        """Lo de cada juego va en juegos/<id>: agregar uno no toca la placa. Los comentarios sí dicen dónde se midió cada cosa."""
        nombres = re.compile(r"\b(%s)\b" % "|".join(s for j in JUEGOS for s in sets_de_la_ficha(j)))
        vistos = 0
        for carpeta in ("src", "tools", "mame"):
            for n in sorted(os.listdir(os.path.join(PLACA, carpeta))):
                quitar = {".c": r"/\*.*?\*/|//[^\n]*", ".h": r"/\*.*?\*/|//[^\n]*", ".lua": r"--[^\n]*", ".py": r'""".*?"""|#[^\n]*'}
                patron = quitar.get(os.path.splitext(n)[1])
                if not patron:
                    continue
                vistos += 1
                with open(os.path.join(PLACA, carpeta, n), encoding="utf-8") as f:
                    codigo = re.sub(patron, "", f.read(), flags=re.DOTALL)
                self.assertEqual(nombres.findall(codigo), [], n)
        self.assertGreater(vistos, 20)


class ConRom(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.roms = os.environ.get("CPS1_ROMS")
        if not cls.roms:
            raise unittest.SkipTest("sin CPS1_ROMS")
        cc = compilador()
        if not cc:
            raise unittest.SkipTest("sin compilador de C")
        cls.dir = tempfile.TemporaryDirectory()
        ext = ".exe" if os.name == "nt" else ""
        cls.check = {}
        for juego in juegos_en(1):
            cls.check[juego] = os.path.join(cls.dir.name, juego + "check" + ext)
            compilar(cc, cls.check[juego], CPS1CHECK + del_juego(juego))

    @classmethod
    def tearDownClass(cls):
        cls.dir.cleanup()

    def sets(self, juego):
        return ejecutar([self.check[juego], "--listar"]).stdout.split()

    def test_carga_y_corre_cada_set(self):
        for juego in self.check:
            for s in self.sets(juego):
                with self.subTest(set=s):
                    r = ejecutar([self.check[juego], os.path.join(self.roms, juego), "--set", s, "--correr", "200000"])
                    self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
                    if s in NO_ARRANCA:
                        self.assertIn("MAME no tiene volcadas", r.stdout)
                        continue
                    self.assertIn(" instrucciones=200000 ", r.stdout)
                    self.assertIn(" detenido=0 ", r.stdout)
                    # Los TRAP (vectores 32-47) son del programa; cualquier otra excepción es un fallo
                    vectores = r.stdout.split("vectores=")[1].strip().strip(",")
                    otros = [v for v in vectores.split(",") if v and not 32 <= int(v.split(":")[0]) <= 47]
                    self.assertEqual(otros, [], r.stdout)

    def test_regiones_iguales_a_las_de_mame(self):
        mame = os.environ.get("MAME_EXE")
        if not mame:
            self.skipTest("sin MAME_EXE")
        rompath = os.environ.get("MAME_ROMPATH") or ";".join([os.path.join(self.roms, j) for j in JUEGOS] + [self.roms])
        for juego in self.check:
            for s in self.sets(juego):
                with self.subTest(set=s), tempfile.TemporaryDirectory() as d:
                    nuestro = os.path.join(d, "nuestro")
                    suyo = os.path.join(d, "mame")
                    os.mkdir(nuestro)
                    os.mkdir(suyo)
                    r = ejecutar([self.check[juego], os.path.join(self.roms, juego), "--set", s, "--volcar", nuestro,
                                  "--leer", LECTURAS, "--ram"])
                    self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
                    env = dict(os.environ, CPS1_SALIDA=suyo.replace("\\", "/"), CPS1_LECTURAS=LECTURAS, CPS1_RAM="1")
                    m = mame_guardado.correr([mame, s, "-rompath", rompath, "-video", "none", "-sound", "none", "-skip_gameinfo",
                                              "-seconds_to_run", "1", "-autoboot_delay", "0", "-autoboot_script", LUA],
                                             d, env, {s, juego}, 300)
                    self.assertEqual(m.returncode, 0, m.stdout + m.stderr)
                    huecos = sin_volcado(juego, s)
                    regiones = [n[:-4] for n in sorted(os.listdir(suyo)) if n.endswith(".bin") and n != "bus.bin"]
                    self.assertEqual(sorted(os.listdir(nuestro)), [n + ".bin" for n in regiones])
                    self.assertIn(regiones, REGIONES_DE_MAME)
                    for region in regiones:
                        nombre = region + ".bin"
                        with open(os.path.join(nuestro, nombre), "rb") as a, open(os.path.join(suyo, nombre), "rb") as b:
                            uno, otro = a.read(), bytearray(b.read())
                        if region == "dsp":             # solo se lee el principio
                            del otro[len(uno):]
                        if region == "audiocpu":        # la nuestra tiene siempre sitio para la ROM de 128 KiB
                            self.assertEqual(uno[len(otro):], bytes(len(uno) - len(otro)), "lo que sobra de la región va en ceros")
                            uno = uno[:len(otro)]
                        self.assertEqual(len(uno), len(otro), nombre)
                        for desde, hasta, paso in huecos.get(region, ()):
                            n = len(range(desde, hasta, paso))
                            self.assertEqual(uno[desde:hasta:paso], bytes(n), "sin volcado va en ceros")
                            otro[desde:hasta:paso] = bytes(n)
                        self.assertTrue(uno == otro, "%s difiere de MAME" % nombre)
                    with open(os.path.join(nuestro, "maincpu.bin"), "rb") as a, open(os.path.join(suyo, "bus.bin"), "rb") as b:
                        rom, bus = a.read(), bytearray(b.read())
                    self.assertEqual(len(rom), len(bus))
                    for desde, hasta, paso in huecos.get("maincpu", ()):
                        bus[desde:hasta:paso] = bytes(len(range(desde, hasta, paso)))
                    distintos = {}
                    for base in range(0, len(rom), 4096):
                        if rom[base:base + 4096] != bus[base:base + 4096]:
                            distintos.update((i, bus[i]) for i in range(base, base + 4096) if rom[i] != bus[i])
                    self.assertEqual(distintos, PROTECCION.get(s, {}), "lo que lee el 68000 en la ventana de ROM")
                    with open(os.path.join(suyo, "lecturas.txt"), encoding="utf-8") as f:
                        self.assertEqual([x for x in r.stdout.splitlines() if x.startswith("leer ")], f.read().splitlines())
                    with open(os.path.join(suyo, "ram.txt"), encoding="utf-8") as f:
                        self.assertEqual([x for x in r.stdout.splitlines() if x.startswith("ram ")], f.read().splitlines(),
                                         "direcciones que son RAM")


class Arranque(unittest.TestCase):
    """G2: la E/S contesta como la de MAME y el juego, corriendo con la entrada de prueba, escribe el mismo volcado."""

    @classmethod
    def setUpClass(cls):
        cls.roms = os.environ.get("CPS1_ROMS")
        cls.mame = os.environ.get("MAME_EXE")
        if not cls.roms or not cls.mame:
            raise unittest.SkipTest("sin CPS1_ROMS o sin MAME_EXE")
        cc = compilador()
        if not cc:
            raise unittest.SkipTest("sin compilador de C")
        cls.cuadros = int(os.environ.get("CPS1_CUADROS", "600"))
        cls.rompath = os.environ.get("MAME_ROMPATH") or ";".join([os.path.join(cls.roms, j) for j in JUEGOS] + [cls.roms])
        cls.dir = tempfile.TemporaryDirectory()
        ext = ".exe" if os.name == "nt" else ""
        cls.check, cls.correr, cls.sets = {}, {}, []
        for juego in juegos_en(2):
            for nombre, destino, fuentes in (("check", cls.check, CPS1CHECK), ("run", cls.correr, CPS1RUN)):
                destino[juego] = os.path.join(cls.dir.name, juego + nombre + ext)
                compilar(cc, destino[juego], fuentes + del_juego(juego))
            cls.sets += [(juego, s) for s in ejecutar([cls.check[juego], "--listar"]).stdout.split()]

    @classmethod
    def tearDownClass(cls):
        cls.dir.cleanup()

    def mame_con(self, juego, s, carpeta, script, env, segundos=None, extra=()):
        cmd = [self.mame, s, "-rompath", self.rompath, "-video", "none", "-sound", "none", "-nothrottle", "-skip_gameinfo",
               "-autoboot_delay", "0", "-autoboot_script", os.path.join(PLACA, "mame", script)]
        cmd += list(extra)
        if segundos:
            cmd += ["-seconds_to_run", str(segundos)]
        return mame_guardado.correr(cmd, carpeta, dict(os.environ, **env), {s, juego}, 600)

    def por_set(self, funcion, sets):
        """Corre `funcion(juego, set)` en paralelo y devuelve {set: lo que difiere, o ''}"""
        with concurrent.futures.ThreadPoolExecutor(max(1, (os.cpu_count() or 2) // 2)) as hilos:
            return dict(zip([s for _, s in sets], hilos.map(lambda par: funcion(*par), sets)))

    def test_la_es_contesta_como_la_de_mame(self):
        def uno(juego, s):
            with tempfile.TemporaryDirectory() as d:
                nuestro = os.path.join(d, "nuestro.txt")
                r = ejecutar([self.check[juego], os.path.join(self.roms, juego), "--set", s, "--perfil", nuestro])
                if r.returncode:
                    return r.stdout + r.stderr
                m = self.mame_con(juego, s, d, "perfil_es.lua", {"CPS1_SALIDA": d.replace("\\", "/")}, segundos=20)
                suyo = os.path.join(d, "perfil.txt")
                if not os.path.exists(suyo):
                    return "MAME no escribió el perfil: " + m.stdout + m.stderr
                with open(nuestro, encoding="utf-8") as a, open(suyo, encoding="utf-8") as b:
                    uno_, otro = a.read().splitlines(), b.read().splitlines()
                distintas = ["%s | %s" % (x, y) for x, y in zip(uno_, otro) if x != y]
                return "\n".join(distintas[:5]) if distintas or len(uno_) != len(otro) or not uno_ else ""

        for s, falla in self.por_set(uno, self.sets).items():
            with self.subTest(set=s):
                if falla:
                    self.fail(falla)

    def test_el_arranque_es_igual_al_de_mame(self):
        def uno(juego, s):
            with tempfile.TemporaryDirectory() as d:
                nuestro, suyo = os.path.join(d, "nuestro.txt"), os.path.join(d, "mame.txt")
                r = ejecutar([self.correr[juego], os.path.join(self.roms, juego), "--set", s, "--dump-frames", nuestro,
                              "--dump-samples", str(self.cuadros)], timeout=600)
                if r.returncode:
                    return r.stdout + r.stderr
                m = self.mame_con(juego, s, d, "volcado_cuadros.lua",
                                  {"MAME_SALIDA": d.replace("\\", "/"), "MAME_VOLCADO": suyo.replace("\\", "/"),
                                   "MAME_IRQS": str(self.cuadros), "MAME_JUEGO": juego,
                                   "MAME_HASTA": str(3 * self.cuadros + 600)})
                if not os.path.exists(suyo):
                    return "MAME no escribió el volcado: " + m.stdout + m.stderr
                c = ejecutar([sys.executable, os.path.join(RAIZ, "tools", "oraculo", "oraculo.py"), "comparar", suyo, nuestro],
                             env=dict(os.environ, PYTHONUTF8="1"))
                completos = "# fin cuadros %d " % self.cuadros
                with open(suyo, encoding="utf-8") as a, open(nuestro, encoding="utf-8") as b:
                    cortos = completos not in a.read() or completos not in b.read()
                return "no llegó a %d cuadros\n" % self.cuadros + c.stdout if cortos else "" if not c.returncode else c.stdout

        sets = [(j, s) for j, s in self.sets if s not in NO_ARRANCA and s not in RELLENO_DE_MAME]
        self.assertGreater(len(sets), 0 if SOLO else 70)
        for s, falla in self.por_set(uno, sets).items():
            with self.subTest(set=s):
                if falla:
                    self.fail(falla)

    def test_volver_a_encender_con_la_eeprom_guardada_es_como_en_mame(self):
        """En los que la tienen: lo que queda guardado al apagar es lo de MAME, y el arranque siguiente, que ya la encuentra llena, también."""
        def uno(juego, s):
            with tempfile.TemporaryDirectory() as d:
                nuestra, suya = os.path.join(d, "eeprom"), os.path.join(d, "nvram", s, "eeprom")
                for vez in ("primera", "segunda"):
                    nuestro, suyo = os.path.join(d, vez + ".txt"), os.path.join(d, "mame_" + vez + ".txt")
                    r = ejecutar([self.correr[juego], os.path.join(self.roms, juego), "--set", s, "--dump-frames", nuestro, "--dump-samples",
                                  str(self.cuadros), "--nvram-salida", nuestra] + (["--nvram", nuestra] if vez == "segunda" else []), timeout=600)
                    if r.returncode:
                        return r.stdout + r.stderr
                    m = self.mame_con(juego, s, d, "volcado_cuadros.lua",
                                      {"MAME_SALIDA": d.replace("\\", "/"), "MAME_VOLCADO": suyo.replace("\\", "/"), "MAME_JUEGO": juego,
                                       "MAME_IRQS": str(self.cuadros), "MAME_HASTA": str(3 * self.cuadros + 600)})
                    if not os.path.exists(suyo) or not os.path.exists(suya):
                        return "MAME no dejó el volcado o la EEPROM: " + m.stdout + m.stderr
                    with open(nuestra, "rb") as a, open(suya, "rb") as b:
                        una, otra = a.read(), b.read()
                    if una != otra or una == b"\xff" * len(una):
                        return "%s vez: la EEPROM no es la de MAME, o está borrada" % vez
                    c = ejecutar([sys.executable, os.path.join(RAIZ, "tools", "oraculo", "oraculo.py"), "comparar", suyo, nuestro],
                                 env=dict(os.environ, PYTHONUTF8="1"))
                    if c.returncode:
                        return "%s vez: %s" % (vez, c.stdout)
                with open(os.path.join(d, "primera.txt"), "rb") as a, open(os.path.join(d, "segunda.txt"), "rb") as b:
                    return "encontrarla llena no cambia nada" if a.read() == b.read() else ""

        for s, falla in self.por_set(uno, [(j, s) for j, s in self.sets if con_eeprom(j)]).items():
            with self.subTest(set=s):
                if falla:
                    self.fail(falla)

    def test_las_capturas_son_iguales_a_las_de_mame(self):
        """G4 y G5: una captura cada 100 fotogramas, píxel a píxel, y el audio entero, muestra a muestra
        (CPS1_CUADROS_VIDEO fotogramas; 3000)."""
        cuadros = int(os.environ.get("CPS1_CUADROS_VIDEO", "3000"))

        def uno(juego, s):
            with tempfile.TemporaryDirectory() as d:
                nuestro, suyo = os.path.join(d, "nuestro"), os.path.join(d, "mame")
                os.mkdir(nuestro)
                os.mkdir(suyo)
                r = ejecutar([self.correr[juego], os.path.join(self.roms, juego), "--set", s, "--frames", str(cuadros),
                              "--png", nuestro, "--cada", "100", "--wav", nuestro + ".wav"], timeout=600)
                if r.returncode:
                    return r.stdout + r.stderr
                m = self.mame_con(juego, s, d, "captura.lua", {"MAME_CADA": "100", "MAME_CUADROS": str(cuadros)},
                                  extra=("-snapshot_directory", suyo, "-wavwrite", suyo + ".wav") + sin_girar(juego))
                carpeta = os.path.join(suyo, s)
                if not os.path.isdir(carpeta) or len(os.listdir(carpeta)) != cuadros // 100:
                    return "MAME no hizo las %d capturas: %s" % (cuadros // 100, m.stdout + m.stderr)
                res = oraculo.imagenes(carpeta, nuestro, 100)
                distintas = ["%s: %d píxeles" % (c["archivo"], c["distintos"]) for c in res["capturas"] if c["distintos"]]
                sonido = audio_distinto(suyo + ".wav", nuestro + ".wav")
                return "\n".join(res["errores"] + distintas[:5] + ([sonido] if sonido else []))

        juegos = juegos_en(4)
        sets = [(j, s) for j, s in self.sets if j in juegos and s not in NO_ARRANCA and s not in RELLENO_DE_MAME]
        for s, falla in self.por_set(uno, sets).items():
            with self.subTest(set=s):
                if falla:
                    self.fail(falla)


class Nucleo(unittest.TestCase):
    def test_singlesteptests_con_esta_placa(self):
        carpeta = os.environ.get("SST_M68K")
        if not carpeta:
            self.skipTest("sin SST_M68K")
        cc = compilador()
        if not cc:
            self.skipTest("sin compilador de C")
        for modo in ("interprete", "recomp"):
            with self.subTest(modo=modo):
                r = ejecutar([sys.executable, os.path.join(RAIZ, "tools", "inventario", "m68k_sst.py"), "--nucleo",
                              os.path.join(NUCLEOS, "m68k"), "--host", os.path.join(PLACA, "src"), "--sst", carpeta,
                              "--modo", modo, "--cc", os.path.basename(cc)])
                self.assertEqual(r.returncode, 0, r.stdout[-4000:] + r.stderr[-4000:])
                self.assertIn("1000058 de 1000058 pruebas", r.stdout)


if __name__ == "__main__":
    unittest.main()
