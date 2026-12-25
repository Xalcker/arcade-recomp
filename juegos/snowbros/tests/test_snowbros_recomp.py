"""Pruebas de G3 (recompilación) de Snow Bros.

    python -m unittest discover -s juegos/snowbros/tests -p "test_snowbros_recomp.py"

Siempre corren (hace falta clang, gcc o cc; sin compilador se saltan) con un programa inventado, sin nada de ningún juego:
tres manejadores de IRQ, un bucle con una subrutina y el perro guardián, que se deja de tocar para que reinicie. Se genera su
código, se compila con la placa y se compara con el intérprete. Con SNOWBROS_ROMS (la carpeta del set padre `snowbros`) se hace
con los 6 sets:

  1. `snowbrosrecomp --set S`: el código recompilado;
  2. `snowbrosrun --mode validate` con otra semilla: intérprete y recompilado iguales y 0 instrucciones interpretadas,
     con la entrada de la ficha y con una partida de dos jugadores (`--avanzar`);
  3. con el padre, los volcados del oráculo de los dos caminos, idénticos y, con MAME_EXE, iguales a los de MAME.

El código generado sale de tus ROMs: cada prueba lo escribe en una carpeta temporal (nunca dentro del repo) y lo borra.
"""
import concurrent.futures
import os
import re
import struct
import subprocess
import sys
import tempfile
import unittest

from test_snowbros import (FUENTES, INCLUIR, JUEGO, PARTIDA_NUESTRA, RAIZ, SETS, SNOWBROSRUN, audio_distinto, comparar_todo,
                           compilador, correr_mame, ejecutar, mame_y_carpeta, roms)

import chasis  # su carpeta ya la puso test_snowbros en sys.path

GEN = os.path.join(RAIZ, "nucleos", "m68k_gen")
M68K_DIS = os.path.join(RAIZ, "nucleos", "m68k", "m68k_dis.c")
EXT = ".exe" if os.name == "nt" else ""
SEMILLA = 7             # la de la comparación con MAME es la 1
CUADROS = 3000
PARTIDA_CUADROS = 12000
OK_G3 = "criterio de G3 (0 instrucciones interpretadas fuera del código generado): OK (0 interpretadas,"
TAM = 0x1000


def programa():
    """Un programa del 68000 inventado con el mapa de Snow Bros (RAM en 0x100000, IRQ de nivel 2, 3 y 4)."""
    m = bytearray(TAM)

    def w(pc, *palabras):
        for p in palabras:
            struct.pack_into(">H", m, pc, p & 0xFFFF)
            pc += 2
        return pc

    def largo(pc, v):
        return w(pc, v >> 16, v)

    largo(0, 0x103FFE)
    largo(4, 0x400)
    for nivel, manejador in ((2, 0x600), (3, 0x620), (4, 0xC0)):     # el de nivel 4, donde lo pone el juego
        largo((24 + nivel) * 4, manejador)
    for manejador, cuenta, ack in ((0x600, 0x100000, 0xA00000), (0x620, 0x100002, 0x900000), (0xC0, 0x100004, 0x800000)):
        pc = w(manejador, 0x5279)                                   # addq.w #1,cuenta
        pc = largo(pc, cuenta)
        pc = w(pc, 0x33C0)                                          # move.w d0,ack (reconoce la IRQ)
        pc = largo(pc, ack)
        w(pc, 0x4E73)                                               # rte

    pc = w(0x400, 0x46FC, 0x2000)                                   # move #$2000,sr
    bucle = pc
    pc = w(pc, 0x5279)                                              # addq.w #1,$100010
    pc = largo(pc, 0x100010)
    pc = w(pc, 0x6100, 0x500 - (pc + 2))                            # bsr.w $500
    pc = w(pc, 0x0C79, 150)                                         # cmpi.w #150,$100004
    pc = largo(pc, 0x100004)
    pc = w(pc, 0x6406)                                              # bcc.s +6: tras 150 IRQ de nivel 4 deja de tocar el perro
    pc = w(pc, 0x33C0)                                              # move.w d0,$200000
    pc = largo(pc, 0x200000)
    pc = w(pc, 0x4A79)                                              # tst.w $c00000 (sin dispositivo)
    pc = largo(pc, 0xC00000)
    w(pc, 0x6000 | ((bucle - (pc + 2)) & 0xFF))                     # bra.s bucle
    w(0x500, 0x0640, 0x0003, 0x4E75)                                # addi.w #3,d0 / rts
    return bytes(m)


def construir_recomp(cc, carpeta):
    exe = os.path.join(carpeta, "snowbrosrecomp" + EXT)
    cmd = [cc, "-std=c99", "-Wall", "-Wextra", "-O1", "-D_CRT_SECURE_NO_WARNINGS"]
    for d in INCLUIR + [GEN]:
        cmd += ["-I", d]
    cmd += ["-o", exe, os.path.join(JUEGO, "tools", "snowbrosrecomp.c"), os.path.join(GEN, "m68k_gen.c"), M68K_DIS]
    c = ejecutar(cmd[0], *cmd[1:], *FUENTES)
    if c.returncode != 0 or ("clang" in os.path.basename(cc) and c.stderr.strip()):
        raise AssertionError(c.stderr)
    return exe


def construir_run(cc, gen, exe, set_="snowbros"):
    """snowbrosrun con el código generado de `gen` (el del set `set_`), compilando en paralelo"""
    obj = os.path.join(gen, "obj")
    os.makedirs(obj, exist_ok=True)
    fuentes = [os.path.join(gen, n) for n in sorted(os.listdir(gen)) if n == "dispatch.c" or re.fullmatch(r"code_\d\d\.c", n)]
    fuentes += FUENTES + SNOWBROSRUN + [chasis.RECOMP]
    incluir = []
    for d in INCLUIR + [gen]:
        incluir += ["-I", d]

    def una(par):
        i, fuente = par
        o = os.path.join(obj, "%03d.o" % i)
        # -w: el código generado trae etiquetas sin usar y otros avisos esperables
        c = subprocess.run([cc, "-std=c99", "-O1", "-w", "-D_CRT_SECURE_NO_WARNINGS", "-DSNOWBROS_CON_RECOMP",
                            '-DSNOWBROS_SET_RECOMP="%s"' % set_] + incluir + ["-c", "-o", o, fuente],
                           capture_output=True, encoding="utf-8", errors="replace")
        if c.returncode != 0:
            raise AssertionError(c.stderr)
        return o

    with concurrent.futures.ThreadPoolExecutor(os.cpu_count() or 4) as hilos:
        objetos = list(hilos.map(una, enumerate(fuentes)))
    c = ejecutar(cc, "-o", exe, *objetos, *([] if os.name == "nt" else ["-lm"]))
    if c.returncode != 0:
        raise AssertionError(c.stderr)
    return exe


class Base(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.cc = compilador()
        if not cls.cc:
            raise unittest.SkipTest("sin compilador de C")
        cls.dir = tempfile.TemporaryDirectory()
        cls.recomp = construir_recomp(cls.cc, cls.dir.name)

    @classmethod
    def tearDownClass(cls):
        cls.dir.cleanup()


class SinRom(Base):
    """El programa inventado: las IRQ, el reinicio del perro guardián y la traza."""

    def construir(self, nombre, *extra):
        imagen = os.path.join(self.dir.name, nombre + ".bin")
        with open(imagen, "wb") as f:
            f.write(programa())
        gen = os.path.join(self.dir.name, "gen-" + nombre)
        r = ejecutar(self.recomp, "--imagen", imagen, "-o", gen, *extra)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        return imagen, construir_run(self.cc, gen, os.path.join(self.dir.name, nombre + EXT))

    def test_el_recompilado_coincide_con_el_interprete_hasta_tras_reiniciar(self):
        imagen, exe = self.construir("programa")
        r = ejecutar(exe, "--imagen", imagen, "--mode", "validate", "--frames", 400, "--sin-entrada", timeout=300)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertIn("sin diferencias en 400 fotogramas", r.stdout)
        self.assertIn(OK_G3, r.stdout)
        self.assertIn("reinicios_watchdog=1", r.stdout)       # pasó por el reinicio dentro del código generado
        volcados = []
        for modo in ("interp", "recomp"):
            ruta = os.path.join(self.dir.name, modo + ".txt")
            r = ejecutar(exe, "--imagen", imagen, "--mode", modo, "--frames", 400, "--dump-frames", ruta, timeout=300)
            self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
            with open(ruta, "rb") as f:
                volcados.append(f.read())
        self.assertIn(b"\nH 300 ", volcados[0])
        self.assertEqual(volcados[0], volcados[1])

    def test_la_traza_del_interprete_la_entiende_el_generador(self):
        imagen, exe = self.construir("con_traza", "--no-tables", "--no-spec")
        traza = os.path.join(self.dir.name, "programa.trace")
        r = ejecutar(exe, "--imagen", imagen, "--frames", 400, "--trace", traza, timeout=300)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        with open(traza, encoding="ascii") as f:
            lineas = f.read().split()
        self.assertIn("00:000400", lineas)
        self.assertTrue(all(re.fullmatch(r"00:[0-9A-F]{6}", x) for x in lineas))
        r = ejecutar(self.recomp, "--imagen", imagen, "-o", os.path.join(self.dir.name, "gen-traza2"), "--trace", traza)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)


class ConRoms(Base):
    """G3 con los 6 sets."""

    def construir_set(self, carpeta, s, donde):
        gen = os.path.join(donde, "gen")
        r = ejecutar(self.recomp, carpeta, "--set", s, "-o", gen)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        return construir_run(self.cc, gen, os.path.join(donde, "snowbrosrun" + EXT), s)

    def test_cada_set_recompilado_juega_como_el_interprete(self):
        carpeta = roms()
        for s in SETS:
            with self.subTest(set=s), tempfile.TemporaryDirectory() as tmp:
                exe = self.construir_set(carpeta, s, tmp)
                for cuadros, entrada in ((CUADROS, ()), (PARTIDA_CUADROS, PARTIDA_NUESTRA)):
                    r = ejecutar(exe, carpeta, "--set", s, "--mode", "validate", "--frames", cuadros, "--seed", SEMILLA,
                                 *entrada, timeout=900)
                    self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
                    self.assertIn("sin diferencias en %d fotogramas" % cuadros, r.stdout)
                    self.assertIn(OK_G3, r.stdout)

    def test_los_volcados_del_padre_son_los_mismos_y_los_de_mame(self):
        carpeta = roms()
        with tempfile.TemporaryDirectory() as tmp:
            exe = self.construir_set(carpeta, "snowbros", tmp)
            a, b = os.path.join(tmp, "interp.txt"), os.path.join(tmp, "recomp.txt")
            for modo, ruta in (("interp", a), ("recomp", b)):
                r = ejecutar(exe, carpeta, "--mode", modo, "--frames", 6300, "--dump-samples", 6000, "--dump-frames", ruta,
                             "--wav", ruta + ".wav", timeout=600)
                self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
            with open(a, "rb") as fa, open(b, "rb") as fb:
                self.assertTrue(fa.read() == fb.read(), "el volcado del recompilado no es el del intérprete")
            carpeta, mame, rompath = mame_y_carpeta(self)
            ref = os.path.join(tmp, "mame.txt")
            correr_mame(self, mame, rompath, "snowbros", "volcado_cuadros.lua", tmp,
                        {"MAME_VOLCADO": ref, "MAME_IRQS": "6000"}, ("-wavwrite", ref + ".wav"))
            comparar_todo(self, ref, b, 6000)
            self.assertEqual(audio_distinto(ref + ".wav", b + ".wav"), "")


if __name__ == "__main__":
    unittest.main()
