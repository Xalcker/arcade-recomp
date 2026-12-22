"""Pruebas de G1 (CPU y ROM) de la placa CPS1, común a sf2, sf2ce, sf2hf y sfzch.

    python -m unittest discover -s placas/cps1/tests -p "test_*.py"

Siempre corren (hace falta clang, gcc o cc; sin compilador se saltan): las comprobaciones en C de `test_cps1.c` (modos de
carga, cargador con un juego inventado, bus y 68000) y que las tablas de sets están al día con las fichas. Con variables de
entorno, además:

  CPS1_ROMS      carpeta que contiene sf2/, sf2ce/, sf2hf/ y sfzch/ (cada una con sus clones en subcarpetas): carga y
                 comprueba todos los sets y corre 200 000 instrucciones desde el reset de cada uno.
  MAME_EXE       (con CPS1_ROMS) compara, set por set, las regiones del cargador con las de MAME 0.289
                 (`mame/volcar_regiones.lua`), qué direcciones son RAM y unas lecturas de direcciones sin dispositivo.
  MAME_ROMPATH   el -rompath de MAME, si no le bastan las carpetas de CPS1_ROMS (por ejemplo, un set «merged»).
  SST_M68K       carpeta con las SingleStepTests del 68000: las corre contra el núcleo con la cabecera de esta placa.
"""
import os
import shutil
import subprocess
import sys
import tempfile
import unittest

AQUI = os.path.dirname(os.path.abspath(__file__))
PLACA = os.path.dirname(AQUI)
RAIZ = os.path.dirname(os.path.dirname(PLACA))
sys.path.insert(0, os.path.join(RAIZ, "tools", "alta"))
import comun  # noqa: E402
NUCLEOS = os.path.join(RAIZ, "nucleos")
JUEGOS = ("sf2", "sf2ce", "sf2hf", "sfzch")
GENERADOR = os.path.join(PLACA, "tools", "sets_desde_ficha.py")
LUA = os.path.join(PLACA, "mame", "volcar_regiones.lua")
# Direcciones sin dispositivo ni efectos, fuera de la E/S
LECTURAS = "400000,7ffffe,800200,8ffffe,930000,a00000,f00000,fefffe"
# Lo que el 68000 lee en la ventana de ROM y no es la ROM: chips de protección de cuatro hackeos (medido en MAME 0.289;
# {dirección del byte: valor}). La placa todavía no los emula (G2).
PROTECCION = {
    "sf2bhh": {0x201201: 0x02, 0x281201: 0x40},
    "sf2dongb": {0x180000: 0x02, 0x180001: 0x10, 0x1F7040: 0x02, 0x1F7041: 0x10},
    "sf2rb": {0x201201: 0x02, 0x281201: 0x40},
    "sf2rb2": {0x281201: 0x40},
}
# A sf2stt le falta por volcar la primera mitad del programa (los vectores incluidos): no arranca, tampoco en MAME
NO_ARRANCA = ("sf2stt",)


def sin_volcado(juego, s):
    """{región: [(desde, hasta, paso)]} de las ROM de ese set que MAME no tiene: ahí MAME rellena al azar y aquí hay ceros."""
    with open(os.path.join(RAIZ, "juegos", juego, "ficha.md"), encoding="utf-8") as f:
        _, _, sets, _ = comun.parsear_ficha(f.read())
    res = {}
    for r in sets[s][1]:
        if r.estado == "nodump" and r.region in ("maincpu", "gfx", "audiocpu", "oki"):
            paso = 2 if r.region == "maincpu" else 1
            desde = int(r.offset or "0", 16)
            res.setdefault(r.region, []).append((desde, desde + paso * r.tam, paso))
    return res

FUENTES = [os.path.join(PLACA, "src", "cps1_bus.c"), os.path.join(PLACA, "src", "cps1_load.c"),
           os.path.join(NUCLEOS, "crc32", "crc32.c"), os.path.join(NUCLEOS, "m68k", "m68k.c"),
           os.path.join(NUCLEOS, "m68k", "m68k_dis.c"), os.path.join(NUCLEOS, "sha1", "sha1.c")]
INCLUIR = [os.path.join(PLACA, "src")] + [os.path.join(NUCLEOS, n) for n in ("crc32", "m68k", "sha1")]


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


class SinRom(unittest.TestCase):
    def test_tablas_al_dia_con_las_fichas(self):
        r = ejecutar([sys.executable, GENERADOR, "--comprobar"] + list(JUEGOS))
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)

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
        for juego in JUEGOS:
            cls.check[juego] = os.path.join(cls.dir.name, juego + "check" + ext)
            compilar(cc, cls.check[juego], [os.path.join(PLACA, "tools", "cps1check.c"),
                                            os.path.join(RAIZ, "juegos", juego, "src", juego + "_sets.c")])

    @classmethod
    def tearDownClass(cls):
        cls.dir.cleanup()

    def sets(self, juego):
        return ejecutar([self.check[juego], "--listar"]).stdout.split()

    def test_carga_y_corre_cada_set(self):
        for juego in JUEGOS:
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
        for juego in JUEGOS:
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
                    m = ejecutar([mame, s, "-rompath", rompath, "-video", "none", "-sound", "none", "-skip_gameinfo",
                                  "-seconds_to_run", "1", "-autoboot_delay", "0", "-autoboot_script", LUA],
                                 cwd=d, env=env, timeout=300)
                    self.assertEqual(m.returncode, 0, m.stdout + m.stderr)
                    huecos = sin_volcado(juego, s)
                    for region in ("maincpu", "gfx", "audiocpu", "oki"):
                        nombre = region + ".bin"
                        with open(os.path.join(nuestro, nombre), "rb") as a, open(os.path.join(suyo, nombre), "rb") as b:
                            uno, otro = a.read(), bytearray(b.read())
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
