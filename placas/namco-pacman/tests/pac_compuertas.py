"""Lo que las pruebas de cada compuerta (placas/comun/tests/compuertas.py) necesitan saber de la placa de Pac-Man, igual para todos sus
juegos. El tests/test_<id>.py de cada uno hereda de Pac y pone lo suyo:

    class Pruebas(pac_compuertas.Pac, unittest.TestCase):
        JUEGO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
"""
import glob
import os
import re
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))), "comun", "tests"))
import compuertas  # noqa: E402
import programa_al_azar  # noqa: E402


class Pac(programa_al_azar.AlAzar, compuertas.Compuertas):
    # Donde no hay ningún chip (0x4800), los puertos y los interruptores, y los espejos de todo eso
    LECTURAS = "004800,004bfe,006800,00c900,00e800,005000,005040,005080,0050c0,005100,007fc0,00ff80,00bffe"
    # Los ciclos, contra MAME: la IRQ, exacta. Un toque al perro se anota aquí al empezar la instrucción, y en MAME, en el ciclo en que
    # escribe: 10 después con LD (nn),A, 7 con LD (HL),n, 4 con LD (HL),A, y 5 y 8 si es una IRQ que apila ahí el PC
    CICLOS_IRQ, CICLOS_PERRO = {0}, {-10, -8, -7, -5, -4}
    ARRANQUE = 600                  # hay juegos que revisan la memoria durante casi 500 fotogramas antes de abrir la IRQ
    # El programa inventado: la IRQ se abre y se reconoce en el latch (0x5000) y el vector, en IM 2, va por el puerto 0
    PROGRAMA = dict(ram=0x4C00, pila=0x4FC0, vector=(0x3FC, 0), reconoce=((0x5000, 0), (0x5000, 1)), perro=0x50C0,
                    antes=((0x5000, 1),), vacio=0x4800)
    # El que escribe al azar: en las losetas, los sprites, dónde van y el volteo, y en los registros del WSG
    SE_VE = ((0x4000, 0x800, 6), (0x4FF0, 0x10, 2), (0x5060, 0x10, 2), (0x5003, 1, 1))
    SE_OYE = ((0x5040, 0x20, 16), (0x5001, 1, 1))
    PERRO, SONIDO = 0x50C0, 0x5001
    PARTIDAS = {
        "un jugador": (("--jugar",), {"MAME_ENTRADA": "jugar"}),
        "dos jugadores": (("--jugar", "--jugadores", "2"), {"MAME_ENTRADA": "jugar", "MAME_JUGADORES": "2"}),
    }
    CUADROS_PARTIDA = 12000
    # La prueba de los mandos: con qué semillas (que no den lo mismo módulo 4 ni módulo 5), cada cuántos cuadros se mira y qué parte tiene que
    # cambiar
    SEMILLAS, CADA, SE_JUEGA = (1, 3), 100, 0.25

    @classmethod
    def setUpClass(cls):
        super().setUpClass()
        with open(cls.juego.en("src", cls.juego.id + "_juego.c"), encoding="utf-8") as f:
            texto = f.read()
        cls.AUTOMATICO = "Lo escribió placas/namco-pacman/tools/medir_juego.py" in texto
        otro = dict(re.findall(r"\.(\w+) = (\w+)", (re.findall(r"PacMapa MAPA = \{(.*?)\}", texto, re.S) or [""])[0]))
        if otro:                        # su mapa no es el de Pac-Man
            donde = {k: 0x5000 + int(v, 0) for k, v in otro.items() if v != "PAC_SIN_SALIDA"}
            # Si ninguna salida del latch hace algo, se escribe en una que no sirve para nada: tampoco aquí
            libre = next(a for a in range(0x5000, 0x5008) if a not in (donde["irq"], donde.get("altavoz"), donde.get("volteo")))
            nuevas = {0x5060: donde["sprites"], 0x5040: donde["sonido"], 0x5001: donde.get("altavoz", libre), 0x5003: donde.get("volteo", libre)}
            cls.SE_VE, cls.SE_OYE = (tuple((nuevas.get(x[0], x[0]), *x[1:]) for x in zonas) for zonas in (cls.SE_VE, cls.SE_OYE))
            cls.SONIDO = nuevas[0x5001]
            cls.PROGRAMA = dict(cls.PROGRAMA, reconoce=((donde["irq"], 0), (donde["irq"], 1)), antes=((donde["irq"], 1),))
        # La IRQ que cuenta como cuadro es la que entra con el vector del juego, si dice uno: el programa inventado usa el mismo
        cuadro = re.search(r"\.vector_cuadro = 0x(\w+)", re.search(r"PERFILES\[\] = \{\n(.*?)\n(?:    \{|\};)", texto, re.S).group(1))
        if cuadro:
            cls.PROGRAMA = dict(cls.PROGRAMA, vector=(0x300 | int(cuadro.group(1), 16), 0))
        if cls.AUTOMATICO:              # nadie miró qué parte de su código no se descubre sola: la dice la traza de una partida
            cls.CON_TRAZA = tuple(cls.juego.sets)

    @compuertas.compuerta(1)
    def test_g1_las_demas_regiones_de_cada_clon_son_las_de_mame(self):
        """Aquí son pequeñas, y hay piratas con chips más grandes de los que la placa ve solo una parte."""
        self.con_mame()
        for s in self.sets()[1:]:
            with self.subTest(set=s):
                tmp = self.tmp()
                de_mame, nuestro = os.path.join(tmp, "mame"), os.path.join(tmp, "nuestro")
                self.mame(s, "volcar_programa.lua", tmp, MAME_SALIDA=de_mame)
                self.correr(self.roms(), "--comprobar", "--set", s, "--volcar", nuestro)
                archivos = sorted(glob.glob(nuestro + ".*"))
                self.assertEqual(len(archivos), 4)
                for a in archivos:
                    with open(a, "rb") as f, open(de_mame + a[len(nuestro):], "rb") as g:
                        self.assertEqual(f.read(), g.read(), os.path.basename(a))

    @compuertas.compuerta(6)
    def test_g6_los_mandos_cambian_la_partida(self):
        """Que se esté jugando: con otra semilla, que solo cambia la palanca y el botón y no la moneda ni Start, la imagen es otra."""
        roms = self.roms()

        def capturas(s, semilla):
            carpeta = self.tmp()
            self.correr(roms, "--set", s, "--jugar", "--frames", 6000, "--seed", semilla, "--png", carpeta, "--cada", self.CADA)
            res = {}
            for n in sorted(os.listdir(carpeta)):
                with open(os.path.join(carpeta, n), "rb") as f:
                    res[n] = f.read()
            return res

        def comprobar(s):
            a, b = (capturas(s, semilla) for semilla in self.SEMILLAS)
            cambian = sum(a[n] != b[n] for n in a) / len(a)
            self.assertGreaterEqual(cambian, self.SE_JUEGA, "los mandos casi no cambian la imagen")
        self.a_la_vez([{"set": s} for s in self.sets()], comprobar)
