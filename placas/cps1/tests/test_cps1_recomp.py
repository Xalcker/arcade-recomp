"""Pruebas de G3 (recompilación) de la placa CPS1, común a sf2, sf2ce, sf2hf, sfzch y ffight.

    python -m unittest discover -s placas/cps1/tests -p "test_cps1_recomp.py"

Siempre corren (hace falta clang, gcc o cc; sin compilador se saltan) con el programa inventado de
nucleos/m68k_gen/pruebas/programa.py: se genera su código, se compila con la placa y se compara con el intérprete. Con
CPS1_ROMS (la carpeta que contiene sf2/, sf2ce/, sf2hf/, sfzch/ y ffight/) se repite el flujo de la compuerta con los sets padre:

  1. `<juego>run --trace` con el intérprete (semilla 1) y `<juego>recomp --trace`: el código recompilado;
  2. `<juego>run --mode validate` con otras semillas: intérprete y recompilado iguales y 0 instrucciones interpretadas;
  3. los volcados del oráculo de los dos caminos, idénticos byte a byte y, con MAME_EXE, iguales a los de MAME.

Con CPS1_CLONES=1 se recompila además cada set de los juegos de lucha, clones incluidos, y juega una partida a dos validada
contra el intérprete (G6).

El código generado sale de tus ROMs: cada prueba lo escribe en una carpeta temporal (nunca dentro del repo) y lo borra.
Compilar el de un set tarda unos segundos en un equipo de 8 hilos.
"""
import concurrent.futures
import os
import re
import subprocess
import sys
import tempfile
import unittest

from test_cps1 import (AQUI, CPS1CHECK, CPS1RUN, FUENTES, INCLUIR, JUEGOS, NO_ARRANCA, NUCLEOS, PLACA, RAIZ, compilador,
                       compilar, del_juego, ejecutar, juegos_en)
from test_cps1_partida import GANA

import chasis  # su carpeta ya la puso test_cps1 en sys.path
import mame_guardado

sys.path.insert(0, os.path.join(NUCLEOS, "m68k_gen", "pruebas"))
import programa  # noqa: E402

GEN = os.path.join(NUCLEOS, "m68k_gen")
CUADROS = 3600          # los mismos que la comparación con MAME de G2
PARTIDA = 12000         # fotogramas de la partida de cada set recompilado (G6)
SEMILLAS = (2, 3)       # la traza es la de la semilla 1
ARMAN_EN_OBJETOS = ("slammast",)        # descifran rutinas en la RAM de cada luchador: solo las da la traza, y hay que verlos pelear
OK_G3 = "criterio de G3 (0 instrucciones interpretadas fuera del código generado): OK (0 interpretadas,"
EXT = ".exe" if os.name == "nt" else ""


def construir_recomp(cc, carpeta, juego):
    exe = os.path.join(carpeta, juego + "recomp" + EXT)
    cmd = [cc, "-std=c11", "-Wall", "-Wextra", "-O2", "-D_CRT_SECURE_NO_WARNINGS"]     # C11, como en placas/comun/tests/compuertas.py
    for d in INCLUIR + [GEN]:
        cmd += ["-I", d]
    cmd += ["-o", exe, os.path.join(PLACA, "tools", "cps1recomp.c"), os.path.join(GEN, "m68k_gen.c")]
    c = ejecutar(cmd + del_juego(juego) + FUENTES)
    if c.returncode != 0 or ("clang" in os.path.basename(cc) and c.stderr.strip()):
        raise AssertionError(c.stderr)
    return exe


def construir_run(cc, gen, juego, exe, set_=None):
    """<juego>run con el código generado de `gen` (el del set `set_`; por defecto, el padre), en paralelo"""
    obj = os.path.join(gen, "obj")
    os.makedirs(obj, exist_ok=True)
    fuentes = [os.path.join(gen, n) for n in sorted(os.listdir(gen)) if n == "dispatch.c" or re.fullmatch(r"code_\d\d\.c", n)]
    fuentes += FUENTES + CPS1RUN + [chasis.RECOMP] + del_juego(juego)
    incluir = []
    for d in INCLUIR + [gen]:
        incluir += ["-I", d]

    def una(par):
        i, fuente = par
        o = os.path.join(obj, "%03d.o" % i)
        # -w: el código generado trae etiquetas sin usar y otros avisos esperables
        c = subprocess.run([cc, "-std=c99", "-O1", "-w", "-D_CRT_SECURE_NO_WARNINGS", "-DCPS1_CON_RECOMP",
                            '-DCPS1_SET_RECOMP="%s"' % (set_ or juego)] + incluir + ["-c", "-o", o, fuente],
                           capture_output=True, encoding="utf-8", errors="replace")
        if c.returncode != 0:
            raise AssertionError(c.stderr)
        return o

    with concurrent.futures.ThreadPoolExecutor(os.cpu_count() or 4) as hilos:
        objetos = list(hilos.map(una, enumerate(fuentes)))
    c = ejecutar([cc, "-o", exe] + objetos + ([] if os.name == "nt" else ["-lm"]))
    if c.returncode != 0:
        raise AssertionError(c.stderr)
    return exe


class SinRom(unittest.TestCase):
    """El programa inventado: cada rutina es un caso del análisis, y las dos de RAM salen del reconocedor de la placa."""

    @classmethod
    def setUpClass(cls):
        cls.cc = compilador()
        if not cls.cc:
            raise unittest.SkipTest("sin compilador de C")
        cls.dir = tempfile.TemporaryDirectory()
        cls.recomp = construir_recomp(cls.cc, cls.dir.name, "sf2")

    @classmethod
    def tearDownClass(cls):
        cls.dir.cleanup()

    def construir(self, nombre, modifica=False, *extra, arma=False):
        imagen = os.path.join(self.dir.name, nombre + ".bin")
        with open(imagen, "wb") as f:
            f.write(programa.programa(modifica, arma))
        gen = os.path.join(self.dir.name, "gen-" + nombre)
        r = ejecutar([self.recomp, "--imagen", imagen, "-o", gen] + list(extra))
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        return r.stdout, imagen, construir_run(self.cc, gen, "sf2", os.path.join(self.dir.name, nombre + EXT))

    def validar(self, exe, imagen):
        r = ejecutar([exe, "--imagen", imagen, "--mode", "validate", "--frames", "120"], timeout=300)
        self.assertIn("sin diferencias en 120 fotogramas", r.stdout, r.stdout + r.stderr)
        self.assertNotIn("DIFERENCIA", r.stdout)
        return r

    def test_todo_el_programa_queda_recompilado_y_coincide_con_el_interprete(self):
        salida, imagen, exe = self.construir("programa")
        self.assertIn("código que el programa arma en RAM: $%06X (16 bytes)" % programa.RAM_1, salida)
        self.assertIn("código que el programa arma en RAM: $%06X (16 bytes)" % programa.RAM_2, salida)
        # la del bloque lleva una variable que cambia: solo se comprueban los bytes de cada función
        self.assertIn("código que el programa arma en RAM: $%06X (128 bytes)" % programa.BLOQUE, salida)
        r = self.validar(exe, imagen)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertIn(OK_G3, r.stdout)

    def test_si_la_rutina_en_ram_cambia_la_hace_el_interprete(self):
        # El programa reescribe una instrucción de la rutina después de armarla: el código traducido ya no vale
        _, imagen, exe = self.construir("modifica", True)
        r = self.validar(exe, imagen)
        self.assertEqual(r.returncode, 1, r.stdout + r.stderr)      # el criterio, no una diferencia
        self.assertRegex(r.stdout, r"Intérprete por motivo: \d+ RAM\n")
        self.assertIn("PENDIENTE", r.stdout)

    def test_la_rutina_que_se_arma_en_un_objeto_la_da_la_traza(self):
        salida, imagen, exe = self.construir("armada", arma=True)
        self.assertNotIn("$%06X" % (programa.ARMADA & 0xFFFFFF), salida)
        r = self.validar(exe, imagen)
        self.assertEqual(r.returncode, 1, r.stdout + r.stderr)          # la hace el intérprete
        self.assertNotIn("código que falta", r.stdout)
        traza = os.path.join(self.dir.name, "armada.trace")
        r = ejecutar([exe, "--imagen", imagen, "--mode", "interp", "--frames", "60", "--trace", traza])
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        with open(traza, encoding="ascii") as f:
            self.assertIn("RAM %08X " % programa.ARMADA + "".join("%08X" % x for x in programa.CODIGO_ARMADA), f.read().splitlines())
        salida, imagen, exe = self.construir("armada2", False, "--trace", traza, arma=True)
        self.assertIn("código que el programa arma en RAM: $%06X (16 bytes)" % (programa.ARMADA & 0xFFFFFF), salida)
        r = self.validar(exe, imagen)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertIn(OK_G3, r.stdout)

    def test_sin_las_heuristicas_el_criterio_falla_pero_nada_difiere(self):
        _, imagen, exe = self.construir("minimo", False, "--no-tables", "--no-spec")
        r = self.validar(exe, imagen)
        self.assertEqual(r.returncode, 1, r.stdout + r.stderr)
        self.assertIn("código que falta", r.stdout)


class ConRom(unittest.TestCase):
    """El flujo de la compuerta con los sets padre."""

    @classmethod
    def setUpClass(cls):
        cls.roms = os.environ.get("CPS1_ROMS")
        if not cls.roms:
            raise unittest.SkipTest("sin CPS1_ROMS")
        cc = compilador()
        if not cc:
            raise unittest.SkipTest("sin compilador de C")
        cls.dir = tempfile.TemporaryDirectory()
        cls.generador, cls.interprete, cls.recompilado, cls.salida = {}, {}, {}, {}
        for juego in juegos_en(3):
            carpeta = os.path.join(cls.dir.name, juego)
            os.mkdir(carpeta)
            roms = os.path.join(cls.roms, juego)
            cls.generador[juego] = construir_recomp(cc, carpeta, juego)
            cls.interprete[juego] = os.path.join(carpeta, juego + "run" + EXT)
            compilar(cc, cls.interprete[juego], CPS1RUN + del_juego(juego))
            traza = os.path.join(carpeta, "semilla1.trace")
            r = ejecutar([cls.interprete[juego], roms, "--frames", str(CUADROS), "--trace", traza])
            assert r.returncode == 0, r.stdout + r.stderr
            trazas = ["--trace", traza]
            if juego in ARMAN_EN_OBJETOS:
                trazas += ["--trace", cls.rutinas_de_la_ram(juego, roms, carpeta)]
            gen = os.path.join(carpeta, "gen")
            r = ejecutar([cls.generador[juego], roms, "-o", gen] + trazas)
            assert r.returncode == 0, r.stdout + r.stderr
            cls.salida[juego] = r.stdout
            cls.recompilado[juego] = construir_run(cc, gen, juego, os.path.join(carpeta, juego + "recompilado" + EXT))

    @classmethod
    def tearDownClass(cls):
        cls.dir.cleanup()

    @classmethod
    def rutinas_de_la_ram(cls, juego, roms, carpeta):
        """La traza de una partida larga, solo con sus rutinas de la RAM: lo que el análisis no vea en la ROM tiene que seguir saliendo."""
        traza = os.path.join(carpeta, "ram.trace")
        r = ejecutar([cls.interprete[juego], roms, "--frames", str(PARTIDA), "--trace", traza], timeout=600)
        assert r.returncode == 0, r.stdout + r.stderr
        with open(traza, encoding="ascii") as f:
            lineas = [x for x in f if x.startswith("RAM ")]
        assert lineas, "%s no corrió nada desde la RAM" % juego
        with open(traza, "w", encoding="ascii", newline="\n") as f:
            f.writelines(lineas)
        return traza

    def test_con_otras_semillas_no_queda_nada_al_interprete_y_nada_difiere(self):
        for juego in self.recompilado:
            for semilla in SEMILLAS:
                with self.subTest(set=juego, semilla=semilla):
                    r = ejecutar([self.recompilado[juego], os.path.join(self.roms, juego), "--mode", "validate", "--frames",
                                  str(CUADROS), "--seed", str(semilla)], timeout=600)
                    self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
                    self.assertIn("sin diferencias en %d fotogramas" % CUADROS, r.stdout)
                    self.assertIn(OK_G3, r.stdout)

    def test_sf2ce_tiene_sus_dos_rutinas_en_ram(self):
        if "sf2ce" not in self.salida:
            self.skipTest("sf2ce no está en CPS1_JUEGOS")
        self.assertIn("código que el programa arma en RAM: $910900 (80 bytes)", self.salida["sf2ce"])
        self.assertIn("código que el programa arma en RAM: $918900 (34 bytes)", self.salida["sf2ce"])

    def test_los_volcados_son_identicos_y_los_de_mame(self):
        mame = os.environ.get("MAME_EXE")
        rompath = os.environ.get("MAME_ROMPATH") or ";".join([os.path.join(self.roms, j) for j in JUEGOS] + [self.roms])
        oraculo = os.path.join(RAIZ, "tools", "oraculo", "oraculo.py")
        for juego in self.recompilado:
            with self.subTest(set=juego), tempfile.TemporaryDirectory() as d:
                roms = os.path.join(self.roms, juego)
                a, b, suyo = (os.path.join(d, n) for n in ("interp.txt", "recomp.txt", "mame.txt"))
                for exe, modo, ruta in ((self.interprete[juego], "interp", a), (self.recompilado[juego], "recomp", b)):
                    r = ejecutar([exe, roms, "--mode", modo, "--dump-frames", ruta, "--dump-samples", str(CUADROS)], timeout=600)
                    self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
                with open(a, "rb") as fa, open(b, "rb") as fb:
                    self.assertTrue(fa.read() == fb.read(), "el volcado del código recompilado no es el del intérprete")
                if not mame:
                    continue
                env = dict(os.environ, MAME_SALIDA=d.replace("\\", "/"), MAME_VOLCADO=suyo.replace("\\", "/"),
                           MAME_IRQS=str(CUADROS), MAME_JUEGO=juego, MAME_HASTA=str(3 * CUADROS + 600))
                m = mame_guardado.correr([mame, juego, "-rompath", rompath, "-video", "none", "-sound", "none", "-nothrottle",
                                          "-skip_gameinfo", "-autoboot_delay", "0", "-autoboot_script",
                                          os.path.join(PLACA, "mame", "volcado_cuadros.lua")], d, env, {juego}, 900)
                self.assertTrue(os.path.exists(suyo), m.stdout + m.stderr)
                c = ejecutar([sys.executable, oraculo, "comparar", suyo, b], env=dict(os.environ, PYTHONUTF8="1"))
                self.assertEqual(c.returncode, 0, c.stdout + c.stderr)
                self.assertIn("IGUALES", c.stdout)


class CadaSet(unittest.TestCase):
    """G6: el código recompilado de cada set de lucha, clones incluidos, juega una partida a dos igual que el intérprete y
    sin dejarle ninguna instrucción. La traza es la del arranque de ese set con la entrada de la ficha, como con los padres
    (sf2ce la necesita). Recompila 80 sets: solo corre con CPS1_CLONES=1."""

    def test_cada_set_recompilado_juega_como_el_interprete(self):
        roms = os.environ.get("CPS1_ROMS")
        cc = compilador()
        if os.environ.get("CPS1_CLONES") != "1" or not roms or not cc:
            self.skipTest("sin CPS1_CLONES=1, CPS1_ROMS o compilador de C")
        with tempfile.TemporaryDirectory() as d:
            sets = []
            for juego in GANA:          # los de lucha; los sets de Final Fight se recompilan jugando con --avanzar
                check, interprete = (os.path.join(d, juego + n + EXT) for n in ("check", "run"))
                compilar(cc, check, CPS1CHECK + del_juego(juego))
                compilar(cc, interprete, CPS1RUN + del_juego(juego))
                generador = construir_recomp(cc, d, juego)
                sets += [(juego, s, interprete, generador) for s in ejecutar([check, "--listar"]).stdout.split()
                         if s not in NO_ARRANCA]
            self.assertGreater(len(sets), 70)

            def uno(caso):
                juego, s, interprete, generador = caso
                carpeta = os.path.join(roms, juego)
                with tempfile.TemporaryDirectory(dir=d) as t:
                    gen, traza = os.path.join(t, "gen"), os.path.join(t, "arranque.trace")
                    r = ejecutar([interprete, carpeta, "--set", s, "--frames", str(CUADROS), "--trace", traza])
                    if r.returncode:
                        return r.stdout + r.stderr
                    r = ejecutar([generador, carpeta, "--set", s, "-o", gen, "--trace", traza])
                    if r.returncode:
                        return r.stdout + r.stderr
                    exe = construir_run(cc, gen, juego, os.path.join(t, s + EXT), s)
                    r = ejecutar([exe, carpeta, "--set", s, "--mode", "validate", "--frames", str(PARTIDA), "--pelear",
                                  "--jugadores", "2", "--seed", str(GANA[juego][0])], timeout=1200)
                    bien = not r.returncode and OK_G3 in r.stdout and "sin diferencias en %d fotogramas" % PARTIDA in r.stdout
                    return "" if bien else r.stdout[-2000:] + r.stderr[-2000:]

            with concurrent.futures.ThreadPoolExecutor(max(1, (os.cpu_count() or 4) // 4)) as hilos:
                for (_, s, _, _), falla in zip(sets, hilos.map(uno, sets)):
                    with self.subTest(set=s):
                        if falla:
                            self.fail(falla)


if __name__ == "__main__":
    unittest.main()
