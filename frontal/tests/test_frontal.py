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
COMUN = os.path.join(os.path.dirname(FRONTAL), "placas", "comun", "src")


def correr(comando, **mas):
    return subprocess.run(comando, capture_output=True, text=True, encoding="utf-8", errors="replace", timeout=300, **mas)


class Cuenta(dict):
    """Lo que contó el juego. Si falta un dato (no salió la línea «contador=...»), la prueba falla enseñando qué pasó."""
    def __init__(self, proceso):
        super().__init__()
        self.proceso = proceso

    def __missing__(self, clave):
        r = self.proceso
        raise AssertionError("el juego no dijo «%s»\ncódigo de salida: %d\nstdout: %r\nstderr: %r"
                             % (clave, r.returncode, r.stdout, r.stderr))


@unittest.skipUnless(shutil.which("clang"), "hace falta clang")
class Logica(unittest.TestCase):
    def sin_sdl(self, prueba, *fuentes):
        """Compila y corre una prueba en C de lo que no depende de SDL."""
        with tempfile.TemporaryDirectory() as d:
            exe = os.path.join(d, prueba + ".exe")
            r = correr(["clang", "-std=c99", "-Wall", "-Wextra", "-Werror", "-D_CRT_SECURE_NO_WARNINGS", "-I", FRONTAL,
                        "-I", os.path.join(FRONTAL, "src"), "-I", COMUN, "-o", exe, os.path.join(AQUI, prueba + ".c")]
                       + [os.path.join(FRONTAL, "src", f) for f in fuentes])
            self.assertEqual(r.returncode, 0, r.stderr)
            r = correr([exe, d])
            self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
            self.assertIn(" 0 fallos", r.stdout)

    def test_logica(self):
        self.sin_sdl("test_logica", "logica.c")

    def test_menu(self):
        self.sin_sdl("test_menu", "menu.c", "dibujo.c")

    def test_rebobinado(self):
        self.sin_sdl("test_rebobinado", "rebobinado.c")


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
        cuenta = Cuenta(r)
        for linea in r.stdout.splitlines():
            if linea.startswith("contador="):
                cuenta.update((k, int(v)) for k, v in (p.split("=") for p in linea.split()))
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

    def foto(self, *mas):
        ruta = os.path.join(tempfile.mkdtemp(dir=self.tmp.name), "foto.ppm")
        r, c = self.jugar("", 2, "--escala", "3", "--foto", ruta, *mas)
        self.assertEqual(r.returncode, 0, r.stderr)
        with open(ruta, "rb") as f:
            _, medidas, _, pixeles = f.read().split(b"\n", 3)
        w, h = (int(x) for x in medidas.split())
        return (w, h), (lambda x, y: tuple(pixeles[3 * (y * w + x):3 * (y * w + x) + 3])), c

    def test_la_maquina_es_la_del_set_que_se_abre(self):
        """El segundo set tiene una imagen de la mitad de alto; la de la tabla no es la del primero."""
        self.assertEqual(self.foto("--set", "prueba2")[0], (96, 72))     # 24 líneas x 3, en 4:3

    def test_pantalla_de_pie(self):
        """La mitad izquierda, que es roja, queda arriba: la imagen se gira 90 grados a la derecha."""
        medidas, punto, _ = self.foto("--set", "prueba3")
        self.assertEqual(medidas, (144, 192))       # 48 líneas x 3, que ahora son columnas, en 3:4
        self.assertEqual([punto(72, y) for y in (2, 94, 98, 189)], [(255, 0, 0)] * 2 + [(0, 0, 255)] * 2)
        self.assertEqual([punto(2, 5), punto(141, 5), punto(2, 186)], [(255, 0, 0)] * 2 + [(0, 0, 255)])
        medidas, punto, _ = self.foto("--set", "prueba3", "--opcion", "ancho=1")
        self.assertEqual(medidas, (144, 240))       # más ancha, con el mismo lado corto: la ventana crece a lo alto
        self.assertEqual([punto(72, y) for y in (5, 40, 200, 235)], [(0, 255, 0), (255, 0, 0), (0, 0, 255), (0, 255, 0)])

    def test_describir(self):
        r = correr([self.exe, "--describir"])
        self.assertEqual((r.returncode, r.stderr), (0, ""))
        lineas = r.stdout.splitlines()
        self.assertEqual(lineas[0], "juego_prueba: imagen de 64x48, 60.000000 cuadros por segundo, audio a 48000 Hz")
        self.assertRegex(lineas[-2], r"^  prueba3 +prueba +2026 +jugadores: 2  botones: 0  Juego de prueba \(de pie, sin botones\), Nadie$")
        self.assertRegex(lineas[-1], r"^  prueba2 +prueba +2026 +jugadores: 4  botones: 2  Juego de prueba \(2 botones\), Nadie$")

    def test_imagen_ancha(self):
        medidas, punto, c = self.foto("--opcion", "ancho=Sí")    # el valor como sale en el menú, con su acento
        self.assertEqual((medidas, c["ancha"]), ((240, 144), 1))      # 64 de 4:3 pasan a 80: la misma altura, más ancha
        self.assertEqual(punto(5, 70), (0, 255, 0))
        self.assertEqual(punto(40, 70), (255, 0, 0))
        self.assertEqual(punto(235, 70), (0, 255, 0))

    def test_opcion_al_momento_se_guarda(self):
        d = tempfile.mkdtemp(dir=self.tmp.name)
        abrir = "0 1 menu\n" + "".join("%d %d m_aba\n" % (2 + 2 * i, 3 + 2 * i) for i in range(6))
        _, c = self.jugar(abrir + "14 15 m_der\n16 17 m_atras\n", 20, datos=d)
        self.assertEqual(c["ancha"], 1)
        with open(os.path.join(d, "opciones.ini"), encoding="utf-8") as f:
            texto = f.read()
        self.assertIn("ancho=1\n", texto)
        self.assertNotIn("nivel", texto)                  # la de la memoria no volátil no va ahí
        _, c = self.jugar("", 2, datos=d)
        self.assertEqual(c["ancha"], 1)

    def test_guardar_y_reiniciar(self):
        d = tempfile.mkdtemp(dir=self.tmp.name)
        pasos = ["menu"] + ["m_aba"] * 7 + ["m_aceptar", "m_der", "m_aba", "m_aceptar"]
        guion = "".join("%d %d %s\n" % (5 + 2 * i, 6 + 2 * i, a) for i, a in enumerate(pasos))
        r, c = self.jugar(guion, 40, datos=d)
        self.assertEqual(r.returncode, 0, r.stderr)
        self.assertEqual((c["nivel"], c["reinicios"]), (1, 1), r.stdout)
        with open(os.path.join(d, "prueba.nv"), "rb") as f:
            self.assertEqual(f.read()[2], 1)
        self.assertFalse(os.path.exists(os.path.join(d, "opciones.ini")))

    def test_opcion_de_la_linea_de_ordenes(self):
        _, c = self.jugar("", 3, "--opcion", "nivel=3")   # por el texto del menú (no por la posición)
        self.assertEqual((c["nivel"], c["reinicios"]), (2, 1))
        r, _ = self.jugar("", 3, "--opcion", "nivel=9")
        self.assertEqual(r.returncode, 2)
        self.assertIn("opción no válida", r.stderr)

    # De la partida al menú, a la página de los interruptores (tras la opción suelta y los ajustes) y `pasos` dentro de ella
    def en_los_interruptores(self, *pasos):
        todos = ["menu"] + ["m_aba"] * 8 + ["m_aceptar"] + list(pasos)
        return "".join("%d %d %s\n" % (5 + 2 * i, 6 + 2 * i, a) for i, a in enumerate(todos))

    def test_interruptores_dip(self):
        d = tempfile.mkdtemp(dir=self.tmp.name)
        dip = os.path.join(d, "prueba_dip.dip")
        _, c = self.jugar(self.en_los_interruptores("m_der", "m_atras"), 40, "--set", "prueba_dip", datos=d)
        self.assertEqual((c["dip1"], c["dip2"], c["reinicios"]), (0xFF, 0x0F, 0))      # salir sin guardar no cambia nada
        self.assertFalse(os.path.exists(dip))

        guion = self.en_los_interruptores("m_der", "m_aba", "m_der", "m_aba", "m_aba", "m_aceptar")
        r, c = self.jugar(guion, 50, "--set", "prueba_dip", datos=d)                   # cinco vidas y el otro modo
        self.assertEqual((c["dip1"], c["dip2"], c["reinicios"]), (0x7D, 0x0F, 1), r.stderr)
        with open(dip, encoding="utf-8") as f:
            self.assertEqual(f.read().splitlines()[1:], ["DSW1:03:01   # Vidas: 5", "DSW1:80:00   # Modo: Generoso"])

        r, c = self.jugar("", 3, "--set", "prueba_dip", datos=d)                       # la siguiente vez ya están así
        self.assertEqual((c["dip1"], c["dip2"], c["reinicios"]), (0x7D, 0x0F, 0))
        self.assertNotIn("no se entiende", r.stderr)

        # Las monedas son ahora las del otro modo; y al volver todo a como viene, el archivo se queda sin ninguno
        guion = self.en_los_interruptores("m_aba", "m_aba", "m_der", "m_aba", "m_aceptar")
        _, c = self.jugar(guion, 50, "--set", "prueba_dip", datos=d)
        self.assertEqual((c["dip1"], c["dip2"]), (0x7D, 0x00))
        with open(dip, encoding="utf-8") as f:
            self.assertIn("DSW2:0F:00   # Monedas: 1 mon = 2 créd\n", f.read())
        guion = self.en_los_interruptores("m_izq", "m_aba", "m_izq", "m_aba", "m_izq", "m_aba", "m_aceptar")
        _, c = self.jugar(guion, 50, "--set", "prueba_dip", datos=d)
        self.assertEqual((c["dip1"], c["dip2"]), (0xFF, 0x0F))
        with open(dip, encoding="utf-8") as f:
            self.assertEqual(len(f.read().splitlines()), 1)

    def test_interruptores_dip_con_lineas_malas(self):
        d = tempfile.mkdtemp(dir=self.tmp.name)
        with open(os.path.join(d, "prueba_dip.dip"), "w", encoding="utf-8", newline="\n") as f:
            f.write("# mío\n\nDSW1:03:01\nDSW1:03:02\nDSW9:01:00\nDSW2:0F\nDSW2:0F:10\nDSW2:0F:00 x\n")
        r, c = self.jugar("", 3, "--set", "prueba_dip", datos=d)
        self.assertEqual((c["dip1"], c["dip2"]), (0xFD, 0x0F))
        for linea in range(4, 9):
            self.assertIn("no se entiende la línea %d" % linea, r.stderr)
        self.assertNotIn("línea 3", r.stderr)
        r, _ = self.jugar("", 3, datos=d)               # el set que no tiene interruptores no mira ese archivo
        self.assertEqual((r.returncode, r.stderr), (0, ""))

    def test_interruptores_dip_en_la_linea_de_ordenes(self):
        d = tempfile.mkdtemp(dir=self.tmp.name)
        _, c = self.jugar("", 3, "--set", "prueba_dip", "--opcion", "vidas=1", "--opcion", "modo=Generoso", "--opcion", "monedas=0", datos=d)
        self.assertEqual((c["dip1"], c["dip2"], c["reinicios"]), (0x7C, 0x00, 1))
        self.assertFalse(os.path.exists(os.path.join(d, "prueba_dip.dip")))            # vale solo para esa vez
        r, _ = self.jugar("", 3, "--opcion", "vidas=1")
        self.assertIn("opción no válida", r.stderr)

    def test_cargar_un_estado_no_mueve_los_interruptores(self):
        d = tempfile.mkdtemp(dir=self.tmp.name)
        self.jugar("5 6 guardar\n", 10, "--set", "prueba_dip", datos=d)
        r, c = self.jugar("5 6 cargar\n", 10, "--set", "prueba_dip", "--opcion", "vidas=5", datos=d)
        self.assertEqual(c["dip1"], 0xFD, r.stderr)

    def test_interruptor_de_prueba(self):
        _, c = self.jugar("5 6 servicio\n", 10)
        self.assertEqual(c["prueba"], 1)
        _, c = self.jugar("5 6 servicio\n8 9 servicio\n", 10)
        self.assertEqual(c["prueba"], 0)

    def test_fallo_de_la_placa(self):
        r, c = self.jugar("5 6 j4_b4\n", 100)
        self.assertEqual((r.returncode, c["contador"]), (1, 6), r.stdout)
        self.assertIn("fallo de prueba", r.stderr)

    def test_con_audio_y_ritmo_termina(self):
        r, c = self.jugar("", 30, ritmo=True, sonido=True)
        self.assertEqual((r.returncode, c["contador"]), (0, 30), r.stderr)

    def test_ranuras(self):
        d = tempfile.mkdtemp(dir=self.tmp.name)
        r, c = self.jugar("5 6 ranura_sig\n10 11 guardar\n20 21 ranura_ant\n25 26 cargar\n30 31 ranura_sig\n35 36 cargar\n",
                          40, datos=d)
        self.assertEqual(r.returncode, 0, r.stderr)
        self.assertIn("no se cargó", r.stderr)                 # la ranura 0 está vacía
        self.assertEqual(c["contador"], 15, r.stdout)
        self.assertEqual(sorted(a for a in os.listdir(d) if a.endswith(".sav")), ["prueba.1.sav"])
        self.jugar("0 1 ranura_ant\n2 3 guardar\n", 5, datos=d)
        self.assertTrue(os.path.isfile(os.path.join(d, "prueba.9.sav")))

    def test_rebobinar(self):
        # 20 cuadros con el botón, dos pasos atrás (hasta el 12) y 16 más sin él: las entradas repetidas son las de entonces
        _, c = self.jugar("0 20 j1_b1\n20 24 rebobinar\n", 40)
        self.assertEqual((c["contador"], c["b1_j1"]), (28, 12))
        # más allá de la historia se queda en la instantánea más vieja que puede reconstruir (cuadro 8)
        _, c = self.jugar("20 60 rebobinar\n", 70)
        self.assertEqual(c["contador"], 18)
        # tras cargar un estado no hay historia que deshacer
        _, c = self.jugar("10 11 guardar\n20 21 cargar\n21 30 rebobinar\n", 30)
        self.assertEqual(c["contador"], 11)

    def test_avance_rapido(self):
        _, c = self.jugar("10 15 avance\n", 20)
        self.assertEqual(c["contador"], 10 + 5 * 4 + 5)

    def test_menu_guardar_y_cargar(self):
        d = tempfile.mkdtemp(dir=self.tmp.name)
        guion = ("5 6 menu\n7 8 m_aba\n9 10 m_aceptar\n11 12 m_atras\n"                      # guarda en el cuadro 5
                 "20 21 menu\n22 23 m_aba\n24 25 m_aba\n26 27 m_aceptar\n")                    # y lo carga
        r, c = self.jugar(guion, 40, datos=d)
        self.assertEqual(r.returncode, 0, r.stderr)
        self.assertEqual(c["contador"], 5 + 14, r.stdout)
        self.assertTrue(os.path.isfile(os.path.join(d, "prueba.sav")))

    def test_menu_reiniciar_y_salir(self):
        _, c = self.jugar("5 6 menu\n7 8 m_aba\n9 10 m_aba\n11 12 m_aba\n13 14 m_aceptar\n", 20)
        self.assertEqual((c["contador"], c["reinicios"]), (7, 1))
        _, c = self.jugar("5 6 menu\n7 8 m_arr\n9 10 m_aceptar\n", 100)
        self.assertEqual(c["contador"], 5)

    def test_lo_pulsado_al_cerrar_el_menu_no_llega_al_juego(self):
        _, c = self.jugar("0 30 j1_b1\n5 6 menu\n8 9 m_atras\n35 37 j1_b1\n", 40)
        self.assertEqual(c["b1_j1"], 5 + 2)

    @staticmethod
    def elegir_control(desde, abajo):
        """Guion: abre el menú, entra en Controles, baja `abajo` filas y pide tecla. Ocupa los cuadros desde .. desde + 30."""
        acciones = ["menu", "m_arr", "m_arr", "m_aceptar"] + ["m_aba"] * abajo + ["m_aceptar"]
        return "".join("%d %d %s\n" % (desde + 2 * i, desde + 2 * i + 1, a) for i, a in enumerate(acciones))

    def test_asignar_teclas(self):
        d = tempfile.mkdtemp(dir=self.tmp.name)
        config = os.path.join(d, "arcade.ini")
        # Botón 1 del jugador 1 (quinta fila tras «Jugador») pasa a la Q
        guion = self.elegir_control(0, 5) + "30 31 t:Q\n32 33 m_atras\n34 35 m_atras\n40 43 t:Q\n50 55 t:Z\n"
        r, c = self.jugar(guion, 60, datos=d)
        self.assertEqual(r.returncode, 0, r.stderr)
        self.assertEqual(c["b1_j1"], 3, r.stdout)
        with open(config, encoding="utf-8") as f:
            self.assertIn("j1_b1=Q\n", f.read())
        # queda para la siguiente vez; la X (botón 2) se intercambia con la Q y las teclas del programa no se dan
        guion = ("0 3 t:Q\n" + self.elegir_control(10, 5) + "40 41 t:X\n42 43 m_aceptar\n44 45 t:F5\n"
                 "46 47 m_atras\n48 49 m_atras\n60 62 t:X\n70 75 t:Q\n")
        r, c = self.jugar(guion, 80, datos=d)
        self.assertEqual(c["b1_j1"], 3 + 2, r.stdout + r.stderr)
        with open(config, encoding="utf-8") as f:
            texto = f.read()
        self.assertIn("j1_b1=X\n", texto)
        self.assertIn("j1_b2=Q\n", texto)
        self.assertFalse(os.path.exists(os.path.join(d, "prueba.sav")))     # la F5 no guardó nada

    def test_seis_botones(self):
        d = tempfile.mkdtemp(dir=self.tmp.name)
        config = os.path.join(d, "arcade.ini")
        # de fábrica, el botón 6 del jugador 1 es la E
        r, c = self.jugar("0 4 t:E\n", 10, datos=d)
        self.assertEqual(c["b6_j1"], 4, r.stderr)
        # y se asigna en el menú: es la décima fila tras «Jugador»
        guion = self.elegir_control(0, 10) + "30 31 t:U\n32 33 m_atras\n34 35 m_atras\n40 43 t:U\n"
        r, c = self.jugar(guion, 60, datos=d)
        self.assertEqual(c["b6_j1"], 3, r.stdout + r.stderr)
        with open(config, encoding="utf-8") as f:
            self.assertIn("j1_b6=U\n", f.read())

    def test_archivo_de_antes_no_dobla_teclas(self):
        d = tempfile.mkdtemp(dir=self.tmp.name)
        with open(os.path.join(d, "arcade.ini"), "w", encoding="utf-8", newline="\n") as f:
            f.write("j1_b1=E\n")                            # la E es la de fábrica del botón 6
        r, c = self.jugar("0 4 t:E\n", 10, datos=d)
        self.assertEqual((c["b1_j1"], c["b6_j1"]), (4, 0), r.stderr)

    def test_teclas_de_fabrica_y_archivo_con_errores(self):
        d = tempfile.mkdtemp(dir=self.tmp.name)
        config = os.path.join(d, "arcade.ini")
        with open(config, "w", encoding="utf-8", newline="\n") as f:
            f.write("j1_b1=Q\nnada\nj1_b2=Tecla que no existe\nj2_b3=C\n")
        r, c = self.jugar("0 4 t:Q\n10 12 t:X\n", 20, datos=d)
        self.assertEqual(c["b1_j1"], 4, r.stderr)
        self.assertIn("línea 2", r.stderr)
        self.assertIn("línea 3", r.stderr)
        # «Teclas de fábrica» es la penúltima fila de Controles
        acciones = ["menu", "m_arr", "m_arr", "m_aceptar", "m_arr", "m_arr", "m_aceptar", "m_atras", "m_atras"]
        guion = "".join("%d %d %s\n" % (2 * i, 2 * i + 1, a) for i, a in enumerate(acciones)) + "30 33 t:Z\n40 45 t:Q\n"
        _, c = self.jugar(guion, 50, datos=d)
        self.assertEqual(c["b1_j1"], 3)
        with open(config, encoding="utf-8") as f:
            texto = f.read()
        self.assertIn("j1_b1=Z\n", texto)
        self.assertNotIn("j2_b3", texto)       # las de fábrica no tienen botón 3
        # pero una puesta a mano se conserva al volver a escribir el archivo
        with open(config, "w", encoding="utf-8", newline="\n") as f:
            f.write("j2_b3=C\n")
        self.jugar("".join("%d %d %s\n" % (2 * i, 2 * i + 1, a)
                           for i, a in enumerate(["menu"] + ["m_aba"] * 4 + ["m_izq"])), 20, datos=d)
        with open(config, encoding="utf-8") as f:
            self.assertIn("j2_b3=C\n", f.read())

    def test_las_carpetas_de_rom_no_se_pierden(self):
        """Las usa el programa `arcade`; el juego, al guardar su volumen, las deja como estaban."""
        d = tempfile.mkdtemp(dir=self.tmp.name)
        roms = "roms=%s\n" % ";".join("C:/una carpeta larga con ñ/%03d" % i for i in range(50))
        with open(os.path.join(d, "arcade.ini"), "w", encoding="utf-8", newline="\n") as f:
            f.write(roms)
        r, _ = self.jugar("".join("%d %d %s\n" % (2 * i, 2 * i + 1, a)
                                  for i, a in enumerate(["menu"] + ["m_aba"] * 4 + ["m_izq"])), 20, datos=d)
        self.assertEqual(r.stderr, "")
        with open(os.path.join(d, "arcade.ini"), encoding="utf-8") as f:
            texto = f.read()
        self.assertIn(roms, texto)
        self.assertIn("volumen=95\n", texto)

    def test_volumen_y_menu_en_pantalla(self):
        d = tempfile.mkdtemp(dir=self.tmp.name)
        foto = os.path.join(d, "foto.ppm")
        guion = "".join("%d %d %s\n" % (2 * i + 2, 2 * i + 3, a)       # tras jugar dos cuadros
                        for i, a in enumerate(["menu"] + ["m_aba"] * 4 + ["m_izq", "m_izq"]))
        r, _ = self.jugar(guion, 20, "--foto", foto, datos=d, sonido=True)
        self.assertEqual(r.returncode, 0, r.stderr)
        with open(os.path.join(d, "arcade.ini"), encoding="utf-8") as f:
            self.assertIn("volumen=90\n", f.read())
        with open(foto, "rb") as f:
            _, medidas, _, pixeles = f.read().split(b"\n", 3)
        w = int(medidas.split()[0])
        rojo, verde, azul = pixeles[3 * (2 * w + 2):3 * (2 * w + 2) + 3]     # fuera del panel: el juego atenuado
        self.assertTrue(60 < rojo < 140 and verde == 0 and azul == 0, (rojo, verde, azul))

    def test_errores(self):
        r, _ = self.jugar("1 2 nada\n", 5)
        self.assertEqual(r.returncode, 1)
        self.assertIn("línea 1", r.stderr)
        r, _ = self.jugar("", 5, "--set", "otro")
        self.assertEqual(r.returncode, 1)
        self.assertIn("set desconocido: otro (no es un set de juego_prueba)", r.stderr)
        self.assertEqual(correr([self.exe]).returncode, 2)


if __name__ == "__main__":
    unittest.main()
