"""Pruebas de G5 (sonido) de TMNT2.

    python -m unittest discover -s juegos/tmnt2/tests -p "test_tmnt2_sonido.py"

Hace falta TMNT2_ROMS (la carpeta del set padre `tmnt2`, con los clones en subcarpetas) y un compilador de C: sin ellos se saltan. Con
MAME_EXE (0.289; la carpeta de ROM tiene que llamarse `tmnt2`) comparan el sonido de `tmnt2run` con el de MAME:

  - lo que el Z80 escribe en el YM2151 y en el K053260 (`mame/volcado_cuadros.lua` contra `tmnt2run --dump-frames`): el mismo orden,
    el mismo valor y, salvo una cuantas escrituras pegadas al vblank, el mismo cuadro; y la RAM del Z80 en cada cuadro;
  - el audio (`mame -wavwrite` contra `tmnt2run --wav`, con `tools/inventario/audio_cmp.c`, que usa solo la biblioteca estándar de C:
    `oraculo.py audio` pide numpy): nivel y correlación del nivel por segundo y de la envolvente.
"""
import array
import json
import os
import re
import struct
import subprocess
import sys
import tempfile
import unittest
import wave

from test_tmnt2 import JUEGO, RAIZ, SETS, compilador, compilar, ejecutar, python_oraculo, roms

AUDIO_CMP = os.path.join(RAIZ, "tools", "inventario", "audio_cmp.c")
RMS = re.compile(r"RMS mono [\d.]+ contra [\d.]+: cociente ([\d.]+)")
NIVEL = re.compile(r"nivel por segundo: correlación ([\d.]+); cociente mediano ([\d.]+)")
ENVOLVENTE = re.compile(r"envolvente de 10 ms: correlación ([\d.]+)")


def leer_wav(ruta):
    with wave.open(ruta, "rb") as w:
        assert (w.getnchannels(), w.getsampwidth()) == (2, 2)
        datos = array.array("h")
        datos.frombytes(w.readframes(w.getnframes()))
        if sys.byteorder == "big":
            datos.byteswap()
        return w.getframerate(), datos


class Sonido(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.carpeta = roms()
        cls.cc = compilador()
        if not cls.cc:
            raise unittest.SkipTest("sin compilador de C")
        cls.dir = tempfile.TemporaryDirectory()
        ext = ".exe" if os.name == "nt" else ""
        cls.exe = os.path.join(cls.dir.name, "tmnt2run" + ext)
        compilar(cls.cc, cls.exe, os.path.join(JUEGO, "tools", "tmnt2run.c"))
        cls.audio_cmp = os.path.join(cls.dir.name, "audio_cmp" + ext)
        orden = [cls.cc, "-O1", "-w", "-o", cls.audio_cmp, AUDIO_CMP] + ([] if os.name == "nt" else ["-lm"])
        c = subprocess.run(orden, capture_output=True, encoding="utf-8", errors="replace")
        if c.returncode != 0:
            raise AssertionError(c.stderr)

    @classmethod
    def tearDownClass(cls):
        cls.dir.cleanup()

    def wav(self, nombre, *args, set="tmnt2"):
        ruta = os.path.join(self.dir.name, nombre)
        r = ejecutar(self.exe, self.carpeta, "--set", set, "--wav", ruta, *args)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        return ruta, r.stdout


class SinMame(Sonido):
    def test_el_wav_es_estereo_de_16_bits_a_55930_hz_dura_lo_que_la_corrida_y_es_determinista(self):
        a, salida = self.wav("a.wav", "--frames", 600)
        b, _ = self.wav("b.wav", "--frames", 600)
        with open(a, "rb") as fa, open(b, "rb") as fb:
            self.assertEqual(fa.read(), fb.read(), "dos corridas dan el mismo audio")
        tasa, datos = leer_wav(a)
        self.assertEqual(tasa, 55930)
        # 600 fotogramas son 600 x 264 x 1024 ciclos del 68000 (16 MHz) más las 24 líneas con que empieza el primero (el vblank cae a un
        # periodo del reset), y una muestra son 64 ciclos de 3,579545 MHz
        esperadas = (24 + 600 * 264) * 1024 * 3579545 / (64 * 16000000)
        self.assertLess(abs(len(datos) // 2 - esperadas), 4, "muestras: %d, esperadas %.1f" % (len(datos) // 2, esperadas))
        self.assertIn("audio: %d muestras" % (len(datos) // 2), salida)

    def test_el_audio_suena_con_los_dos_chips(self):
        # En el modo de atracción de los 1700 primeros fotogramas suena música (YM2151) y efectos (K053260): el RMS medido contra
        # MAME es de unos 3000 sobre 32767 en los dos
        a, salida = self.wav("suena.wav", "--frames", 1700)
        _, datos = leer_wav(a)
        rms = (sum(x * x for x in datos) / len(datos)) ** 0.5
        self.assertGreater(rms, 1000, "RMS %.1f" % rms)
        self.assertLess(rms, 8000, "RMS %.1f" % rms)
        self.assertGreater(max(datos), 10000)
        # los dos lados suenan (el YM2151 y el K053260 mandan cada salida a su lado)
        izq, der = datos[0::2], datos[1::2]
        self.assertGreater(sum(abs(x) for x in izq), 0)
        self.assertGreater(sum(abs(x) for x in der), 0)
        self.assertRegex(salida, r"sonido: NMI del K053260 \d+, kludge del 68000 \d+")
        self.assertIn("accesos del Z80 sin dispositivo 0 ", salida, "el Z80 no toca nada fuera de su mapa")

    def test_el_audio_no_depende_de_dibujar_ni_de_grabar_el_volcado(self):
        # Dibujar imágenes o escribir el volcado no toca el sonido: el WAV es el mismo
        a, _ = self.wav("solo.wav", "--frames", 300)
        destino = os.path.join(self.dir.name, "img")
        os.makedirs(destino)
        b, _ = self.wav("con.wav", "--frames", 300, "--png", destino, "--cada", 100, "--dump-frames", os.path.join(self.dir.name, "v.txt"))
        with open(a, "rb") as fa, open(b, "rb") as fb:
            self.assertEqual(fa.read(), fb.read())

    def test_cada_set_arranca_con_su_sonido_y_el_z80_no_toca_nada_fuera_de_su_mapa(self):
        for s in SETS:
            with self.subTest(set=s):
                r = ejecutar(self.exe, self.carpeta, "--set", s, "--frames", 400)
                self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
                m = re.search(r"sonido: NMI del K053260 (\d+), kludge del 68000 (\d+) \(IRQ del Z80 aceptadas (\d+)\), lecturas de latch (\d+), "
                              r"accesos al YM2151 (\d+), accesos del Z80 sin dispositivo (\d+)", r.stdout)
                self.assertIsNotNone(m, r.stdout)
                nmi, kludge, acep, latch, ym, sin = (int(x) for x in m.groups())
                self.assertGreater(ym, 100000, "el Z80 corre y atiende el YM2151")
                self.assertEqual(sin, 0)
                self.assertEqual(acep, kludge, "cada IRQ que pide el 68000 la acepta el Z80")
                self.assertEqual(latch, kludge, "y lee su latch (0xFA00 o 0xFA01) una vez cada una")

    def test_el_volcado_declara_la_ram_del_z80_y_sus_escrituras(self):
        ruta = os.path.join(self.dir.name, "v.txt")
        r = ejecutar(self.exe, self.carpeta, "--frames", 1000, "--dump-frames", ruta, "--dump-samples", 300)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        v = python_oraculo("validar", ruta)
        self.assertEqual(v.returncode, 0, v.stdout + v.stderr)
        with open(ruta, encoding="utf-8") as f:
            texto = f.read()
        self.assertIn("# region zram audio f000 800\n", texto)
        for obs in ("# observa W audio f800 f801", "# observa W audio fa00 fa2f", "# observa W audio fc00 fc00"):
            self.assertIn(obs, texto)
        self.assertGreater(len(re.findall(r"^W \d+ audio f80[01] ", texto, re.M)), 1000)
        self.assertGreater(len(re.findall(r"^W \d+ audio fa[0-2][0-9a-f] ", texto, re.M)), 10000)
        self.assertEqual(len(re.findall(r"^H \d+ (?:[0-9a-f]{8} ){6}[0-9a-f]{8}$", texto, re.M)), 300)


class ConMame(Sonido):
    def preparar(self):
        mame = os.environ.get("MAME_EXE")
        if not mame or not os.path.isfile(mame):
            self.skipTest("define MAME_EXE con la ruta de mame.exe (0.289)")
        if os.path.basename(os.path.normpath(self.carpeta)) != "tmnt2":
            self.skipTest("la carpeta de ROMs tiene que llamarse tmnt2 (el padre) para que MAME encuentre el padre y los clones")
        return mame, "%s;%s" % (self.carpeta, os.path.dirname(os.path.normpath(self.carpeta)))

    def mame(self, mame, rompath, s, tmp, irqs, wav=None):
        """El volcado de cuadros de MAME, y su audio si se pide (con -wavwrite no puede ir -sound none)"""
        env = dict(os.environ, MAME_SALIDA=tmp, MAME_VOLCADO=os.path.join(tmp, "mame.txt"), MAME_IRQS=str(irqs))
        orden = [mame, s, "-rompath", rompath, "-video", "none", "-nothrottle", "-skip_gameinfo", "-seconds_to_run", "100",
                 "-autoboot_script", os.path.join(JUEGO, "mame", "volcado_cuadros.lua")]
        orden += ["-wavwrite", wav] if wav else ["-sound", "none"]
        m = subprocess.run(orden, cwd=tmp, env=env, capture_output=True, encoding="utf-8", errors="replace", timeout=400)
        self.assertEqual(m.returncode, 0, m.stdout + m.stderr)
        return os.path.join(tmp, "mame.txt")

    def comparar_audio(self, ref, nuestro):
        r = subprocess.run([self.audio_cmp, ref, nuestro], capture_output=True, encoding="utf-8", errors="replace")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        rms, nivel, env = RMS.search(r.stdout), NIVEL.search(r.stdout), ENVOLVENTE.search(r.stdout)
        self.assertTrue(rms and nivel and env, r.stdout)
        return float(rms.group(1)), float(nivel.group(1)), float(nivel.group(2)), float(env.group(1))

    def test_lo_que_el_z80_escribe_a_los_chips_en_1500_cuadros_es_lo_de_mame(self):
        mame, rompath = self.preparar()
        with tempfile.TemporaryDirectory() as tmp:
            ref = self.mame(mame, rompath, "tmnt2", tmp, 1500)
            nuestro = os.path.join(tmp, "nuestro.txt")
            r = ejecutar(self.exe, self.carpeta, "--frames", 100000, "--dump-frames", nuestro, "--dump-samples", 1500)
            self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
            c = python_oraculo("comparar", "--json", ref, nuestro)
            self.assertIn(c.returncode, (0, 1), c.stdout + c.stderr)
            j = json.loads(c.stdout)
            self.assertEqual(j["errores"], [])
            flujos = {f["flujo"]: f for f in j["flujos"]}
            ym, k, nmi = flujos["W audio f800-f801"], flujos["W audio fa00-fa2f"], flujos["W audio fc00"]
            # Mismo número de escrituras, y el mismo orden y valor en todas: el comparador cuenta como distinta la que cae en otro cuadro,
            # y aquí solo 4 de 32 438 y 4 de 144 990 (las que caen pegadas a la entrada a la IRQ: ±1)
            self.assertEqual((ym["eventos_a"], k["eventos_a"], nmi["eventos_a"]), (ym["eventos_b"], k["eventos_b"], nmi["eventos_b"]))
            self.assertGreater(ym["eventos_a"], 30000)
            self.assertGreater(k["eventos_a"], 140000)
            self.assertEqual(nmi["eventos_a"], 2)
            self.assertEqual(nmi["distintos"], 0)
            self.assertEqual((ym["distintos"], k["distintos"]), (4, 4), "las que caen en otro cuadro (ver la ficha)")
            regiones = {x["region"]: x["distintos"] for x in j["regiones"]}
            self.assertEqual(regiones["zram"], 14, "la RAM del Z80 difiere en 14 de 1500 cuadros, en un solo byte cada vez (ver la ficha)")
            for nombre in ("pal", "spr", "ram_baja_sin_pila", "ram_media_sin_pila", "ram_alta_sin_pila"):
                self.assertEqual(regiones[nombre], 0, nombre)
            # Mismo orden y valor ignorando el cuadro
            def flujo(ruta, bajo, alto):
                out = []
                with open(ruta, encoding="utf-8") as f:
                    for linea in f:
                        p = linea.split()
                        if len(p) == 5 and p[0] == "W" and p[2] == "audio" and bajo <= int(p[3], 16) <= alto:
                            out.append((p[3], p[4]))
                return out
            for bajo, alto in ((0xF800, 0xF801), (0xFA00, 0xFA2F), (0xFC00, 0xFC00)):
                self.assertEqual(flujo(ref, bajo, alto), flujo(nuestro, bajo, alto), "%04X-%04X: orden y valor" % (bajo, alto))

    def test_el_audio_de_1725_fotogramas_es_el_de_mame(self):
        mame, rompath = self.preparar()
        with tempfile.TemporaryDirectory() as tmp:
            ref_wav = os.path.join(tmp, "mame.wav")
            self.mame(mame, rompath, "tmnt2", tmp, 1500, wav=ref_wav)
            _, datos = leer_wav(ref_wav)
            fotogramas = 1725           # los que cuenta MAME para 1500 entradas a la IRQ
            nuestro, _ = self.wav("tmnt2.wav", "--frames", fotogramas)
            rms, corr_nivel, cociente_nivel, corr_env = self.comparar_audio(ref_wav, nuestro)
            # Medido: 1,004, 1,000, 1,003 y 1,000. La referencia de Sunset (6000 entradas): 1,016, 1,000 y 0,998
            self.assertAlmostEqual(rms, 1.0, delta=0.02)
            self.assertGreaterEqual(corr_nivel, 0.99)
            self.assertAlmostEqual(cociente_nivel, 1.0, delta=0.02)
            self.assertGreaterEqual(corr_env, 0.99)

    def test_el_audio_de_cada_set_es_el_de_mame(self):
        mame, rompath = self.preparar()
        for s in SETS:
            with self.subTest(set=s), tempfile.TemporaryDirectory() as tmp:
                ref_wav = os.path.join(tmp, "mame.wav")
                ref = self.mame(mame, rompath, s, tmp, 600, wav=ref_wav)
                with open(ref, encoding="utf-8") as f:
                    fotogramas = int(re.search(r"^# fin cuadros \d+ fotogramas (\d+)$", f.read(), re.M).group(1))
                nuestro, _ = self.wav("%s.wav" % s, "--frames", fotogramas, "--set", s)
                rms, corr_nivel, cociente_nivel, corr_env = self.comparar_audio(ref_wav, nuestro)
                self.assertAlmostEqual(rms, 1.0, delta=0.02)
                self.assertGreaterEqual(corr_nivel, 0.99)
                self.assertGreaterEqual(corr_env, 0.99)
                # ...y lo que el Z80 escribe es lo mismo, con el cuadro, y su RAM también
                v = os.path.join(tmp, "nuestro.txt")
                r = ejecutar(self.exe, self.carpeta, "--set", s, "--frames", 100000, "--dump-frames", v, "--dump-samples", 600)
                self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
                c = python_oraculo("comparar", "--json", ref, v)
                j = json.loads(c.stdout)
                self.assertEqual(j["errores"], [])
                for f in j["flujos"]:
                    self.assertEqual(f["distintos"], 0, f["flujo"])
                    self.assertEqual(f["eventos_a"], f["eventos_b"], f["flujo"])
                self.assertEqual({x["region"]: x["distintos"] for x in j["regiones"]}["zram"], 0)


if __name__ == "__main__":
    unittest.main()
