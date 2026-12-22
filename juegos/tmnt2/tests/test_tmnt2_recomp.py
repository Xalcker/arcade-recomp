"""Pruebas de G3 (recompilación) de TMNT2.

    python -m unittest discover -s juegos/tmnt2/tests -p "test_tmnt2_recomp.py"

Hace falta TMNT2_ROMS (la carpeta del set padre `tmnt2`, con los clones en subcarpetas) y un compilador de C: sin ellos se
saltan. El código que genera `tmnt2recomp` sale de tu set, así que cada prueba lo genera en una carpeta temporal (nunca dentro del
repo), lo compila y lo borra. El flujo es el de la compuerta:

  1. `tmnt2run --trace` con el intérprete (semilla 1) y `tmnt2recomp --trace`: el código recompilado;
  2. `tmnt2run --mode recomp` con otras semillas: 0 instrucciones interpretadas;
  3. `tmnt2run --mode validate`: intérprete y recompilado, cuadro a cuadro, sin diferencias;
  4. los volcados del oráculo de los dos caminos, idénticos byte a byte, y con MAME (MAME_EXE) lo mismo que el intérprete.

Compilar el código generado de un set tarda unos 40 s en un equipo de 8 hilos.
"""
import concurrent.futures
import hashlib
import json
import os
import re
import subprocess
import sys
import tempfile
import unittest

from test_tmnt2 import FUENTES, INCLUIR, JUEGO, RAIZ, SETS, compilador, compilar, ejecutar, python_oraculo, roms

# Dos sets con el manejador de la IRQ en sitios distintos (0x003C42 y 0x003DD0): el generador no puede suponer uno.
# TMNT2_SETS_RECOMP="tmnt2" los acota a uno (el padre) para repetir las pruebas rápido
SETS_COMPILADOS = tuple(os.environ.get("TMNT2_SETS_RECOMP", "tmnt2,tmnt2a").split(","))


def compilar_generado(cc, gen, salida):
    """Compila dispatch.c y los code_NN.c de `gen` (en paralelo), el resto del juego y tmnt2run con -DTMNT2_CON_RECOMP"""
    obj = os.path.join(gen, "obj")
    os.makedirs(obj, exist_ok=True)
    fuentes = [os.path.join(gen, "dispatch.c")] + sorted(os.path.join(gen, n) for n in os.listdir(gen) if re.fullmatch(r"code_\d\d\.c", n))
    fuentes += FUENTES + [os.path.join(JUEGO, "src", "tmnt2_recomp.c"), os.path.join(JUEGO, "tools", "tmnt2run.c")]
    incluir = []
    for d in INCLUIR + [gen]:
        incluir += ["-I", d]

    def una(fuente):
        o = os.path.join(obj, "%s_%s.o" % (os.path.basename(os.path.dirname(fuente)), os.path.basename(fuente)[:-2]))
        # -w: el código generado trae etiquetas sin usar y otros avisos esperables (cada función lleva todas sus instrucciones)
        c = subprocess.run([cc, "-std=c99", "-O1", "-w", "-D_CRT_SECURE_NO_WARNINGS", "-DTMNT2_CON_RECOMP"] + incluir + ["-c", "-o", o, fuente],
                           capture_output=True, encoding="utf-8", errors="replace")
        if c.returncode != 0:
            raise AssertionError(c.stderr)
        return o

    with concurrent.futures.ThreadPoolExecutor(max_workers=os.cpu_count() or 4) as pool:
        objetos = list(pool.map(una, fuentes))
    c = subprocess.run([cc, "-o", salida] + objetos + ([] if os.name == "nt" else ["-lm"]), capture_output=True, encoding="utf-8", errors="replace")
    if c.returncode != 0:
        raise AssertionError(c.stderr)


def huella(carpeta):
    h = hashlib.sha256()
    for n in sorted(os.listdir(carpeta)):
        ruta = os.path.join(carpeta, n)
        if os.path.isfile(ruta):
            h.update(n.encode())
            with open(ruta, "rb") as f:
                h.update(f.read())
    return h.hexdigest()


class Recompilacion(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.carpeta = roms()
        cls.cc = compilador()
        if not cls.cc:
            raise unittest.SkipTest("sin compilador de C")
        cls.dir = tempfile.TemporaryDirectory()
        ext = ".exe" if os.name == "nt" else ""
        cls.generador = os.path.join(cls.dir.name, "tmnt2recomp" + ext)
        cls.interprete = os.path.join(cls.dir.name, "tmnt2run" + ext)
        # El generador usa además el desensamblador del núcleo (los comentarios del código que escribe)
        compilar(cls.cc, cls.generador, os.path.join(JUEGO, "tools", "tmnt2recomp.c"), [os.path.join(RAIZ, "nucleos", "m68k", "m68k_dis.c")])
        compilar(cls.cc, cls.interprete, os.path.join(JUEGO, "tools", "tmnt2run.c"))
        cls.construidos = {}

    @classmethod
    def tearDownClass(cls):
        cls.dir.cleanup()

    @classmethod
    def trazar(cls, s, nombre="semilla1.trace"):
        traza = os.path.join(cls.dir.name, "%s-%s" % (s, nombre))
        r = ejecutar(cls.interprete, cls.carpeta, "--set", s, "--frames", 3000, "--seed", 1, "--trace", traza)
        assert r.returncode == 0, r.stdout + r.stderr
        return traza

    @classmethod
    def generar(cls, s, destino, *extra):
        return ejecutar(cls.generador, cls.carpeta, "--set", s, "-o", destino, *extra)

    @classmethod
    def recompilado(cls, s):
        """El tmnt2run con el código generado de ese set (traza del intérprete con la semilla 1); se construye una vez"""
        if s not in cls.construidos:
            gen = os.path.join(cls.dir.name, "gen-" + s)
            r = cls.generar(s, gen, "--trace", cls.trazar(s))
            assert r.returncode == 0, r.stdout + r.stderr
            exe = os.path.join(cls.dir.name, "tmnt2run_recomp-%s%s" % (s, ".exe" if os.name == "nt" else ""))
            compilar_generado(cls.cc, gen, exe)
            cls.construidos[s] = exe
        return cls.construidos[s]


class Generador(Recompilacion):
    def test_los_7_sets_se_recompilan_y_el_generador_es_determinista(self):
        for s in SETS:
            with self.subTest(set=s):
                a, b = os.path.join(self.dir.name, "a-" + s), os.path.join(self.dir.name, "b-" + s)
                ra = self.generar(s, a)
                self.assertEqual(ra.returncode, 0, ra.stdout + ra.stderr)
                m = re.search(r"código: (\d+) instrucciones .*\n(\d+) funciones en ", ra.stdout)
                self.assertIsNotNone(m, ra.stdout)
                # Medido en el set padre: 34 077 instrucciones en 154 funciones; los clones cambian unas decenas de bytes
                self.assertGreater(int(m.group(1)), 30000)
                self.assertGreater(int(m.group(2)), 100)
                rb = self.generar(s, b)
                self.assertEqual(rb.returncode, 0)
                self.assertEqual(huella(a), huella(b), "dos corridas del generador dan el mismo código")
                self.assertEqual(sorted(os.listdir(a)), sorted(["tmnt2_gen.h", "dispatch.c"] + ["code_%02d.c" % i for i in range(32)]))

    def test_el_analisis_ya_veia_todo_lo_que_el_interprete_ejecuta(self):
        # Medido con la semilla 1 en 3000 cuadros (5350 instrucciones de la ROM ejecutadas, de 34 077 que encuentra el análisis): la
        # traza del intérprete no agrega ninguna instrucción al descubrimiento. Si algún día agrega, el análisis dejó de ver código
        # que el juego ejecuta y la traza es la que lo sostiene (no es un fallo, pero hay que saberlo)
        s = "tmnt2"
        r1 = self.generar(s, os.path.join(self.dir.name, "sin"))
        r2 = self.generar(s, os.path.join(self.dir.name, "con"), "--trace", self.trazar(s))
        i1 = int(re.search(r"código: (\d+) instrucciones", r1.stdout).group(1))
        m = re.search(r"código: (\d+) instrucciones .*\((\d+) entradas de traza sin descubrir antes\)", r2.stdout)
        self.assertIsNotNone(m, r2.stdout)
        self.assertEqual(int(m.group(2)), 0, "el análisis estático dejó de ver código que el intérprete ejecuta")
        self.assertEqual(int(m.group(1)), i1)

    def test_cada_salto_a_una_instruccion_de_su_funcion_es_un_goto(self):
        # Un salto cuyo destino está en la misma función no tiene que salir al despachador: el generador escribe un `goto`. Si el
        # destino se calculara mal, el código seguiría siendo correcto (saldría y entraría por el despachador) y solo más lento;
        # ninguna prueba de comportamiento lo vería, así que se mira el código escrito contra el comentario de cada instrucción
        gen = os.path.join(self.dir.name, "gen-saltos")
        r = self.generar("tmnt2", gen)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        salto = re.compile(r"^(?:b(?:ra|sr|cc|cs|eq|ne|ge|gt|hi|le|ls|lt|mi|pl|vc|vs)|db\w+)(?:\.[sbw])?$")
        etiqueta = re.compile(r"^L_([0-9A-F]{6}): /\* \$([0-9A-F]{6})  (\S+)(?: (.*?))? \*/$")
        comprobados = 0
        for n in sorted(os.listdir(gen)):
            if not re.fullmatch(r"code_\d\d\.c", n):
                continue
            with open(os.path.join(gen, n), encoding="utf-8") as f:
                funciones = f.read().split("\nint f_")[1:]
            for cuerpo in funciones:
                bloques, actual = {}, None
                for linea in cuerpo.split("\n"):
                    m = etiqueta.match(linea)
                    if m:
                        actual = bloques[int(m.group(1), 16)] = [m, []]
                    elif actual is not None:
                        actual[1].append(linea)
                for desde, (m, lineas) in bloques.items():
                    if not salto.match(m.group(3)) or not m.group(4):
                        continue
                    destino = int(re.findall(r"\$([0-9A-Fa-f]+)", m.group(4))[-1], 16)
                    if destino not in bloques:
                        continue                         # el destino es de otra función: sale al despachador
                    comprobados += 1
                    self.assertIn("    if (npc == 0x%06X) goto L_%06X;" % (destino, destino), lineas,
                                  "$%06X %s %s: falta el goto a $%06X" % (int(m.group(2), 16), m.group(3), m.group(4), destino))
        self.assertGreater(comprobados, 1000)

    def test_el_codigo_generado_no_se_escribe_dentro_del_repo(self):
        self.assertFalse(os.path.abspath(self.dir.name).startswith(os.path.abspath(RAIZ)), "los archivos temporales están dentro del repo")
        sin_destino = self.generar("tmnt2", os.path.join(self.dir.name, "x"), "--no-existe")
        self.assertEqual(sin_destino.returncode, 2)
        self.assertEqual(ejecutar(self.generador).returncode, 2)

    def test_las_semillas_del_analisis_son_los_vectores_de_la_placa(self):
        # Los vectores del 0 al 63 (los que usa la placa) dan la semilla de reset y los manejadores; el de la IRQ de nivel 4
        # es el vector 28 en todos los sets
        r = self.generar("tmnt2", os.path.join(self.dir.name, "v"), "-v")
        self.assertIn("vector  1 = $001000", r.stdout)
        self.assertIn("vector 28 = $003C42", r.stdout)
        self.assertNotIn("vector 64", r.stdout)


class CodigoRecompilado(Recompilacion):
    def test_el_codigo_recompilado_no_deja_nada_al_interprete_con_otras_semillas(self):
        # El criterio de G3: el código se generó con la traza de la semilla 1 y el análisis; con otras semillas no hay ni una
        # instrucción del 68000 fuera del código generado
        for s in SETS_COMPILADOS:
            exe = self.recompilado(s)
            for semilla in (2, 3):
                with self.subTest(set=s, semilla=semilla):
                    r = ejecutar(exe, self.carpeta, "--set", s, "--mode", "recomp", "--frames", 3000, "--seed", semilla)
                    self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
                    self.assertRegex(r.stdout, r"criterio de G3 \(0 instrucciones interpretadas fuera del código generado\): OK \(0 interpretadas, \d+ nativas\)")
                    self.assertIn("Métrica: 100.0% de las instrucciones nativas", r.stdout)
                    m = re.search(r"reinicios por watchdog: (\d+)", r.stdout)
                    self.assertEqual(m.group(1), "0")
                    self.assertNotIn("primer código que falta", r.stdout)

    def test_con_una_entrada_al_azar_tampoco(self):
        exe = self.recompilado("tmnt2")
        for semilla in (4, 5):
            with self.subTest(semilla=semilla):
                r = ejecutar(exe, self.carpeta, "--mode", "recomp", "--juego", "--frames", 4000, "--seed", semilla)
                self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
                self.assertIn("(0 interpretadas,", r.stdout)

    def test_interprete_y_recompilado_coinciden_cuadro_a_cuadro(self):
        for s in SETS_COMPILADOS:
            exe = self.recompilado(s)
            for semilla in (1, 2):
                with self.subTest(set=s, semilla=semilla):
                    r = ejecutar(exe, self.carpeta, "--set", s, "--mode", "validate", "--frames", 2500, "--seed", semilla)
                    self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
                    self.assertIn("sin diferencias en 2500 fotogramas entre el intérprete y el código recompilado", r.stdout)
                    self.assertNotIn("DIFERENCIA", r.stdout)

    def test_los_volcados_del_oraculo_son_identicos_byte_a_byte(self):
        for s in SETS_COMPILADOS:
            exe = self.recompilado(s)
            with self.subTest(set=s), tempfile.TemporaryDirectory() as tmp:
                a, b = os.path.join(tmp, "interp.txt"), os.path.join(tmp, "recomp.txt")
                ra = ejecutar(self.interprete, self.carpeta, "--set", s, "--frames", 100000, "--dump-frames", a, "--dump-samples", 600)
                rb = ejecutar(exe, self.carpeta, "--set", s, "--mode", "recomp", "--frames", 100000, "--dump-frames", b, "--dump-samples", 600)
                self.assertEqual(ra.returncode, 0, ra.stdout + ra.stderr)
                self.assertEqual(rb.returncode, 0, rb.stdout + rb.stderr)
                with open(a, "rb") as fa, open(b, "rb") as fb:
                    self.assertEqual(fa.read(), fb.read(), "el volcado del código recompilado no es el del intérprete")
                v = python_oraculo("validar", b)
                self.assertEqual(v.returncode, 0, v.stdout + v.stderr)
                c = python_oraculo("comparar", a, b)
                self.assertEqual(c.returncode, 0, c.stdout + c.stderr)
                self.assertIn("IGUALES", c.stdout)

    def test_el_reinicio_del_watchdog_sale_del_codigo_generado_igual_que_el_interprete(self):
        # En una corrida normal el watchdog no caduca nunca: --forzar-wd lo hace caducar en un cuadro, a mitad de una función
        # generada, y los dos caminos tienen que seguir iguales después del reinicio de la CPU y de la EEPROM
        for s in SETS_COMPILADOS:
            exe = self.recompilado(s)
            for cuadro in (400, 1200):
                with self.subTest(set=s, cuadro=cuadro):
                    r = ejecutar(exe, self.carpeta, "--set", s, "--mode", "validate", "--frames", 2000, "--forzar-wd", cuadro)
                    self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
                    self.assertIn("reinicios por watchdog: 1\n", r.stdout)
                    self.assertIn("sin diferencias en 2000 fotogramas", r.stdout)
                    self.assertIn("(0 interpretadas,", r.stdout)

    def test_el_criterio_falla_si_falta_codigo_y_el_modo_mixto_sigue_igual_al_interprete(self):
        # Sin tablas ni punteros sueltos el análisis solo sigue el flujo desde los vectores (unas mil instrucciones): el resto lo
        # ejecuta el intérprete, la métrica lo cuenta como «código que falta» y el criterio de G3 no se cumple... pero el
        # intérprete y el código generado, mezclados función por función, siguen dando el mismo estado en cada cuadro
        gen = os.path.join(self.dir.name, "gen-minimo")
        r = self.generar("tmnt2", gen, "--no-tables", "--no-spec")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertLess(int(re.search(r"código: (\d+) instrucciones", r.stdout).group(1)), 5000)
        exe = os.path.join(self.dir.name, "tmnt2run_minimo" + (".exe" if os.name == "nt" else ""))
        compilar_generado(self.cc, gen, exe)
        r = ejecutar(exe, self.carpeta, "--mode", "recomp", "--frames", 1500, "--seed", 2)
        self.assertEqual(r.returncode, 1, r.stdout + r.stderr)
        self.assertRegex(r.stdout, r"criterio de G3 .*: PENDIENTE \(\d+ interpretadas")
        self.assertIn("primer código que falta: $", r.stdout)
        self.assertIn("código que falta", r.stdout)
        r = ejecutar(exe, self.carpeta, "--mode", "validate", "--frames", 1500, "--seed", 2)
        self.assertEqual(r.returncode, 1)          # el criterio, no una diferencia
        self.assertIn("sin diferencias en 1500 fotogramas", r.stdout)
        self.assertNotIn("DIFERENCIA", r.stdout)

    def test_las_imagenes_del_codigo_recompilado_son_las_del_interprete(self):
        # (G4) el dibujo toma sus fotos del estado de la placa: si el código recompilado hiciera algo distinto (un registro de vídeo,
        # el búfer de sprites, la protección), la imagen cambiaría. Se compara el archivo PNG, byte a byte
        exe = self.recompilado("tmnt2")
        for opciones in ((), ("--juego", "--seed", "4")):
            with self.subTest(opciones=opciones), tempfile.TemporaryDirectory() as tmp:
                a, b = os.path.join(tmp, "interp"), os.path.join(tmp, "recomp")
                os.makedirs(a)
                os.makedirs(b)
                ra = ejecutar(self.interprete, self.carpeta, "--frames", 2001, "--png", a, "--cada", 100, *opciones)
                rb = ejecutar(exe, self.carpeta, "--mode", "recomp", "--frames", 2001, "--png", b, "--cada", 100, *opciones)
                self.assertEqual((ra.returncode, rb.returncode), (0, 0), ra.stdout + rb.stdout + rb.stderr)
                self.assertEqual(sorted(os.listdir(a)), sorted(os.listdir(b)))
                self.assertEqual(len(os.listdir(a)), 20)
                for n in os.listdir(a):
                    with open(os.path.join(a, n), "rb") as fa, open(os.path.join(b, n), "rb") as fb:
                        self.assertEqual(fa.read(), fb.read(), n)

    def test_el_audio_del_codigo_recompilado_es_el_del_interprete(self):
        # (G5) el Z80 y los chips de sonido corren desde tmnt2_despues, que llaman los dos caminos tras cada instrucción: el audio y lo
        # que el Z80 escribe a los chips tienen que salir byte a byte iguales (el WAV y el volcado)
        exe = self.recompilado("tmnt2")
        for opciones in ((), ("--juego", "--seed", "4")):
            with self.subTest(opciones=opciones), tempfile.TemporaryDirectory() as tmp:
                wa, wb = os.path.join(tmp, "interp.wav"), os.path.join(tmp, "recomp.wav")
                va, vb = os.path.join(tmp, "interp.txt"), os.path.join(tmp, "recomp.txt")
                ra = ejecutar(self.interprete, self.carpeta, "--frames", 2000, "--wav", wa, "--dump-frames", va, "--dump-samples", 1000, *opciones)
                rb = ejecutar(exe, self.carpeta, "--mode", "recomp", "--frames", 2000, "--wav", wb, "--dump-frames", vb, "--dump-samples", 1000, *opciones)
                self.assertEqual((ra.returncode, rb.returncode), (0, 0), ra.stdout + rb.stdout + rb.stderr)
                with open(wa, "rb") as fa, open(wb, "rb") as fb:
                    audio_a, audio_b = fa.read(), fb.read()
                self.assertGreater(len(audio_a), 1000000)
                self.assertTrue(audio_a == audio_b, "el audio del código recompilado no es el del intérprete")
                with open(va, "rb") as fa, open(vb, "rb") as fb:
                    volcado_a, volcado_b = fa.read(), fb.read()
                self.assertGreater(volcado_a.count(b" audio f80"), 1000)
                self.assertTrue(volcado_a == volcado_b, "los volcados con el sonido son distintos")

    def test_la_irq_se_acepta_en_la_misma_instruccion_y_el_mismo_ciclo(self):
        # La regla de G3: las dos rutas aceptan la IRQ entre dos instrucciones. Si el recompilado la aceptara por bloque, el ciclo y
        # el PC de cada entrada (--medir-irq) serían otros
        for s in SETS_COMPILADOS:
            exe = self.recompilado(s)
            with self.subTest(set=s), tempfile.TemporaryDirectory() as tmp:
                a, b = os.path.join(tmp, "a.txt"), os.path.join(tmp, "b.txt")
                ra = ejecutar(self.interprete, self.carpeta, "--set", s, "--frames", 600, "--medir-irq", a)
                rb = ejecutar(exe, self.carpeta, "--set", s, "--mode", "recomp", "--frames", 600, "--medir-irq", b)
                self.assertEqual((ra.returncode, rb.returncode), (0, 0), ra.stdout + rb.stdout)
                with open(a, encoding="utf-8") as fa, open(b, encoding="utf-8") as fb:
                    la, lb = fa.read().split("\n"), fb.read().split("\n")
                self.assertGreater(len(la), 300)
                self.assertEqual(la, lb)
                # y la entrada cae en más de un punto del bucle de espera: la prueba distingue «por instrucción» de «por bloque»
                self.assertGreaterEqual(len({l.split()[2] for l in la if l}), 2)

    def test_tmnt2run_sin_el_codigo_generado_lo_dice(self):
        r = ejecutar(self.interprete, self.carpeta, "--mode", "recomp", "--frames", 10)
        self.assertEqual(r.returncode, 1)
        self.assertIn("no trae el código recompilado", r.stderr)
        self.assertEqual(ejecutar(self.interprete, self.carpeta, "--mode", "otro").returncode, 2)
        exe = self.recompilado("tmnt2")
        self.assertEqual(ejecutar(exe, self.carpeta, "--mode", "recomp", "--trace", os.path.join(self.dir.name, "t")).returncode, 2)
        self.assertEqual(ejecutar(exe, self.carpeta, "--mode", "validate", "--dump-frames", os.path.join(self.dir.name, "t")).returncode, 2)

    def test_el_codigo_generado_vale_para_un_solo_set(self):
        # Los seis clones cambian el programa del 68000: el código generado de tmnt2 con la ROM de tmnt2a se separa del intérprete
        # en el primer cuadro, y `validate` lo dice (nunca un OK falso)
        exe = self.recompilado("tmnt2")
        r = ejecutar(exe, self.carpeta, "--set", "tmnt2a", "--mode", "validate", "--frames", 1500)
        self.assertEqual(r.returncode, 1, r.stdout + r.stderr)
        self.assertIn("DIFERENCIA en el cuadro", r.stdout)


class Partida(Recompilacion):
    """G6: el criterio de 0 instrucciones interpretadas en una partida (el nivel 1 con su jefe y el 2), con otra semilla."""

    def test_las_tablas_del_despachador_se_ven_sin_traza_de_partida(self):
        # El despachador de 0x036392 recibe la tabla en a6 (LEA tabla,a6 / JMP): el análisis la siembra desde el sitio que la pasa
        gen = os.path.join(self.dir.name, "solo-ficha")
        r = self.generar("tmnt2", gen, "--trace", self.trazar("tmnt2", "ficha.trace"))
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        codigo = ""
        for n in os.listdir(gen):
            if re.fullmatch(r"code_\d\d\.c", n):
                with open(os.path.join(gen, n), encoding="utf-8") as f:
                    codigo += f.read()
        for rutina in ("038834", "0388B2", "037E9C", "037EB8"):       # las de dos tablas de las que antes faltaba el código
            self.assertIn("L_%s:" % rutina, codigo, rutina)

    def test_la_partida_con_otra_semilla_no_deja_nada_al_interprete(self):
        for s in SETS_COMPILADOS:
            with self.subTest(set=s):
                traza = os.path.join(self.dir.name, "%s-partida.trace" % s)
                r = ejecutar(self.interprete, self.carpeta, "--set", s, "--frames", 30000, "--avanzar", "--jugadores", 4, "--trace", traza)
                self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
                gen = os.path.join(self.dir.name, "gen-partida-" + s)
                r = self.generar(s, gen, "--trace", self.trazar(s, "ficha-%s.trace" % s), "--trace", traza)
                self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
                exe = os.path.join(self.dir.name, "tmnt2run_partida-%s%s" % (s, ".exe" if os.name == "nt" else ""))
                compilar_generado(self.cc, gen, exe)
                r = ejecutar(exe, self.carpeta, "--set", s, "--mode", "validate", "--frames", 30000, "--avanzar", "--seed", 2, "--jugadores", 4)
                self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
                self.assertIn("sin diferencias en 30000 fotogramas", r.stdout)
                self.assertIn("criterio de G3 (0 instrucciones interpretadas fuera del código generado): OK", r.stdout)


class RecompiladoContraMame(Recompilacion):
    def test_el_volcado_del_codigo_recompilado_es_el_de_mame(self):
        mame = os.environ.get("MAME_EXE")
        if not mame or not os.path.isfile(mame):
            self.skipTest("define MAME_EXE con la ruta de mame.exe (0.289)")
        if os.path.basename(os.path.normpath(self.carpeta)) != "tmnt2":
            self.skipTest("la carpeta de ROMs tiene que llamarse tmnt2 (el padre) para que MAME encuentre el padre y los clones")
        rompath = "%s;%s" % (self.carpeta, os.path.dirname(os.path.normpath(self.carpeta)))
        for s in SETS_COMPILADOS:
            exe = self.recompilado(s)
            with self.subTest(set=s), tempfile.TemporaryDirectory() as tmp:
                ref = os.path.join(tmp, "mame.txt")
                env = dict(os.environ, MAME_SALIDA=tmp, MAME_VOLCADO=ref, MAME_IRQS="300")
                m = subprocess.run([mame, s, "-rompath", rompath, "-video", "none", "-sound", "none", "-nothrottle", "-skip_gameinfo",
                                    "-seconds_to_run", "100", "-autoboot_script", os.path.join(JUEGO, "mame", "volcado_cuadros.lua")],
                                   cwd=tmp, env=env, capture_output=True, encoding="utf-8", errors="replace", timeout=300)
                self.assertEqual(m.returncode, 0, m.stdout + m.stderr)
                nuestro = os.path.join(tmp, "recomp.txt")
                r = ejecutar(exe, self.carpeta, "--set", s, "--mode", "recomp", "--frames", 100000, "--dump-frames", nuestro, "--dump-samples", 300)
                self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
                c = python_oraculo("comparar", "--json", ref, nuestro)
                self.assertIn(c.returncode, (0, 1), c.stdout + c.stderr)
                j = json.loads(c.stdout)
                self.assertEqual(j["errores"], [])
                regiones = {x["region"]: x["distintos"] for x in j["regiones"]}
                # Lo mismo que el intérprete en G2: lo que no depende de dónde llega la IRQ es idéntico a MAME en los 300 cuadros
                for nombre in ("pal", "spr", "zram", "ram_baja_sin_pila", "ram_media_sin_pila", "ram_alta_sin_pila"):
                    self.assertEqual(regiones[nombre], 0, "la región %s difiere de MAME" % nombre)
                for nombre, f in {x["flujo"]: x for x in j["flujos"]}.items():
                    self.assertEqual(f["distintos"], 0, nombre)
                    self.assertEqual(f["eventos_a"], f["eventos_b"], nombre)


if __name__ == "__main__":
    unittest.main()
