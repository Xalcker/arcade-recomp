#!/usr/bin/env python3
"""Pruebas de la ventana común (frontal).

La parte sin SDL (test_logica.c) se compila con clang y corre siempre. Con SDL3 (variable SDL3_DIR, o donde CMake lo encuentre)
se compila además el juego de mentira y se corre entero con los controladores «dummy» de SDL: sin ventana a la vista, sin sonido
y sin ROM.
"""
import os
import shutil
import subprocess
import tempfile
import unittest

AQUI = os.path.dirname(os.path.abspath(__file__))
FRONTAL = os.path.dirname(AQUI)


def correr(comando, **mas):
    return subprocess.run(comando, capture_output=True, text=True, encoding="utf-8", errors="replace", timeout=300, **mas)


@unittest.skipUnless(shutil.which("clang"), "hace falta clang")
class Logica(unittest.TestCase):
    def test_logica(self):
        with tempfile.TemporaryDirectory() as d:
            exe = os.path.join(d, "test_logica.exe")
            r = correr(["clang", "-std=c99", "-Wall", "-Wextra", "-Werror", "-D_CRT_SECURE_NO_WARNINGS", "-I", FRONTAL,
                        "-I", os.path.join(FRONTAL, "src"), "-o", exe, os.path.join(AQUI, "test_logica.c"),
                        os.path.join(FRONTAL, "src", "logica.c")])
            self.assertEqual(r.returncode, 0, r.stderr)
            r = correr([exe, d])
            self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
            self.assertIn(" 0 fallos", r.stdout)


class Ventana(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        if not all(shutil.which(h) for h in ("cmake", "ninja", "clang")):
            raise unittest.SkipTest("hacen falta cmake, ninja y clang")
        cls.tmp = tempfile.TemporaryDirectory()
        build = os.path.join(cls.tmp.name, "build")
        r = correr(["cmake", "-S", FRONTAL, "-B", build, "-G", "Ninja", "-DCMAKE_C_COMPILER=clang",
                    "-DCMAKE_BUILD_TYPE=Release"])
        if "Sin SDL3" in r.stdout:
            cls.tmp.cleanup()
            raise unittest.SkipTest("sin SDL3 (define SDL3_DIR)")
        if r.returncode == 0:
            r = correr(["cmake", "--build", build])
        if r.returncode != 0 or "warning:" in r.stdout:
            raise AssertionError("no compiló limpio:\n" + r.stdout + r.stderr)
        cls.exe = os.path.join(build, "juego_prueba.exe" if os.name == "nt" else "juego_prueba")

    @classmethod
    def tearDownClass(cls):
        cls.tmp.cleanup()

    def jugar(self, guion, cuadros, *mas, datos=None, ritmo=False, sonido=False):
        """Corre el juego de mentira y devuelve (proceso, lo que contó)."""
        d = datos or tempfile.mkdtemp(dir=self.tmp.name)
        ruta = os.path.join(d, "guion.txt")
        with open(ruta, "w", encoding="utf-8", newline="\n") as f:
            f.write(guion)
        orden = [self.exe, "sin-roms", "--datos", d, "--guion", ruta, "--cuadros", str(cuadros)]
        orden += [] if ritmo else ["--sin-ritmo"]
        orden += [] if sonido else ["--sin-sonido"]
        entorno = dict(os.environ, SDL_VIDEO_DRIVER="dummy", SDL_AUDIO_DRIVER="dummy")
        r = correr(orden + list(mas), env=entorno)
        cuenta = {}
        for linea in r.stdout.splitlines():
            if linea.startswith("contador="):
                cuenta = {k: int(v) for k, v in (p.split("=") for p in linea.split())}
        return r, cuenta

    def test_controles(self):
        r, c = self.jugar("5 8 j1_b1\n6 7 j2_izq\n9 10 j1_moneda\n", 20)
        self.assertEqual(r.returncode, 0, r.stderr)
        self.assertEqual((c["contador"], c["b1_j1"], c["izq_j2"], c["moneda_j1"]), (20, 3, 1, 1))

    def test_guardar_y_cargar(self):
        d = tempfile.mkdtemp(dir=self.tmp.name)
        r, c = self.jugar("10 11 guardar\n30 31 cargar\n", 40, datos=d)
        self.assertEqual(r.returncode, 0, r.stderr)
        self.assertEqual(c["contador"], 20, r.stdout)      # 10 guardados y 10 más tras cargar
        self.assertTrue(os.path.isfile(os.path.join(d, "prueba.sav")))
        self.assertFalse(os.path.exists(os.path.join(d, "prueba.sav.tmp")))

    def test_cargar_sin_estado_no_cambia_nada(self):
        r, c = self.jugar("5 6 cargar\n", 10)
        self.assertEqual((r.returncode, c["contador"]), (0, 10))
        self.assertIn("no se cargó", r.stderr)

    def test_pausa_reinicio_y_salir(self):
        _, c = self.jugar("5 6 pausa\n10 11 pausa\n", 20)
        self.assertEqual(c["contador"], 15)
        _, c = self.jugar("5 6 reiniciar\n", 8)
        self.assertEqual((c["contador"], c["reinicios"]), (3, 1))
        _, c = self.jugar("5 6 salir\n", 100)
        self.assertEqual(c["contador"], 5)

    def test_memoria_no_volatil(self):
        d = tempfile.mkdtemp(dir=self.tmp.name)
        _, primero = self.jugar("", 3, datos=d)
        _, segundo = self.jugar("", 3, datos=d)
        self.assertEqual((primero["encendidos"], segundo["encendidos"]), (1, 2))
        with open(os.path.join(d, "prueba.nv"), "rb") as f:
            self.assertEqual(f.read()[:2], b"\x02\x02")

    def test_imagen_en_la_ventana(self):
        foto = os.path.join(self.tmp.name, "foto.ppm")
        r, _ = self.jugar("", 2, "--escala", "3", "--foto", foto)
        self.assertEqual(r.returncode, 0, r.stderr)
        with open(foto, "rb") as f:
            magia, medidas, _, pixeles = f.read().split(b"\n", 3)
        w, h = (int(x) for x in medidas.split())
        self.assertEqual((magia, w, h), (b"P6", 192, 144))  # 48 líneas x 3, en 4:3
        punto = lambda x, y: tuple(pixeles[3 * (y * w + x):3 * (y * w + x) + 3])
        self.assertEqual(punto(10, 10), (255, 0, 0))
        self.assertEqual(punto(w - 10, h - 10), (0, 0, 255))

    def test_con_audio_y_ritmo_termina(self):
        r, c = self.jugar("", 30, ritmo=True, sonido=True)
        self.assertEqual((r.returncode, c["contador"]), (0, 30), r.stderr)

    def test_errores(self):
        r, _ = self.jugar("1 2 nada\n", 5)
        self.assertEqual(r.returncode, 1)
        self.assertIn("línea 1", r.stderr)
        r, _ = self.jugar("", 5, "--set", "otro")
        self.assertEqual(r.returncode, 1)
        self.assertEqual(correr([self.exe]).returncode, 2)


if __name__ == "__main__":
    unittest.main()
