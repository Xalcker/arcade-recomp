"""Pruebas de G3 y G7 de TMNT2 sin las ROM de ningún juego: un programa del 68000 escrito a mano (una «imagen sintética») que pasa
por el recompilador, el intérprete y el guardado de estado. Es lo que corre la integración continua, donde no hay ROM.

    python -m unittest discover -s juegos/tmnt2/tests -p "test_tmnt2_sintetico.py"

Hace falta un compilador de C (clang, gcc o cc); sin él se saltan.

El programa: habilita la IRQ de vblank y gira llamando a tres rutinas (cuentas con MULU, DIVU, ROL y DBF; escrituras a la paleta y a
la RAM de sprites; un despachador con tabla de saltos, como el de 0x036392 del juego), y en la IRQ cuenta, toca el watchdog y la
acusa. No usa el Z80 ni los chips de sonido (la imagen no trae programa de audio).
"""
import os
import re
import struct
import tempfile
import unittest

from test_tmnt2 import JUEGO, RAIZ, compilador, compilar, ejecutar, python_oraculo
from test_tmnt2_recomp import compilar_generado

TABLA = 0x800
RUTINAS = (0x740, 0x750, 0x760, 0x770)


def imagen():
    """La imagen cruda del programa, en el orden del bus (big-endian)"""
    rom = bytearray(0x900)

    def palabras(a, *w):
        for i, v in enumerate(w):
            struct.pack_into(">H", rom, a + 2 * i, v)

    def larga(a, v):
        struct.pack_into(">I", rom, a, v)

    larga(0, 0x00104B00)                       # SSP
    larga(4, 0x00000400)                       # PC
    for v in range(2, 64):
        larga(4 * v, 0x630)                    # lo que no se espera, a un RTE
    larga(0x70, 0x600)                         # autovector 28: la IRQ de nivel 4

    palabras(0x400,
             0x46FC, 0x2700,                   # move.w #$2700,sr
             0x4BF9, 0x0010, 0x4000,           # lea $104000.l,a5
             0x7E00,                           # moveq #0,d7
             0x4295,                           # clr.l (a5)
             0x42AD, 0x0004,                   # clr.l 4(a5)
             0x13FC, 0x0004, 0x0060, 0x3A00,   # move.b #4,$603A00.l      (habilita la IRQ de vblank)
             0x46FC, 0x2300)                   # move.w #$2300,sr
    palabras(0x41E,                            # el bucle
             0x4A79, 0x001C, 0x0400,           # tst.w $1C0400.l          (watchdog)
             0x6100, 0x02DA,                   # bsr.w $700
             0x3007,                           # move.w d7,d0
             0x0240, 0x0003,                   # andi.w #3,d0
             0x41F9, 0x0010, 0x4010,           # lea $104010.l,a0
             0x1140, 0x0005,                   # move.b d0,5(a0)
             0x4DF9, 0x0000, TABLA,            # lea tabla.l,a6
             0x4EB9, 0x0000, 0x0720,           # jsr $720.l               (el despachador)
             0x6100, 0x033A,                   # bsr.w $780
             0x5247,                           # addq.w #1,d7
             0x60D2)                           # bra.s $41E

    palabras(0x600,                            # la IRQ
             0x48E7, 0xC080,                   # movem.l d0-d1/a0,-(a7)
             0x5279, 0x0010, 0x4008,           # addq.w #1,$104008.l
             0x4A79, 0x001C, 0x0400,           # tst.w $1C0400.l
             0x13FC, 0x0000, 0x0060, 0x3A00,   # move.b #0,$603A00.l      (acusa)
             0x13FC, 0x0004, 0x0060, 0x3A00,   # move.b #4,$603A00.l
             0x4CDF, 0x0103,                   # movem.l (a7)+,d0-d1/a0
             0x4E73)                           # rte
    palabras(0x630, 0x4E73)                    # rte

    palabras(0x700,
             0x303C, 0x000F,                   # move.w #15,d0
             0x7200,                           # moveq #0,d1
             0xD247,                           # add.w d7,d1
             0xC2FC, 0x0029,                   # mulu.w #41,d1
             0x82FC, 0x0007,                   # divu.w #7,d1
             0xE359,                           # rol.w #1,d1
             0x51C8, 0xFFF2,                   # dbf d0,$706
             0x2B41, 0x0004,                   # move.l d1,4(a5)
             0x4E75)                           # rts
    palabras(0x720,                            # el despachador: la tabla llega en a6
             0x1028, 0x0005,                   # move.b 5(a0),d0
             0x4880,                           # ext.w d0
             0xE548,                           # lsl.w #2,d0
             0x2C76, 0x0000,                   # movea.l 0(a6,d0.w),a6
             0x4ED6)                           # jmp (a6)
    palabras(RUTINAS[0], 0x5255, 0x4E75)                                 # addq.w #1,(a5)
    palabras(RUTINAS[1], 0x06AD, 0x0000, 0x0003, 0x0004, 0x4E75)         # addi.l #3,4(a5)
    palabras(RUTINAS[2], 0x48E7, 0xC000, 0x4840, 0x4CDF, 0x0003, 0x4E75)  # movem.l d0-d1,-(a7) / swap d0 / movem.l (a7)+,d0-d1
    palabras(RUTINAS[3], 0x466D, 0x0002, 0x4E75)                         # not.w 2(a5)
    palabras(0x780,
             0x3007,                           # move.w d7,d0
             0x0240, 0x07FF,                   # andi.w #$7FF,d0
             0xD040,                           # add.w d0,d0
             0x43F9, 0x0014, 0x0000,           # lea $140000.l,a1
             0x3387, 0x0000,                   # move.w d7,0(a1,d0.w)     (paleta)
             0x43F9, 0x0018, 0x0000,           # lea $180000.l,a1
             0x3387, 0x0000,                   # move.w d7,0(a1,d0.w)     (sprites)
             0x4E75)                           # rts

    for i, r in enumerate(RUTINAS):
        larga(TABLA + 4 * i, r)
    larga(TABLA + 4 * len(RUTINAS), 0xFFFFFFFF)          # aquí acaba la tabla
    return bytes(rom)


class Sintetico(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.cc = compilador()
        if not cls.cc:
            raise unittest.SkipTest("sin compilador de C")
        cls.dir = tempfile.TemporaryDirectory()
        ext = ".exe" if os.name == "nt" else ""
        cls.imagen = os.path.join(cls.dir.name, "imagen.bin")
        with open(cls.imagen, "wb") as f:
            f.write(imagen())
        generador = os.path.join(cls.dir.name, "tmnt2recomp" + ext)
        cls.interprete = os.path.join(cls.dir.name, "tmnt2run" + ext)
        compilar(cls.cc, generador, os.path.join(JUEGO, "tools", "tmnt2recomp.c"), [os.path.join(RAIZ, "nucleos", "m68k", "m68k_dis.c")])
        compilar(cls.cc, cls.interprete, os.path.join(JUEGO, "tools", "tmnt2run.c"))
        gen = os.path.join(cls.dir.name, "gen")
        cls.generacion = ejecutar(generador, "--imagen", cls.imagen, "-o", gen, "-v")
        assert cls.generacion.returncode == 0, cls.generacion.stdout + cls.generacion.stderr
        cls.recompilado = os.path.join(cls.dir.name, "tmnt2run_recomp" + ext)
        compilar_generado(cls.cc, gen, cls.recompilado)

    @classmethod
    def tearDownClass(cls):
        cls.dir.cleanup()

    def ruta(self, nombre):
        return os.path.join(self.dir.name, "%s-%s" % (self.id().rsplit(".", 1)[-1], nombre))

    def correr(self, exe, *opciones):
        r = ejecutar(exe, "--imagen", self.imagen, *opciones)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        return r.stdout

    def leer(self, ruta):
        with open(ruta, "rb") as f:
            return f.read()

    def test_el_programa_corre_con_su_irq_y_su_watchdog(self):
        ram = self.ruta("ram.bin")
        salida = self.correr(self.interprete, "--frames", 600, "--ram-final", ram)
        irqs = int(re.search(r"IRQ de nivel 4: (\d+)", salida).group(1))
        self.assertGreater(irqs, 590)
        self.assertIn("reinicios por watchdog: 0", salida)
        self.assertNotIn("excepciones vector", salida.replace("excepciones vector 28:", ""))
        datos = self.leer(ram)                                   # la RAM de trabajo empieza en 0x104000
        self.assertEqual(struct.unpack_from(">H", datos, 8)[0], irqs, "el manejador cuenta las IRQ")
        self.assertGreater(struct.unpack_from(">H", datos, 0)[0], 100, "la primera rutina de la tabla se ejecuta")
        self.assertIn(datos[0x15], range(4), "el índice del despachador")

    def test_el_generador_ve_la_tabla_de_saltos(self):
        self.assertIn("tabla de punteros en $000800, 4 entradas", self.generacion.stdout)
        self.assertIn("imagen sin verificar", self.generacion.stdout)

    def test_el_codigo_recompilado_no_deja_nada_al_interprete_y_coincide_con_el(self):
        salida = self.correr(self.recompilado, "--mode", "recomp", "--frames", 600)
        self.assertRegex(salida, r"criterio de G3 .*: OK \(0 interpretadas, \d+ nativas\)")
        salida = self.correr(self.recompilado, "--mode", "validate", "--frames", 600)
        self.assertIn("sin diferencias en 600 fotogramas", salida)
        salida = self.correr(self.recompilado, "--mode", "validate", "--frames", 600, "--forzar-wd", 100)
        self.assertIn("reinicios por watchdog: 1\n", salida)
        self.assertIn("sin diferencias en 600 fotogramas", salida)

    def test_los_volcados_de_los_dos_caminos_son_iguales(self):
        a, b = self.ruta("interp.txt"), self.ruta("recomp.txt")
        self.correr(self.interprete, "--frames", 100000, "--dump-frames", a, "--dump-samples", 300)
        self.correr(self.recompilado, "--mode", "recomp", "--frames", 100000, "--dump-frames", b, "--dump-samples", 300)
        self.assertTrue(self.leer(a) == self.leer(b), "los volcados son distintos")
        v = python_oraculo("validar", b)
        self.assertEqual(v.returncode, 0, v.stdout + v.stderr)

    def test_cargar_un_estado_da_lo_mismo_que_seguir_sin_cargar(self):
        caminos = (("interp", self.interprete, ()), ("recomp", self.recompilado, ("--mode", "recomp")))
        medios = {}
        for nombre, exe, modo in caminos:
            with self.subTest(camino=nombre):
                entero, medio, seguido = (self.ruta("%s-%s.sav" % (nombre, n)) for n in ("entero", "medio", "seguido"))
                medios[nombre] = medio
                wav_entero, wav_seguido = self.ruta(nombre + "-entero.wav"), self.ruta(nombre + "-seguido.wav")
                ram_entera, ram_seguida = self.ruta(nombre + "-entero.ram"), self.ruta(nombre + "-seguido.ram")
                self.correr(exe, *modo, "--frames", 600, "--wav", wav_entero, "--ram-final", ram_entera, "--estado-guardar", entero)
                # el de en medio se guarda sin --wav: trae audio sin leer, que la corrida que lo carga no tiene que escribir
                antes = self.ruta(nombre + "-antes.wav")
                self.correr(exe, *modo, "--frames", 250, "--wav", antes)
                self.correr(exe, *modo, "--frames", 250, "--estado-guardar", medio)
                salida = self.correr(exe, *modo, "--estado-cargar", medio, "--frames", 600, "--wav", wav_seguido, "--ram-final",
                                     ram_seguida, "--estado-guardar", seguido)
                self.assertIn(": 600 fotogramas", salida)
                self.assertTrue(self.leer(ram_entera) == self.leer(ram_seguida), "la RAM de trabajo es distinta")
                self.assertTrue(self.leer(entero) == self.leer(seguido), "el estado al final es distinto")
                self.assertLess(os.path.getsize(entero), 100000)
                a, b = self.leer(wav_entero)[44:], self.leer(wav_seguido)[44:]
                self.assertGreater(len(b), 1000000)
                self.assertTrue(a == self.leer(antes)[44:] + b, "el audio desde la carga no es justo lo que le falta al de antes")
        # y el estado del intérprete sirve al código recompilado: desde él, los dos caminos siguen iguales
        salida = self.correr(self.recompilado, "--mode", "validate", "--estado-cargar", medios["interp"], "--frames", 600)
        self.assertIn("sin diferencias en 350 fotogramas", salida)

    def test_un_estado_de_otro_programa_o_danado_se_rechaza(self):
        estado = self.ruta("estado.sav")
        self.correr(self.interprete, "--frames", 20, "--estado-guardar", estado)
        otra = self.ruta("otra.bin")
        cambiada = bytearray(imagen())
        cambiada[0x8FE] = 1
        with open(otra, "wb") as f:
            f.write(cambiada)
        r = ejecutar(self.interprete, "--imagen", otra, "--estado-cargar", estado, "--frames", 30)
        self.assertEqual(r.returncode, 1, r.stdout)
        self.assertIn("otro set", r.stderr)
        datos = bytearray(self.leer(estado))
        datos[-1] ^= 1
        with open(estado, "wb") as f:
            f.write(datos)
        r = ejecutar(self.interprete, "--imagen", self.imagen, "--estado-cargar", estado, "--frames", 30)
        self.assertEqual(r.returncode, 1, r.stdout)
        self.assertIn("dañado", r.stderr)

    def test_una_imagen_que_no_sirve_se_rechaza(self):
        corta = self.ruta("corta.bin")
        with open(corta, "wb") as f:
            f.write(b"\x00" * 4)
        for ruta in (corta, os.path.join(self.dir.name, "no-existe.bin")):
            r = ejecutar(self.interprete, "--imagen", ruta, "--frames", 1)
            self.assertEqual(r.returncode, 1, r.stdout + r.stderr)
            self.assertIn("FALLA", r.stderr)
        self.assertEqual(ejecutar(self.interprete, "carpeta", "--imagen", self.imagen).returncode, 2)
        self.assertEqual(ejecutar(self.interprete, "--imagen", self.imagen, "--png", self.dir.name).returncode, 2)


if __name__ == "__main__":
    unittest.main()
