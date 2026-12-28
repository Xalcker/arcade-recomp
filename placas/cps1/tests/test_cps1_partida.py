"""Pruebas de G6 (partida) y G7 (guardar y cargar, driver de la ventana) de los juegos de lucha de la placa CPS1: sf2,
sf2ce, sf2hf y sfzch. Final Fight se juega de otra forma (`--avanzar`) y las suyas están en juegos/ffight/tests.

    python -m unittest discover -s placas/cps1/tests -p "test_cps1_partida.py"

Las partidas las juega `<juego>run --pelear` (elige luchador y pelea, con los jugadores que se pidan), la misma entrada que
`MAME_ENTRADA=pelear` en `mame/entrada.lua`. La placa no tiene watchdog ni memoria que conserve récords (tampoco en MAME), así
que aquí se comprueba que cada set aguanta la partida, que P1 gana combates y que todo es igual a MAME.

  CPS1_ROMS      carpeta que contiene sf2/, sf2ce/, sf2hf/ y sfzch/. Sin ella solo corre la prueba de las opciones.
  MAME_EXE       (con CPS1_ROMS) compara con MAME 0.289 la partida a dos jugadores de cada set: volcado y audio.
  MAME_ROMPATH   el -rompath de MAME, si no le bastan las carpetas de CPS1_ROMS.
  CPS1_CUADROS_PARTIDA  fotogramas de la partida de cada set contra MAME (3600)
  CPS1_LARGA     1 = además, las partidas largas de los cuatro sets padre contra MAME, con uno y con dos jugadores, con
                 volcado, audio y capturas (36 000 fotogramas; unos 10 minutos de MAME cada una)
"""
import concurrent.futures
import os
import shutil
import sys
import tempfile
import unittest
import wave

from test_cps1 import JUEGOS as TODOS
from test_cps1 import (CPS1CHECK, CPS1RUN, NO_ARRANCA, PLACA, RAIZ, RELLENO_DE_MAME, SOLO, audio_distinto, compilador, compilar,
                       del_juego, ejecutar, mame_guardado, oraculo, sin_girar)
import interruptores  # va después: test_cps1 es quien dice dónde está

EXT = ".exe" if os.name == "nt" else ""
# Por juego: semilla con la que P1 gana, fotogramas en que ya ganó y la dirección (en los 64 KB de la RAM de trabajo) del
# byte de combates ganados por P1. Medido en 2026-12 comparando partidas en las que gana con otras en las que no
GANA = {"sf2": (12, 18000, 0x89CD), "sf2ce": (1, 24000, 0x89DF), "sf2hf": (8, 9000, 0x89DF), "sfzch": (2, 24000, 0x84B8)}
JUEGOS = tuple(j for j in GANA if j in TODOS)
LARGA = 36000           # fotogramas de las partidas largas
CADA = 500              # y una captura cada tantos


def semilla_de(juego):
    return GANA[juego][0] if juego in GANA else 1


def construir(cc, carpeta, nombre, juego):
    exe = os.path.join(carpeta, juego + nombre + EXT)
    compilar(cc, exe, {"check": CPS1CHECK, "run": CPS1RUN}[nombre] + del_juego(juego))
    return exe


class Base(unittest.TestCase):
    """Compila `<juego>run` y `<juego>check` de sus juegos (los de lucha) y junta la lista de sets."""

    necesita_roms = True
    juegos = JUEGOS

    @classmethod
    def setUpClass(cls):
        cls.roms = os.environ.get("CPS1_ROMS")
        if cls.necesita_roms and not cls.roms:
            raise unittest.SkipTest("sin CPS1_ROMS")
        if not cls.juegos:
            raise unittest.SkipTest("ninguno de sus juegos está en CPS1_JUEGOS")
        cc = compilador()
        if not cc:
            raise unittest.SkipTest("sin compilador de C")
        cls.dir = tempfile.TemporaryDirectory()
        cls.correr = {j: construir(cc, cls.dir.name, "run", j) for j in cls.juegos}
        cls.sets = []
        for juego in cls.juegos:
            check = construir(cc, cls.dir.name, "check", juego)
            cls.sets += [(juego, s) for s in ejecutar([check, "--listar"]).stdout.split()]

    @classmethod
    def tearDownClass(cls):
        cls.dir.cleanup()

    def jugar(self, juego, s, fotogramas, *args, semilla=None, entrada="pelear"):
        return ejecutar([self.correr[juego], os.path.join(self.roms or ".", juego), "--set", s, "--frames", str(fotogramas),
                         "--" + entrada, "--seed", str(semilla or semilla_de(juego))] + list(args), timeout=1200)

    def por_set(self, funcion, sets):
        with concurrent.futures.ThreadPoolExecutor(max(1, (os.cpu_count() or 2) // 2)) as hilos:
            return dict(zip([s for _, s in sets], hilos.map(lambda par: funcion(*par), sets)))


class Opciones(Base):
    necesita_roms = False

    def test_opciones_que_no_valen(self):
        for args in (("--jugadores", "3", "--pelear"), ("--jugadores", "0", "--pelear"), ("--jugadores", "2"),
                     ("--pelear", "--sin-entrada")):
            with self.subTest(args=args):
                r = ejecutar([self.correr["sf2"], ".", "--frames", "10"] + list(args))
                self.assertEqual(r.returncode, 2, r.stdout + r.stderr)


class ConRom(Base):
    def ram_tras(self, juego, fotogramas):
        ruta = os.path.join(self.dir.name, "ram-%s-%d.bin" % (juego, fotogramas))
        r = self.jugar(juego, juego, fotogramas, "--ram-final", ruta)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        with open(ruta, "rb") as f:
            ram = f.read()
        self.assertEqual(len(ram), 0x10000)
        return ram

    def test_el_jugador_1_gana_un_combate(self):
        for juego in self.juegos:
            _, fotogramas, direccion = GANA[juego]
            with self.subTest(set=juego):
                self.assertEqual(self.ram_tras(juego, 2000)[direccion], 0, "al empezar no ha ganado ninguno")
                self.assertGreater(self.ram_tras(juego, fotogramas)[direccion], 0)

    def test_cada_set_aguanta_una_partida_a_dos(self):
        def uno(juego, s):
            r = self.jugar(juego, s, 12000, "--jugadores", "2")
            return "" if not r.returncode and " detenido=0" in r.stdout else r.stdout + r.stderr

        sets = [(j, s) for j, s in self.sets if s not in NO_ARRANCA]
        self.assertGreater(len(sets), 0 if SOLO else 70)
        for s, falla in self.por_set(uno, sets).items():
            with self.subTest(set=s):
                if falla:
                    self.fail(falla)


class Cierre(Base):
    """G7: cargar un estado en plena partida da lo mismo que seguir, y el driver de la ventana común hace lo mismo"""

    def test_cargar_un_estado_da_lo_mismo_que_seguir(self):
        def leer(ruta):
            with open(ruta, "rb") as f:
                return f.read()

        def pcm(ruta):
            with wave.open(ruta) as w:
                return w.readframes(w.getnframes())

        for juego in self.juegos:
            with self.subTest(set=juego), tempfile.TemporaryDirectory() as d:
                def r(nombre):
                    return os.path.join(d, nombre)

                def correr(fotogramas, *args):
                    p = self.jugar(juego, juego, fotogramas, *args)
                    self.assertEqual(p.returncode, 0, p.stdout + p.stderr)

                # el corte cae en plena partida; al guardar no se completa el audio del último cuadro
                correr(6000, "--wav", r("entero.wav"))
                correr(6000, "--wav", r("x.wav"), "--estado-guardar", r("entero.est"))
                correr(5003, "--wav", r("antes.wav"), "--estado-guardar", r("corte.est"))
                correr(6000, "--wav", r("despues.wav"), "--estado-cargar", r("corte.est"))
                correr(6000, "--wav", r("y.wav"), "--estado-cargar", r("corte.est"), "--estado-guardar", r("cargado.est"))
                self.assertEqual(leer(r("cargado.est")), leer(r("entero.est")))
                self.assertEqual(pcm(r("antes.wav")) + pcm(r("despues.wav")), pcm(r("entero.wav")))

    def test_el_driver_de_la_ventana(self):
        for juego in self.juegos:
            with self.subTest(set=juego):
                exe = os.path.join(self.dir.name, juego + "_driver" + EXT)
                compilar(compilador(), exe, del_juego(juego) + [
                    os.path.join(PLACA, "tests", "test_driver.c"), os.path.join(PLACA, "src", "cps1_driver.c"),
                    os.path.join(RAIZ, "juegos", juego, "driver.c"),
                    "-I", os.path.join(RAIZ, "frontal"), '-DCPS1_SET_RECOMP="%s"' % juego])
                r = ejecutar([exe, os.path.join(self.roms, juego)], timeout=900)
                self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
                self.assertIn("test_driver: ok", r.stdout)


class Comparador(Base):
    """Compara una partida entera con la de MAME."""

    @classmethod
    def setUpClass(cls):
        cls.mame = os.environ.get("MAME_EXE")
        if not cls.mame:
            raise unittest.SkipTest("sin MAME_EXE")
        super().setUpClass()
        cls.rompath = os.environ.get("MAME_ROMPATH") or ";".join([os.path.join(cls.roms, j) for j in cls.juegos] + [cls.roms])

    def mame_con(self, juego, s, carpeta, script, env, *extra):
        cmd = [self.mame, s, "-rompath", self.rompath, "-video", "none", "-sound", "none", "-nothrottle", "-skip_gameinfo",
               "-autoboot_delay", "0", "-autoboot_script", os.path.join(PLACA, "mame", script)]
        env = dict(env)
        dips = env.pop("MAME_DIP", None)
        if dips:
            interruptores.poner_en_mame(carpeta, s, dips)
        return mame_guardado.correr(cmd + list(extra), carpeta, dict(os.environ, **env), {s, juego}, 3600)

    def comparar(self, juego, s, fotogramas, jugadores, capturas=False, modo="pelear", dips=None):
        """'' si la partida (volcado, audio y, si se piden, capturas) es la de MAME; si no, qué difiere. `dips` es una
        interruptores.Partida"""
        semilla = str(semilla_de(juego))
        entrada = {"MAME_ENTRADA": modo, "MAME_JUGADORES": str(jugadores), "MAME_SEMILLA": semilla}
        if dips:
            entrada["MAME_DIP"] = dips.mame
        with tempfile.TemporaryDirectory() as d:
            nuestro, suyo, fotos, sus_fotos = (os.path.join(d, n) for n in ("nuestro", "mame", "fotos", "sus_fotos"))
            os.mkdir(fotos)
            os.mkdir(sus_fotos)
            args = ["--jugadores", str(jugadores), "--dump-frames", nuestro + ".txt", "--wav", nuestro + ".wav"]
            if dips:
                args += ["--dip", dips.dip]
            if capturas:
                args += ["--png", fotos, "--cada", str(CADA)]
            r = self.jugar(juego, s, fotogramas, *args, entrada=modo)
            if r.returncode:
                return r.stdout + r.stderr
            m = self.mame_con(juego, s, d, "volcado_cuadros.lua",
                              dict(entrada, MAME_SALIDA=d.replace("\\", "/"), MAME_VOLCADO=(suyo + ".txt").replace("\\", "/"),
                                   MAME_IRQS="1000000", MAME_JUEGO=juego, MAME_HASTA=str(fotogramas - 1)),
                              "-wavwrite", suyo + ".wav")
            if not os.path.exists(suyo + ".txt"):
                return "MAME no escribió el volcado: " + m.stdout + m.stderr
            c = ejecutar([sys.executable, os.path.join(RAIZ, "tools", "oraculo", "oraculo.py"), "comparar", suyo + ".txt",
                          nuestro + ".txt"], env=dict(os.environ, PYTHONUTF8="1"))
            fallas = [c.stdout + c.stderr] if c.returncode else []
            sonido = audio_distinto(suyo + ".wav", nuestro + ".wav")
            fallas += [sonido] if sonido else []
            if capturas:
                # Esta también enciende con la EEPROM borrada, no con la que dejó la otra
                shutil.rmtree(os.path.join(d, "nvram"), ignore_errors=True)
                m = self.mame_con(juego, s, d, "captura.lua",
                                  dict(entrada, MAME_CADA=str(CADA), MAME_CUADROS=str(fotogramas)),
                                  "-snapshot_directory", sus_fotos, *sin_girar(juego))
                carpeta = os.path.join(sus_fotos, s)
                if not os.path.isdir(carpeta) or len(os.listdir(carpeta)) != fotogramas // CADA:
                    return "MAME no hizo las %d capturas: %s" % (fotogramas // CADA, m.stdout + m.stderr)
                res = oraculo.imagenes(carpeta, fotos, CADA)
                fallas += res["errores"]
                fallas += ["%s: %d píxeles" % (x["archivo"], x["distintos"]) for x in res["capturas"] if x["distintos"]][:5]
            return "\n".join(fallas)


class ContraMame(Comparador):
    def test_la_partida_a_dos_de_cada_set_es_la_de_mame(self):
        fotogramas = int(os.environ.get("CPS1_CUADROS_PARTIDA", "3600"))
        sets = [(j, s) for j, s in self.sets if s not in NO_ARRANCA and s not in RELLENO_DE_MAME]
        for s, falla in self.por_set(lambda j, s: self.comparar(j, s, fotogramas, 2), sets).items():
            with self.subTest(set=s):
                if falla:
                    self.fail(falla)

    def test_las_partidas_largas_son_las_de_mame(self):
        if os.environ.get("CPS1_LARGA") != "1":
            self.skipTest("sin CPS1_LARGA=1")
        casos = [(j, n) for j in self.juegos for n in (1, 2)]
        with concurrent.futures.ThreadPoolExecutor(max(1, (os.cpu_count() or 2) // 2)) as hilos:
            res = list(hilos.map(lambda c: self.comparar(c[0], c[0], LARGA, c[1], capturas=True), casos))
        for (juego, jugadores), falla in zip(casos, res):
            with self.subTest(set=juego, jugadores=jugadores):
                if falla:
                    self.fail(falla)        # entero: assertEqual lo recorta y no se ve qué difiere


if __name__ == "__main__":
    unittest.main()
