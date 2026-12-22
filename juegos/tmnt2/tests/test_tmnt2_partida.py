"""Pruebas de G6 (partida) de TMNT2.

    python -m unittest discover -s juegos/tmnt2/tests -p "test_tmnt2_partida.py"

Hace falta TMNT2_ROMS (la carpeta del set padre `tmnt2`, con los clones en subcarpetas) y un compilador de C: sin ellos se saltan. Las
partidas las juega `tmnt2run --avanzar` (camina a la derecha atacando, con los jugadores que se pidan), la misma entrada que
`MAME_ENTRADA=avanzar` en `mame/volcado_cuadros.lua`. Con MAME_EXE (0.289; la carpeta de ROM tiene que llamarse `tmnt2`) comparan la
partida con la de MAME. La partida larga (nivel 1 con su jefe y el principio del 2, 30 000 cuadros) tarda unos 10 minutos en MAME y solo
corre con TMNT2_LARGA=1.
"""
import json
import os
import re
import subprocess
import sys
import tempfile
import unittest

from test_tmnt2 import JUEGO, SETS, compilador, compilar, ejecutar, python_oraculo, roms

JUGADORES = {"tmnt2": 4, "tmht22pe": 2, "tmht24pe": 4, "tmnt22pu": 2, "tmnt24pu": 4, "tmnt2a": 4, "tmnt2o": 4}
REINICIOS = re.compile(r"toques al watchdog: \d+, reinicios por watchdog: (\d+)")
IRQ = re.compile(r"IRQ de nivel 4: (\d+) \(reconocidas (\d+)\)")
SONIDO = re.compile(r"kludge del 68000 (\d+) \(IRQ del Z80 aceptadas (\d+)\).*?accesos al YM2151 (\d+), accesos del Z80 sin dispositivo (\d+)")
EEPROM = re.compile(r"EEPROM: (\d+) lecturas, (\d+) escrituras, (\d+) borrados")
# Regiones y flujos del 68000 que no dependen de en qué punto llega la IRQ: idénticos a MAME en una partida
REGIONES = ("spr", "pal", "ram_baja_sin_pila", "ram_media_sin_pila", "ram_alta_sin_pila")
FLUJOS = ("R main 1c0100-1c0103", "W main 1c0200-1c0201", "W main 1c0300-1c0301", "W main 5c0600-5c0605", "W audio fc00")


class Partida(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.carpeta = roms()
        cls.cc = compilador()
        if not cls.cc:
            raise unittest.SkipTest("sin compilador de C")
        cls.dir = tempfile.TemporaryDirectory()
        cls.exe = os.path.join(cls.dir.name, "tmnt2run" + (".exe" if os.name == "nt" else ""))
        compilar(cls.cc, cls.exe, os.path.join(JUEGO, "tools", "tmnt2run.c"))

    @classmethod
    def tearDownClass(cls):
        cls.dir.cleanup()

    def jugar(self, s, frames, *args):
        r = ejecutar(self.exe, self.carpeta, "--set", s, "--frames", frames, *args)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        return r.stdout

    def sanos(self, salida):
        """La partida siguió en pie: sin reinicios, con la IRQ reconocida, el Z80 atendiendo al 68000 y sin escribir en la EEPROM"""
        self.assertEqual(REINICIOS.search(salida).group(1), "0", salida)
        irq = IRQ.search(salida)
        self.assertEqual(irq.group(1), irq.group(2), "cada IRQ pedida se reconoce")
        kludge, aceptadas, ym, sin = (int(x) for x in SONIDO.search(salida).groups())
        self.assertGreaterEqual(aceptadas, kludge - 1, "el Z80 acepta cada IRQ del 68000 (salvo una al final de la corrida)")
        self.assertEqual(sin, 0)
        lecturas, escrituras, borrados = (int(x) for x in EEPROM.search(salida).groups())
        self.assertGreater(lecturas, 0)
        self.assertEqual((escrituras, borrados), (0, 0), "el juego no escribe en la EEPROM: no guarda récords")
        return ym


class SinMame(Partida):
    def test_cada_set_juega_con_todos_sus_jugadores(self):
        for s in SETS:
            with self.subTest(set=s):
                salida = self.jugar(s, 6000, "--avanzar", "--jugadores", JUGADORES[s])
                self.assertGreater(self.sanos(salida), 20000000, "el Z80 sigue corriendo el programa del sonido")

    def test_el_z80_no_se_queda_dormido_en_una_partida_larga(self):
        # Antes de corregir el instante de la escritura a 0xFC00, el Z80 se quedaba en HALT hacia el fotograma 4891 y el audio moría
        salida = self.jugar("tmnt2", 9000, "--avanzar")
        ym = self.sanos(salida)
        self.assertGreater(ym, 35000000, "el Z80 sigue atendiendo el YM2151 (con el cuelgue se quedaba en 22 807 250)")

    def nivel_tras(self, s, frames, jugadores):
        """0x104095 de la RAM al terminar: el número de nivel (0 el primero, con su jefe Baxter; 1 el segundo)"""
        ruta = os.path.join(self.dir.name, "ram-%s-%d.bin" % (s, frames))
        salida = self.jugar(s, frames, "--avanzar", "--jugadores", jugadores, "--ram-final", ruta)
        self.sanos(salida)
        with open(ruta, "rb") as f:
            ram = f.read()
        self.assertEqual(len(ram), 0x4000)
        return ram[0x95]

    def test_cada_set_completa_el_primer_nivel(self):
        # Medido en la RAM de MAME cada 250 cuadros de la partida larga: 0x104095 pasa de 0 a 1 en el cuadro 24 500
        self.assertEqual(self.nivel_tras("tmnt2", 20000, 1), 0, "a los 20 000 fotogramas todavía está en el primero")
        for s in SETS:
            with self.subTest(set=s):
                self.assertEqual(self.nivel_tras(s, 30000, JUGADORES[s]), 1)

    def test_el_wav_de_la_partida_suena_hasta_el_final(self):
        import array
        import wave
        ruta = os.path.join(self.dir.name, "partida.wav")
        self.jugar("tmnt2", 9000, "--avanzar", "--wav", ruta)
        with wave.open(ruta, "rb") as w:
            w.setpos(w.getnframes() - 5 * w.getframerate())
            final = array.array("h")
            final.frombytes(w.readframes(w.getnframes() - w.tell()))
        if sys.byteorder == "big":
            final.byteswap()
        rms = (sum(x * x for x in final) / len(final)) ** 0.5
        self.assertGreater(rms, 500, "los últimos 5 s suenan (RMS %.0f)" % rms)

    def test_nvram_de_salida_es_la_eeprom_de_fabrica_y_se_puede_volver_a_usar(self):
        salida = os.path.join(self.dir.name, "eeprom.bin")
        self.jugar("tmnt2", 1200, "--avanzar", "--nvram-salida", salida)
        with open(salida, "rb") as f, open(os.path.join(self.carpeta, "tmnt2_uaa.nv"), "rb") as g:
            nuestra = f.read()
            self.assertEqual(len(nuestra), 128)
            self.assertEqual(nuestra, g.read())
        self.jugar("tmnt2", 600, "--nvram", salida)

    def test_jugadores_y_entradas_mal_pedidos_se_rechazan(self):
        for args in (("--set", "tmht22pe", "--avanzar", "--jugadores", "3"), ("--jugadores", "2"),
                     ("--avanzar", "--juego"), ("--juego", "--avanzar"), ("--jugadores", "5", "--avanzar"),
                     ("--jugadores", "0", "--avanzar")):
            r = ejecutar(self.exe, self.carpeta, "--frames", 10, *args)
            self.assertEqual(r.returncode, 2, "%s: %s%s" % (args, r.stdout, r.stderr))


class ConMame(Partida):
    def preparar(self):
        mame = os.environ.get("MAME_EXE")
        if not mame or not os.path.isfile(mame):
            self.skipTest("define MAME_EXE con la ruta de mame.exe (0.289)")
        if os.path.basename(os.path.normpath(self.carpeta)) != "tmnt2":
            self.skipTest("la carpeta de ROMs tiene que llamarse tmnt2 (el padre) para que MAME encuentre el padre y los clones")
        return mame, "%s;%s" % (self.carpeta, os.path.dirname(os.path.normpath(self.carpeta)))

    def comparar(self, mame, rompath, s, jugadores, cuadros, tmp):
        env = dict(os.environ, MAME_SALIDA=tmp, MAME_VOLCADO=os.path.join(tmp, "mame.txt"), MAME_IRQS=str(cuadros),
                   MAME_ENTRADA="avanzar", MAME_JUGADORES=str(jugadores))
        orden = [mame, s, "-rompath", rompath, "-video", "none", "-sound", "none", "-nothrottle", "-skip_gameinfo",
                 "-autoboot_script", os.path.join(JUEGO, "mame", "volcado_cuadros.lua")]
        m = subprocess.run(orden, cwd=tmp, env=env, capture_output=True, encoding="utf-8", errors="replace", timeout=1800)
        self.assertEqual(m.returncode, 0, m.stdout + m.stderr)
        nuestro = os.path.join(tmp, "nuestro.txt")
        self.jugar(s, 100000, "--avanzar", "--jugadores", jugadores, "--dump-frames", nuestro, "--dump-samples", cuadros,
                   "--nvram-salida", os.path.join(tmp, "eeprom.bin"))
        c = python_oraculo("comparar", "--json", env["MAME_VOLCADO"], nuestro)
        self.assertIn(c.returncode, (0, 1), c.stdout + c.stderr)
        j = json.loads(c.stdout)
        self.assertEqual(j["errores"], [])
        regiones = {r["region"]: r["distintos"] for r in j["regiones"]}
        for nombre in REGIONES:
            self.assertEqual(regiones[nombre], 0, "%s: la región %s difiere de MAME" % (s, nombre))
        flujos = {f["flujo"]: f for f in j["flujos"]}
        for nombre in FLUJOS:
            self.assertEqual((flujos[nombre]["distintos"], flujos[nombre]["eventos_a"]), (0, flujos[nombre]["eventos_b"]),
                             "%s: %s" % (s, nombre))
        # La EEPROM que deja MAME (nvram/<set>/eeprom) es la nuestra
        with open(os.path.join(tmp, "nvram", s, "eeprom"), "rb") as a, open(os.path.join(tmp, "eeprom.bin"), "rb") as b:
            self.assertEqual(a.read(), b.read(), "%s: la EEPROM al salir" % s)

    def test_la_partida_de_cada_set_con_todos_sus_jugadores_es_la_de_mame(self):
        mame, rompath = self.preparar()
        for s in SETS:
            with self.subTest(set=s), tempfile.TemporaryDirectory() as tmp:
                self.comparar(mame, rompath, s, JUGADORES[s], 3000, tmp)

    def test_el_primer_nivel_y_el_principio_del_segundo_son_los_de_mame(self):
        mame, rompath = self.preparar()
        if os.environ.get("TMNT2_LARGA") != "1":
            self.skipTest("define TMNT2_LARGA=1 (unos 10 minutos de MAME)")
        with tempfile.TemporaryDirectory() as tmp:
            self.comparar(mame, rompath, "tmnt2", 1, 30000, tmp)


if __name__ == "__main__":
    unittest.main()
