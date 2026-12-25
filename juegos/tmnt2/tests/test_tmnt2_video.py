"""Pruebas de G4 (vídeo) de TMNT2.

    python -m unittest discover -s juegos/tmnt2/tests -p "test_tmnt2_video.py"

Hace falta TMNT2_ROMS (la carpeta del set padre `tmnt2`, con los clones en subcarpetas) y un compilador de C: sin ellos se saltan. Con
MAME_EXE (0.289; la carpeta de ROM tiene que llamarse `tmnt2`) comparan, píxel a píxel, la imagen de `tmnt2run --png` con las capturas
que guarda MAME (`mame/captura.lua` y `mame/variantes.lua`), con `oraculo.py imagenes`:

  - 60 capturas de la entrada de la ficha (modo de atracción, la partida y un fundido con atenuación real);
  - 40 capturas con una entrada al azar (la partida, con enemigos y sprites con zoom);
  - las 36 combinaciones de atenuado y sombra forzadas (los registros del K053251 y 0x1C0200 y 0x1C0300 y el bit de sombra de los sprites);
  - las capturas de los seis clones.
"""
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import unittest

from test_tmnt2 import JUEGO, TMNT2RUN, RAIZ, SETS, compilador, compilar, ejecutar, python_oraculo, roms

sys.path.insert(0, os.path.join(RAIZ, "tools", "oraculo"))
import oraculo  # noqa: E402

ESTADISTICA = re.compile(r"^cuadro (\d+): píxeles en sombra (\d+), en resalte (\d+), con atenuado (\d+)$", re.M)


class Video(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.carpeta = roms()
        cls.cc = compilador()
        if not cls.cc:
            raise unittest.SkipTest("sin compilador de C")
        cls.dir = tempfile.TemporaryDirectory()
        cls.exe = os.path.join(cls.dir.name, "tmnt2run" + (".exe" if os.name == "nt" else ""))
        compilar(cls.cc, cls.exe, TMNT2RUN)

    @classmethod
    def tearDownClass(cls):
        cls.dir.cleanup()

    def png(self, nombre, *args, set="tmnt2"):
        """Corre tmnt2run con --png y devuelve (carpeta de las imágenes, salida)"""
        destino = os.path.join(self.dir.name, nombre)
        os.makedirs(destino, exist_ok=True)
        r = ejecutar(self.exe, self.carpeta, "--set", set, "--png", destino, *args)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        return destino, r.stdout


class SinMame(Video):
    def test_las_imagenes_son_de_304_por_224_y_deterministas(self):
        a, salida = self.png("a", "--frames", 1001, "--cada", 250)
        b, _ = self.png("b", "--frames", 1001, "--cada", 250)
        nombres = sorted(os.listdir(a))
        self.assertEqual(nombres, ["cuadro_%05d.png" % k for k in (250, 500, 750, 1000)])
        colores = []
        for n in nombres:
            ancho, alto, rgb = oraculo.leer_png(os.path.join(a, n))
            self.assertEqual((ancho, alto), (304, 224))
            colores.append(len({rgb[i:i + 3] for i in range(0, len(rgb), 3)}))
            with open(os.path.join(a, n), "rb") as fa, open(os.path.join(b, n), "rb") as fb:
                self.assertEqual(fa.read(), fb.read(), "dos corridas dan la misma imagen: " + n)
        self.assertGreater(max(colores), 50, "alguna de las imágenes tiene un dibujo, no un color plano: %s" % colores)
        self.assertEqual(len(ESTADISTICA.findall(salida)), 4)

    def test_la_imagen_no_cambia_con_el_dibujo_en_otro_momento(self):
        # Dibujar o no una imagen no toca la corrida: el volcado del oráculo y los ciclos son los mismos con y sin --png
        con, sin = os.path.join(self.dir.name, "con.txt"), os.path.join(self.dir.name, "sin.txt")
        destino = os.path.join(self.dir.name, "x")
        os.makedirs(destino)
        r1 = ejecutar(self.exe, self.carpeta, "--frames", 100000, "--dump-frames", con, "--dump-samples", 300, "--png", destino, "--cada", 100)
        r2 = ejecutar(self.exe, self.carpeta, "--frames", 100000, "--dump-frames", sin, "--dump-samples", 300)
        self.assertEqual((r1.returncode, r2.returncode), (0, 0), r1.stdout + r1.stderr + r2.stdout)
        with open(con, "rb") as f1, open(sin, "rb") as f2:
            self.assertEqual(f1.read(), f2.read())

    def test_uso_incorrecto_y_graficos_danados(self):
        destino = os.path.join(self.dir.name, "y")
        os.makedirs(destino)
        self.assertEqual(ejecutar(self.exe, self.carpeta, "--png", destino, "--cada", 0).returncode, 2)
        self.assertEqual(ejecutar(self.exe, self.carpeta, "--variantes").returncode, 2)             # --variantes necesita --png
        # Una ROM de tiles con un byte cambiado: la carga la rechaza antes de dibujar nada (CRC-32)
        trabajo = os.path.join(self.dir.name, "dañada")
        os.makedirs(trabajo)
        for n in os.listdir(self.carpeta):
            if os.path.isfile(os.path.join(self.carpeta, n)):
                shutil.copy(os.path.join(self.carpeta, n), os.path.join(trabajo, n))
        with open(os.path.join(trabajo, "063b12.16k"), "r+b") as f:
            f.seek(1000)
            b = f.read(1)
            f.seek(1000)
            f.write(bytes([b[0] ^ 1]))
        r = ejecutar(self.exe, trabajo, "--png", destino, "--frames", 10)
        self.assertEqual(r.returncode, 1)
        self.assertIn("FALLA: 063b12.16k: CRC-32", r.stderr)
        self.assertEqual(os.listdir(destino), [])


class ConMame(Video):
    def preparar(self):
        mame = os.environ.get("MAME_EXE")
        if not mame or not os.path.isfile(mame):
            self.skipTest("define MAME_EXE con la ruta de mame.exe (0.289)")
        if os.path.basename(os.path.normpath(self.carpeta)) != "tmnt2":
            self.skipTest("la carpeta de ROMs tiene que llamarse tmnt2 (el padre) para que MAME encuentre el padre y los clones")
        return mame, "%s;%s" % (self.carpeta, os.path.dirname(os.path.normpath(self.carpeta)))

    def capturas_de_mame(self, mame, rompath, set, guion, nombre, **entorno):
        """Corre MAME con el script de capturas y devuelve la carpeta con 0000.png, 0001.png..."""
        snap = os.path.join(self.dir.name, nombre)
        os.makedirs(snap, exist_ok=True)
        env = dict(os.environ, **{k: str(v) for k, v in entorno.items()})
        m = subprocess.run([mame, set, "-rompath", rompath, "-video", "none", "-sound", "none", "-nothrottle", "-skip_gameinfo",
                            "-snapshot_directory", snap, "-seconds_to_run", "110", "-autoboot_script", os.path.join(JUEGO, "mame", guion)],
                           cwd=self.dir.name, env=env, capture_output=True, encoding="utf-8", errors="replace", timeout=400)
        self.assertEqual(m.returncode, 0, m.stdout + m.stderr)
        return os.path.join(snap, set)

    def comparar(self, ref, propias, n, *args):
        r = python_oraculo("imagenes", "--json", ref, propias, "--n", n, *args)
        self.assertIn(r.returncode, (0, 1), r.stdout + r.stderr)
        j = json.loads(r.stdout)
        self.assertEqual(j["errores"], [])
        self.assertEqual(len(j["capturas"]), n)
        distintas = [c["archivo"] for c in j["capturas"] if c["distintos"]]
        self.assertEqual(distintas, [], "capturas distintas de las de MAME: %s" % distintas)

    def test_60_capturas_de_la_entrada_de_la_ficha_son_las_de_mame(self):
        mame, rompath = self.preparar()
        ref = self.capturas_de_mame(mame, rompath, "tmnt2", "captura.lua", "m1", MAME_CADA=50, MAME_CUADROS=3000)
        propias, salida = self.png("p1", "--frames", 3001, "--cada", 50)
        self.comparar(ref, propias, 60, "--cada", 50)
        # Entre las 60 hay un fundido de verdad (con atenuación): lo mide la estadística de la imagen propia
        est = {int(k): (int(s), int(r), int(a)) for k, s, r, a in ESTADISTICA.findall(salida)}
        self.assertTrue(any(a > 50000 for _, _, a in est.values()), "ninguna captura tiene atenuación")

    def test_40_capturas_con_una_entrada_al_azar_son_las_de_mame(self):
        mame, rompath = self.preparar()
        ref = self.capturas_de_mame(mame, rompath, "tmnt2", "captura.lua", "m2", MAME_CADA=100, MAME_CUADROS=4000, MAME_ENTRADA="azar",
                                    MAME_SEMILLA=3)
        propias, _ = self.png("p2", "--frames", 4001, "--cada", 100, "--juego", "--seed", 3)
        self.comparar(ref, propias, 40, "--cada", 100)

    def test_el_arranque_solo_difiere_de_mame_en_los_8_fotogramas_conocidos(self):
        # Una captura por fotograma, los 300 primeros: la autoprueba del arranque (antes de que el juego habilite la IRQ, hacia el
        # 224) cambia de pantalla casi cada fotograma, y en 8 de ellos la imagen de MAME es un estado intermedio distinto del
        # nuestro (fotogramas 2, 4, 6, 9, 10, 13, 84 y 139). Se midió que no es el 68000 ni el estado: las 143 642 escrituras al
        # vídeo son las mismas en orden, dirección y dato, a los mismos ciclos (+10 constantes), y el K052109 y la paleta son byte
        # a byte los mismos al terminar los fotogramas 83, 84 y 85; tampoco depende del momento de la foto (se movió por todo el
        # cuadro y siguen 7 u 8). Desde el 140 todas las imágenes son idénticas. Si esta lista cambia, hay que mirarlo.
        mame, rompath = self.preparar()
        ref = self.capturas_de_mame(mame, rompath, "tmnt2", "captura.lua", "m4", MAME_CADA=1, MAME_CUADROS=300)
        propias, _ = self.png("p4", "--frames", 301, "--cada", 1)
        r = python_oraculo("imagenes", "--json", ref, propias, "--cada", 1, "--n", 300)
        self.assertIn(r.returncode, (0, 1), r.stdout + r.stderr)
        j = json.loads(r.stdout)
        self.assertEqual(j["errores"], [])
        distintas = [c["captura"] for c in j["capturas"] if c["distintos"]]
        self.assertEqual(distintas, [2, 4, 6, 9, 10, 13, 84, 139], "los fotogramas distintos del arranque ya no son los medidos")

    def test_las_36_variantes_de_atenuado_y_sombra_son_las_de_mame(self):
        mame, rompath = self.preparar()
        ref = self.capturas_de_mame(mame, rompath, "tmnt2", "variantes.lua", "m3")
        propias, salida = self.png("p3", "--frames", 1861, "--cada", 10, "--variantes")
        self.comparar(ref, propias, 36, "--cada", 10, "--primero", 1510)
        est = {int(k): (int(s), int(r), int(a)) for k, s, r, a in ESTADISTICA.findall(salida) if int(k) >= 1510}
        # La comparación cubre de verdad las tres cosas: no es una prueba de imágenes sin sombra ni atenuado
        self.assertEqual(len(est), 36)
        self.assertGreaterEqual(sum(1 for s, _, _ in est.values() if s), 9)
        self.assertGreaterEqual(sum(1 for _, r, _ in est.values() if r), 9)
        self.assertGreaterEqual(sum(1 for _, _, a in est.values() if a), 20)

    def test_las_capturas_de_los_clones_son_las_de_mame(self):
        mame, rompath = self.preparar()
        for s in SETS[1:]:
            with self.subTest(set=s):
                ref = self.capturas_de_mame(mame, rompath, s, "captura.lua", "mc-" + s, MAME_CADA=250, MAME_CUADROS=1500)
                propias, _ = self.png("pc-" + s, "--set", s, "--frames", 1501, "--cada", 250)
                self.comparar(ref, propias, 6, "--cada", 250)


if __name__ == "__main__":
    unittest.main()
