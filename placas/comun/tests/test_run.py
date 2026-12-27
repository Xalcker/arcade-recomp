"""Pruebas del programa que corre un juego sin ventana (placas/comun/src/run.c), con una placa inventada (prueba/placa.c). Son las
mismas con un 68000 (Run) y con un Z80 (RunZ80); lo que cambia de una CPU a otra son los atributos de la clase.

    python -m unittest discover -s placas/comun/tests -p "test_run.py"

Hace falta un compilador de C (clang, gcc o cc); sin él se saltan.
"""
import hashlib
import os
import re
import shutil
import struct
import subprocess
import tempfile
import unittest
import wave
import zlib

import chasis
import compuertas

AQUI = os.path.dirname(os.path.abspath(__file__))
PLACA = os.path.join(AQUI, "prueba")
EXT = ".exe" if os.name == "nt" else ""
CUADROS = 20            # los que corre la placa si no se le dice


def programa():
    """Cuenta IRQ en 0x100000 y vueltas en 0x100010, copia el mando a 0x100012 y toca el perro guardián en cada vuelta."""
    m = bytearray(0x1000)

    def w(pc, *palabras):
        struct.pack_into(">%dH" % len(palabras), m, pc, *palabras)

    struct.pack_into(">II", m, 0, 0x101000, 0x100)
    struct.pack_into(">I", m, 28 * 4, 0x200)            # nivel 4
    struct.pack_into(">I", m, 26 * 4, 0x200)            # y 2, que solo lo usa el clon
    w(0x100, 0x46FC, 0x2000,                            # move #$2000,sr
      0x5279, 0x0010, 0x0010,                           # 104: addq.w #1,$100010
      0x33F9, 0x0020, 0x0000, 0x0010, 0x0012,           # move.w $200000,$100012
      0x33C0, 0x0030, 0x0000,                           # move.w d0,$300000
      0x60E8)                                           # bra.s 104
    w(0x200, 0x5279, 0x0010, 0x0000, 0x4E73)            # addq.w #1,$100000 / rte
    return bytes(m)


def programa_z80():
    """Lo mismo: cuenta en 0x4000 y en 0x4010, copia el mando a 0x4012 y toca el perro guardián."""
    m = bytearray(0x1000)

    def w(pc, codigo):
        m[pc:pc + len(bytes.fromhex(codigo))] = bytes.fromhex(codigo)

    w(0x00, "31 00 50  ED 56  FB")                      # ld sp,$5000 / im 1 / ei
    w(0x06, "2A 10 40  23  22 10 40")                   # 06: ld hl,($4010) / inc hl / ld ($4010),hl
    w(0x0D, "2A 00 50  22 12 40  32 02 50  18 EE")      # ld hl,($5000) / ld ($4012),hl / ld ($5002),a / jr 06
    w(0x38, "E5  2A 00 40  23  22 00 40  E1  FB  ED 4D")        # push hl / inc ($4000) / pop hl / ei / reti
    return bytes(m)


class Run(unittest.TestCase):
    OPCIONES, NUCLEOS, INCLUIR = (), ("bus/bus.c", "m68k/m68k.c", "m68k_irq/m68k_irq.c"), ("bus", "m68k", "m68k_irq", "m68k_placa")
    PROGRAMA = staticmethod(programa)
    NADA = struct.pack(">II", 0x101000, 0x100).ljust(0x100, b"\0") + bytes.fromhex("46FC2700 60FE")       # move #$2700,sr / bra.s *
    CPU, CHIP, NIVEL = "68000", "Motorola MC68000", 4
    ORDEN = "big"                       # el de los bytes de una palabra en la RAM
    RAM, UNO = 0x100000, 0x100001       # dónde empieza, y el byte bajo de la cuenta de IRQ
    ARRANCA = r"PC=000100 con SSP=101000"
    LEER = "000100,200000,fffffe", ("leer 000100 16=46fc 8=46\n", "leer 200000 16=0000 8=00\n")
    REGISTROS = r"PC=0001\w\w SR=20\d\d detenido=0"
    VECTOR = "000200"                   # como lo dice el volcado
    DEL_CLON = r"\A1 2 \d+ 000[0-9A-F]{3}\n2 4 \d+ 000[0-9A-F]{3}\n3 2 "       # con su nivel, porque tiene dos
    PC_DEL_PERRO = "0001[0-9A-F]{2}"
    PILAS = "prueba: pilas: supervisor 100FFA-101000, usuario FFFFFFFF-000000\n"
    TRAZA = ("000100", "000104", "00010A", "000114", "00011A", "000200", "000206")
    ROMPER = ("RAM de trabajo", "ciclos", "registros", "PC o SR", "IRQ pendiente o CPU detenido", "mando", "fotogramas",
              "accesos sin dispositivo", "excepciones", "perro guardián")

    @classmethod
    def setUpClass(cls):
        cc = shutil.which("clang") or shutil.which("gcc") or shutil.which("cc")
        if not cc:
            raise unittest.SkipTest("sin compilador de C")
        cls.dir = tempfile.TemporaryDirectory()
        d = cls.dir.name
        rom = cls.PROGRAMA()
        cls.roms, cls.imagen = os.path.join(d, "roms"), os.path.join(d, "imagen.bin")
        os.mkdir(cls.roms)
        for ruta in (os.path.join(cls.roms, "prueba.bin"), cls.imagen):
            with open(ruta, "wb") as f:
                f.write(rom)
        nucleos = [os.path.join(chasis.NUCLEOS, *n.split("/")) for n in cls.NUCLEOS]
        base = [cc, "-std=c99", "-Wall", "-Wextra", "-O1", "-D_CRT_SECURE_NO_WARNINGS", "-DPRUEBA_CRC=0x%08xu" % zlib.crc32(rom),
                '-DPRUEBA_SHA1="%s"' % hashlib.sha1(rom).hexdigest(), *cls.OPCIONES]
        for i in [PLACA] + chasis.INCLUIR + [os.path.join(chasis.NUCLEOS, n) for n in cls.INCLUIR]:
            base += ["-I", i]
        for nombre, extra in (("exe", ["-DPRUEBA_CON_RECOMP"]), ("sin_recomp", [])):
            exe = os.path.join(d, nombre + EXT)
            c = subprocess.run(base + extra + ["-o", exe, os.path.join(PLACA, "placa.c"), chasis.RUN] + nucleos + chasis.FUENTES,
                               capture_output=True, encoding="utf-8", errors="replace")
            if c.returncode or ("clang" in os.path.basename(cc) and c.stderr.strip()):
                raise AssertionError(c.stderr)
            setattr(cls, nombre, exe)

    @classmethod
    def tearDownClass(cls):
        cls.dir.cleanup()

    def setUp(self):
        self.t = tempfile.TemporaryDirectory()
        self.addCleanup(self.t.cleanup)

    def en(self, nombre):
        return os.path.join(self.t.name, nombre)

    def leer(self, nombre):
        with open(self.en(nombre), "rb") as f:
            return f.read()

    def pcm(self, nombre):
        with wave.open(self.en(nombre)) as w:
            self.assertEqual((w.getnchannels(), w.getsampwidth(), w.getframerate()), (2, 2, 6000))
            return w.readframes(w.getnframes())

    def correr(self, *args, exe=None, codigo=0, roms=True):
        r = subprocess.run([exe or self.exe] + ([self.roms] if roms else []) + [str(a) for a in args], capture_output=True,
                           encoding="utf-8", errors="replace", timeout=60)
        self.assertEqual(r.returncode, codigo, r.stdout + r.stderr)
        return r

    def palabra(self, ram, donde):
        return int.from_bytes(ram[donde:donde + 2], self.ORDEN)

    def test_la_ayuda_dice_todas_las_opciones(self):
        r = self.correr("--ayuda", roms=False)
        for o in ("--set NOMBRE", "--mode MODO", "--estado-cargar ARCHIVO", "--medir-watchdog ARCHIVO", "--pila", "--nvram ARCHIVO",
                  "--romper K", "--partida ARCHIVO", "--dip BANCO:MM:VV,...", "--describir", "--jugar", "la de la ficha", "uso: pruebarun CARPETA",
                  "el ciclo y el PC de cada IRQ que atiende el " + self.CPU):
            self.assertIn(o, r.stdout)
        self.assertEqual(r.stderr, "")

    def test_describir_dice_la_maquina_y_los_sets(self):
        r = self.correr("--describir", roms=False)
        self.assertEqual(r.stdout.splitlines(), [
            "prueba: imagen de 4x2, 60.000000 cuadros por segundo, audio a 6000 Hz",
            "  maincpu       120000 Hz  " + self.CHIP,
            "  ymsnd        3579545 Hz  YM2151 OPM",
            "  10 líneas por cuadro, vblank en la 0",
            "  IRQ de nivel %d en la línea 0, hasta que la CPU la atiende" % self.NIVEL,
            "  perro guardián de 1 s",
            "2 sets:",
            "  prueba       -         1990  jugadores: 2  botones: 1  Una prueba (World), Prueba",
            "  pruebaj      prueba    1991? jugadores: 4  botones: 3  Una prueba (Japan), Prueba"])

    def test_la_maquina_es_la_del_set_que_corre(self):
        """El clon tiene su propia máquina: otra frecuencia de audio y dos IRQ por cuadro."""
        self.correr("--set", "pruebaj", "--wav", self.en("j.wav"), "--medir-irq", self.en("j"))
        with wave.open(self.en("j.wav")) as w:
            self.assertEqual(w.getframerate(), 3000)
        self.assertRegex(self.leer("j").decode(), self.DEL_CLON)

    def test_lo_que_se_usa_mal_sale_con_2_y_dice_por_que(self):
        for args, dice in (
                (("--no-existe",), "opción desconocida: --no-existe"),
                (("otra_carpeta",), "argumento de más: otra_carpeta"),
                (("--imagen", self.imagen), "falta la CARPETA"),
                (("--frames",), "a --frames le falta su dato: N"),
                (("--frames", "1x"), "--frames: «1x» no es un número"),
                (("--frames", "0"), "cuentan desde 1"),
                (("--cada", "0"), "cuentan desde 1"),
                (("--dump-samples", "-1"), "cuentan desde 1"),
                (("--mode", "otro"), "--mode es interp, recomp o validate"),
                (("--jugar", "--otra"), "--jugar y --otra son dos entradas distintas"),
                (("--jugar", "--sin-entrada"), "--sin-entrada y --jugar se contradicen"),
                (("--jugadores", "2"), "--jugadores necesita otra"),
                (("--jugar", "--jugadores", "3"), "--jugadores va de 1 a 2 en prueba"),
                (("--jugar", "--jugadores", "5", "--set", "pruebaj"), "--jugadores va de 1 a 4 en pruebaj"),
                (("--binarios", self.t.name), "--binarios va con --dump-frames"),
                (("--programa", "x", "--mode", "recomp"), "--programa es del intérprete"),
                (("--mode", "recomp", "--trace", "x"), "son del intérprete"),
                (("--mode", "validate", "--pila"), "son del intérprete"),
                (("--mode", "validate", "--wav", "x"), "corre dos placas"),
                (("--mode", "validate", "--dump-frames", "x"), "corre dos placas"),
                (("--anotar-ram", "%X" % (self.RAM + 0x1000)), "--anotar-ram va de %06X a %06X" % (self.RAM, self.RAM + 0xFFF)),
                (("--todos",), "van con --comprobar"),
                (("--leer", "0"), "van con --comprobar"),
                (("--comprobar", "--todos", "--set", "prueba"), "--todos"),
                (("--comprobar", "--todos", "--volcar", "x"), "--todos"),
                (("--comprobar", "--instrucciones", "-1"), "--instrucciones cuenta desde 0"),
                (("--comprobar", "--leer", "10,xx"), "--leer es una lista de direcciones"),
                (("--seed", "13"), "con la semilla 13 no")):
            with self.subTest(args=args):
                r = self.correr(*args, codigo=2)
                self.assertIn(dice, r.stderr)
                self.assertIn("uso: pruebarun CARPETA [opciones]", r.stderr)
                self.assertEqual(r.stdout, "")
        self.assertIn("falta la CARPETA", self.correr(roms=False, codigo=2).stderr)
        for o in (("--png", "x"), ("--comprobar",)):
            self.assertIn("no va con --imagen", self.correr("--imagen", self.imagen, *o, roms=False, codigo=2).stderr)

    def test_lo_que_falla_sale_con_1_y_su_mensaje(self):
        no = self.en("no_existe/x")
        with open(self.en("nv3"), "wb") as f:
            f.write(b"\1\2\3")
        for args, dice in (
                (("--nvram", self.en("nv3")), "no se pudieron leer 4 bytes"),
                (("--set", "otro"), "otro"),
                (("--wav", no), "no se pudo crear"),
                (("--dump-frames", no), "no se pudo crear"),
                (("--trace", no), "no se pudo crear"),
                (("--medir-irq", no), "no se pudo crear"),
                (("--ram-final", no), "no se pudo escribir"),
                (("--estado-guardar", no), "no se pudo crear"),
                (("--estado-cargar", no), "no se pudo abrir"),
                (("--nvram", no), "no se pudo abrir"),
                (("--nvram", self.imagen), "tiene más de 4 bytes"),
                (("--set", "pruebaj", "--png", self.t.name), "ese set no tiene gráficos"),
                (("--mode", "recomp", "--set", "pruebaj"), "lleva el código recompilado de prueba, no el de pruebaj")):
            with self.subTest(args=args):
                self.assertRegex(self.correr(*args, codigo=1).stderr, "^FALLA: .*" + re.escape(dice))
        r = self.correr("--png", self.en("no_existe"), "--cada", 5, codigo=1)
        self.assertIn("no se pudo escribir", r.stderr)
        self.correr("--dump-frames", self.en("bien"))           # lo que falla al final no deja a medias lo demás
        self.correr("--dump-frames", self.en("v"), "--estado-guardar", no, "--trace", self.en("t"), codigo=1)
        self.assertEqual(self.leer("v"), self.leer("bien"))
        self.assertTrue(self.leer("t"))
        for modo in ("recomp", "validate"):
            r = self.correr("--mode", modo, exe=self.sin_recomp, codigo=1)
            self.assertIn("este pruebarun no trae el código recompilado (se compila con -DARCADE_ROMS=...)", r.stderr)

    def carpeta_con(self, programa):
        """Otra carpeta de ROM con ese programa."""
        os.mkdir(self.en("roms"))
        with open(self.en("roms/prueba.bin"), "wb") as f:
            f.write(programa)
        return self.en("roms")

    def test_comprobar_las_rom_de_un_set_y_lo_que_ve_la_cpu(self):
        direcciones, dice = self.LEER
        r = self.correr("--comprobar", "--volcar", self.en("v"), "--leer", direcciones, "--instrucciones", 1000)
        self.assertRegex(r.stdout, r"\Aprueba: 1 archivos correctos \(tamaño, CRC-32 y SHA-1\); el %s arranca en %s\n" % (self.CPU, self.ARRANCA))
        for linea in dice:
            self.assertIn(linea, r.stdout)
        self.assertRegex(r.stdout, r"\nprueba: 1000 instrucciones: PC=\w{6} .*accesos sin dispositivo: 0")
        self.assertEqual(self.leer("v.rom"), self.PROGRAMA())
        self.assertEqual(self.leer("v.nvram"), b"\xff" * 4)
        self.assertNotIn("fotogramas", r.stdout)

    def test_comprobar_todos_los_sets(self):
        # el vídeo de pruebaj falla, y una ROM mala también se dice por set
        r = self.correr("--comprobar", "--todos", codigo=1)
        self.assertIn("pruebaj: FALLA: ese set no tiene gráficos\n", r.stdout)
        self.assertTrue(r.stdout.endswith("1 de 2 sets correctos\n"), r.stdout)
        mala = bytearray(self.PROGRAMA())
        mala[0x800] = 1
        r = self.correr(self.carpeta_con(mala), "--comprobar", "--todos", roms=False, codigo=1)
        self.assertRegex(r.stdout, r"\Aprueba: FALLA: prueba\.bin: CRC-32 \w{8}, se esperaba \w{8} ")
        self.assertTrue(r.stdout.endswith("0 de 2 sets correctos\n"), r.stdout)
        r = self.correr(self.en("no_existe"), "--comprobar", roms=False, codigo=1)
        self.assertRegex(r.stdout, r"\Aprueba: FALLA: no se pudo abrir ")

    def test_corre_los_fotogramas_pedidos_con_la_entrada_que_toca(self):
        r = self.correr("--ram-final", self.en("ram"))
        self.assertRegex(r.stdout, r"prueba: 20 fotogramas, 40\d{3} ciclos del %s, %s, accesos sin dispositivo: 0 \(último 000000\)\n"
                                   r"prueba: interruptor 00\n$" % (self.CPU, self.REGISTROS))
        ram = self.leer("ram")
        self.assertEqual((len(ram), self.palabra(ram, 0x12)), (0x1000, 0x0113))  # el fotograma 19 con la semilla 1
        self.assertEqual(self.palabra(ram, 0), CUADROS - 1)
        for args, mando in ((("--frames", 7, "--seed", 2), 0x0206), (("--sin-entrada",), 0),
                            (("--jugar", "--jugadores", 2), 0x8213), (("--imagen", self.imagen), 0x0113)):
            with self.subTest(args=args):
                self.correr(*args, "--ram-final", self.en("ram"), roms="--imagen" not in args)
                self.assertEqual(self.palabra(self.leer("ram"), 0x12), mando)

    def test_otro_programa_con_lo_demas_del_set(self):
        self.correr("--ram-final", self.en("suyo"))
        self.correr("--programa", self.imagen, "--ram-final", self.en("ajeno"))
        self.assertEqual(self.leer("suyo"), self.leer("ajeno"))         # el mismo programa, desde un archivo
        with open(self.en("nada"), "wb") as f:
            f.write(self.NADA)
        self.correr("--programa", self.en("nada"), "--ram-final", self.en("ajeno"))
        self.assertEqual(self.leer("ajeno"), bytes(0x1000))
        self.assertIn("no se pudo abrir", self.correr("--programa", self.en("no"), codigo=1).stderr)

    def test_los_interruptores(self):
        for dado, queda in (("DSWA:0F:05", "05"), ("DSWA:0F:05,DSWA:C0:80", "85"), ("DSWA:0F:05,DSWA:03:02", "06")):
            self.assertIn("prueba: interruptor %s\n" % queda, self.correr("--frames", 1, "--dip", dado).stdout)
        self.assertIn("sin diferencias", self.correr("--frames", 5, "--mode", "validate", "--dip", "DSWA:0F:05").stdout)
        for malo in ("DSWB:0F:05", "DSWA:0F", "DSWA:0F:10", "DSWA:00:00", "DSWA:100:00", "DSWA:0F:05;", "DSWA:0F:05,", "x"):
            self.assertIn("--dip no entiende", self.correr("--dip", malo, codigo=1).stderr)

    def test_una_partida_grabada(self):
        """Una letra cada 8 fotogramas, y al acabarse, lo que haga la entrada sin ella."""
        def grabar(letras):
            with open(self.en("partida.txt"), "w", encoding="utf-8", newline="") as f:
                f.write(letras)
            return "--jugar", "--partida", self.en("partida.txt")

        for letras, mando in (("a.\r\nb\n", 0x4113), ("ab .", 0x4213), ("ab", 0x8113)):       # la del fotograma 19 es la tercera
            with self.subTest(letras=letras):
                self.correr(*grabar(letras), "--ram-final", self.en("ram"))
                self.assertEqual(self.palabra(self.leer("ram"), 0x12), mando)
        self.assertIn("la letra 3 no es una de «ab.»", self.correr(*grabar("abc"), codigo=1).stderr)
        self.assertIn("tiene más de 16384 letras", self.correr(*grabar("a" * 16385), codigo=1).stderr)
        self.assertIn("no se pudo abrir", self.correr("--jugar", "--partida", self.en("no"), codigo=1).stderr)

    def test_el_volcado_y_sus_binarios(self):
        os.mkdir(self.en("bin"))
        self.correr("--dump-frames", self.en("v.txt"), "--dump-samples", 5, "--binarios", self.en("bin"))
        v = self.leer("v.txt").decode()
        self.assertIn("# set prueba\n# emisor recomp pruebarun\n# irq main %s\n" % self.VECTOR, v)
        self.assertEqual(re.findall(r"^H (\d+)", v, re.M), ["1", "2", "3", "4", "5"])
        self.assertEqual(v.count("\nW "), 1)
        # la IRQ del fotograma 0 llega en el 1, y el volcado termina en la siguiente a la última pedida
        self.assertTrue(v.endswith("# fin cuadros 5 fotogramas 7\n"), v[-60:])
        self.assertEqual(sorted(os.listdir(self.en("bin"))), ["cuadro_%05d.bin" % i for i in range(1, 6)])
        # sin --frames, corre los que haga falta para las muestras pedidas
        self.correr("--dump-frames", self.en("v.txt"), "--dump-samples", 60)
        self.assertIn("\nH 60 ", self.leer("v.txt").decode())

    def test_las_medidas(self):
        r = self.correr("--medir-irq", self.en("i"), "--medir-watchdog", self.en("w"), "--pila", "--anotar-ram", "%06X" % self.UNO,
                        "--frames", 4)
        irq = [x.split() for x in self.leer("i").decode().splitlines()]
        self.assertEqual([x[0] for x in irq], ["1", "2", "3"])
        self.assertTrue(all(re.fullmatch(r"000[0-9A-F]{3}", x[2]) and 2000 * n <= int(x[1]) < 2000 * n + 100
                            for n, x in enumerate(irq, 1)), irq)
        self.assertRegex(self.leer("w").decode(), r"\A1 \d+ %s\n2 " % self.PC_DEL_PERRO)
        self.assertIn("ram %06X: fotograma 2: 01 -> 02\n" % self.UNO, r.stdout)
        self.assertIn(self.PILAS, r.stdout)
        self.otras_medidas(irq)

    def otras_medidas(self, irq):
        # este programa las mide al leer el vector, y el otro, al atenderlas: el mismo PC y unos ciclos antes
        self.correr("--medir-irq", self.en("j"), "--frames", 4, exe=self.sin_recomp)
        al_atender = [x.split() for x in self.leer("j").decode().splitlines()]
        self.assertEqual([x[2] for x in al_atender], [x[2] for x in irq])
        self.assertTrue(all(0 < int(b[1]) - int(a[1]) < 50 for a, b in zip(al_atender, irq)), (al_atender, irq))
        m = bytearray(programa())                       # la pila baja una vez y ya no vuelve arriba
        struct.pack_into(">I", m, 4, 0x300)
        struct.pack_into(">4H", m, 0x300, 0x4E71, 0x598F, 0x6000, 0x0100 - 0x306 & 0xFFFF)     # nop / subq.l #4,sp / bra 100
        with open(self.en("baja.bin"), "wb") as f:
            f.write(m)
        r = self.correr("--imagen", self.en("baja.bin"), "--pila", roms=False)
        self.assertIn("imagen: pilas: supervisor 100FF6-101000, ", r.stdout)

    def test_la_traza_son_las_instrucciones_de_la_rom(self):
        self.correr("--trace", self.en("t"))
        self.assertEqual(self.leer("t").decode().splitlines(), ["00:" + x for x in self.TRAZA])

    def test_el_audio_las_capturas_y_la_memoria_que_se_conserva(self):
        with open(self.en("nv"), "wb") as f:
            f.write(b"\x01\x02\x03\x04")
        os.mkdir(self.en("png"))
        r = self.correr("--wav", self.en("a.wav"), "--png", self.en("png"), "--cada", 5, "--nvram", self.en("nv"), "--nvram-salida",
                        self.en("nv2"))
        a = struct.unpack("<4020h", self.pcm("a.wav"))          # 100 muestras por fotograma y las 10 de terminar
        self.assertEqual((a[2], a[3], a[2 * 1500]), (1, 1, 500))
        self.assertIn("audio: 2010 muestras (0.34 s)", r.stdout)
        self.assertEqual(sorted(os.listdir(self.en("png"))), ["cuadro_%05d.png" % k for k in (5, 10, 15, 20)])
        self.assertEqual(self.leer("nv2").hex(), "33020304")

    def test_seguir_desde_un_estado_da_lo_mismo_que_no_parar(self):
        self.correr("--wav", self.en("todo.wav"), "--ram-final", self.en("todo.ram"), "--dump-frames", self.en("todo.txt"))
        self.correr("--estado-guardar", self.en("todo.est"), "--wav", self.en("x.wav"))
        self.correr("--frames", 8, "--wav", self.en("antes.wav"), "--estado-guardar", self.en("e"))
        self.correr("--wav", self.en("despues.wav"), "--ram-final", self.en("ram"), "--estado-cargar", self.en("e"))
        r = self.correr("--wav", self.en("x.wav"), "--estado-cargar", self.en("e"), "--estado-guardar", self.en("fin.est"))
        self.assertIn("prueba: 20 fotogramas", r.stdout)
        self.assertEqual(self.pcm("antes.wav") + self.pcm("despues.wav"), self.pcm("todo.wav"))
        self.assertEqual(self.leer("ram"), self.leer("todo.ram"))
        self.assertEqual(self.leer("fin.est"), self.leer("todo.est"))
        # si el estado trae audio sin leer (se guardó sin --wav), no entra en el archivo: ya sonó
        self.correr("--frames", 8, "--estado-guardar", self.en("lleno"))
        self.correr("--wav", self.en("x.wav"), "--estado-cargar", self.en("lleno"))
        self.assertEqual(self.pcm("x.wav"), self.pcm("despues.wav"))

    def test_el_codigo_recompilado(self):
        ok = "criterio de G3 (0 instrucciones interpretadas fuera del código generado): OK (0 interpretadas, "
        r = self.correr("--mode", "recomp", "--ram-final", self.en("r"))
        self.assertIn(ok, r.stdout)
        self.correr("--ram-final", self.en("i"))
        self.assertEqual(self.leer("r"), self.leer("i"))
        r = self.correr("--mode", "validate")
        self.assertIn(ok, r.stdout)
        self.assertIn("prueba: sin diferencias en 20 fotogramas entre el intérprete y el código recompilado", r.stdout)
        # validate deja probar otro set: si el código no es el suyo, lo dice al separarse
        self.correr("--mode", "validate", "--set", "pruebaj")
        for i, que in enumerate(self.ROMPER):
            with self.subTest(que=que):
                r = self.correr("--mode", "validate", "--romper", 6, "--romper-que", i, codigo=1)
                self.assertRegex(r.stdout, "^DIFERENCIA en el fotograma 6: " + que +
                                 r" \(intérprete PC=\w{6}, recompilado PC=\w{6}\)\n$")
        for modo in ("recomp", "validate"):
            r = self.correr("--mode", modo, "--interpretar", codigo=1)
            self.assertRegex(r.stdout, r"criterio de G3 .*: PENDIENTE \(\d+ interpretadas, 0 nativas\)\nprimer código que falta: \$000104\n")

    def test_una_excepcion_que_no_se_espera_se_dice_y_cuenta_como_fallo(self):
        m = bytearray(programa())
        struct.pack_into(">I", m, 4 * 4, 0x300)         # el vector de instrucción ilegal
        struct.pack_into(">HH", m, 0x100, 0x4AFC, 0x4E71)       # illegal, y sigue en 104
        struct.pack_into(">I", m, 33 * 4, 0x300)        # los TRAP son del juego: no cuentan
        struct.pack_into(">HH", m, 0x11A, 0x4E41, 0x60E6)
        struct.pack_into(">HH", m, 0x300, 0x54AF, 0x0002)       # addq.l #2,2(sp)
        struct.pack_into(">H", m, 0x304, 0x4E73)
        with open(self.en("mala.bin"), "wb") as f:
            f.write(m)
        r = self.correr("--imagen", self.en("mala.bin"), roms=False, codigo=1)
        self.assertEqual(re.findall(r"^imagen: excepciones vector (\d+): \d+$", r.stdout, re.M), ["4"], r.stdout)


class RunZ80(Run):
    OPCIONES = ("-DPLACA_CPU_Z80",)
    NUCLEOS, INCLUIR = ("bus_z80/bus_z80.c", "z80/z80.c"), ("bus_z80", "z80", "z80_placa", "m68k")      # m68k, por metrica.h
    PROGRAMA = staticmethod(programa_z80)
    NADA = bytes.fromhex("F3 18FE").ljust(8, b"\0")     # di / jr *
    CPU, CHIP, NIVEL = "Z80", "Zilog Z80", 1
    ORDEN = "little"
    RAM, UNO = 0x4000, 0x4000
    ARRANCA = "PC=0000"
    LEER = "000000,005000,00fffe", ("leer 000000 16=0031 8=31\n", "leer 005000 16=0000 8=00\n")
    REGISTROS = r"PC=00\w\w SP=\w{4} IM=1"
    VECTOR = "0038"
    DEL_CLON = r"\A1 \d+ 0000[0-9A-F]{2}\n2 \d+ 0000[0-9A-F]{2}\n3 "       # las dos son la INT
    PC_DEL_PERRO = "000013"
    PILAS = "prueba: pila: 4FFC-5000\n"
    TRAZA = tuple("%06X" % a for a in (0x00, 0x03, 0x05, 0x06, 0x09, 0x0A, 0x0D, 0x10, 0x13, 0x16, 0x38, 0x39, 0x3C, 0x3D, 0x40, 0x41, 0x42))
    ROMPER = ("RAM de trabajo", "ciclos", "registros", "PC", "IRQ pendiente o HALT", "mando", "fotogramas", "accesos sin dispositivo",
              "registros", "perro guardián")
    test_una_excepcion_que_no_se_espera_se_dice_y_cuenta_como_fallo = None         # el Z80 no tiene

    def otras_medidas(self, irq):
        self.correr("--medir-irq", self.en("j"), "--frames", 4, exe=self.sin_recomp)
        self.assertEqual([x.split() for x in self.leer("j").decode().splitlines()], irq)
        pcs = {int(x, 16) for x in self.TRAZA}
        self.assertTrue(all(int(x[2], 16) in pcs for x in irq), "no es el PC que quedó en la pila: %s" % irq)

    def test_im_2_y_un_halt_que_espera(self):
        """El vector lo pone el programa por el puerto 0, y en HALT cada IRQ lo despierta una vez."""
        m = bytearray(0x1000)
        inicio = bytes.fromhex("31 00 50  3E 03 ED 47  3E F0 D3 00  ED 5E  FB  76  2A 10 40 23 22 10 40  32 02 50  18 F3")
        m[0:len(inicio)] = inicio               # ld sp / ld i,3 / out (0),$F0 / im 2 / ei / 0E: halt / inc ($4010) / perro / jr 0E
        m[0x38:0x3A] = b"\x18\xFE"              # si entrara por aquí, no saldría
        m[0x3F0:0x3F2] = b"\x00\x04"
        manejador = bytes.fromhex("E5 2A 00 40 23 22 00 40 E1 FB ED 4D")
        m[0x400:0x400 + len(manejador)] = manejador
        with open(self.en("im2.bin"), "wb") as f:
            f.write(m)
        r = self.correr("--imagen", self.en("im2.bin"), "--ram-final", self.en("ram"), "--medir-irq", self.en("i"), roms=False)
        ram = self.leer("ram")
        self.assertEqual((self.palabra(ram, 0), self.palabra(ram, 0x10)), (CUADROS - 1, CUADROS - 1), r.stdout)
        self.assertRegex(r.stdout, r" IM=2 en HALT, accesos sin dispositivo: 0 ")
        irq = [x.split() for x in self.leer("i").decode().splitlines()]
        self.assertEqual({x[2] for x in irq}, {"00000F"})        # la que sigue al HALT
        # la línea cae en el ciclo de antes (la pizca del planificador), se ve al acabar una vuelta de 4 ciclos del HALT y la entrada dura 19
        self.assertTrue(all(0 <= int(x[1]) - 19 - (2000 * n - 1) < 4 for n, x in enumerate(irq, 1)), irq)

    def test_el_programa_inventado_de_las_compuertas(self):
        """compuertas.programa_z80, que cada juego corre con su código recompilado: aquí, que hace lo que dice en IM 1 y en IM 2."""
        for vector, modo in ((None, 1), ((0x3F0, 0), 2)):
            with self.subTest(modo=modo):
                with open(self.en("inventado.bin"), "wb") as f:
                    f.write(compuertas.programa_z80(ram=0x4000, pila=0x5000, vector=vector, perro=0x5002, antes=((0x4020, 0x5A),), vacio=0x6000))
                r = self.correr("--imagen", self.en("inventado.bin"), "--ram-final", self.en("ram"), "--medir-watchdog", self.en("w"), roms=False)
                ram = self.leer("ram")
                self.assertEqual((self.palabra(ram, 0), ram[0x20]), (CUADROS - 1, 0x5A), r.stdout)
                vueltas = self.palabra(ram, 0x10)
                self.assertGreater(vueltas, 200)
                self.assertRegex(r.stdout, r" SP=5000 IM=%d, accesos sin dispositivo: (%d|%d) \(último 006000\)" % (modo, vueltas, vueltas - 1))
                self.assertIn(len(self.leer("w").splitlines()), (vueltas, vueltas - 1))


if __name__ == "__main__":
    unittest.main()
