"""Las pruebas de Pac-Man: las de cada compuerta (placas/comun/tests/compuertas.py, que dice qué variables de entorno las activan) y lo
que solo tiene este juego.

    python -m unittest discover -s juegos/puckman/tests -p "test_*.py"
"""
import glob
import os
import sys
import unittest
from unittest import mock

JUEGO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(os.path.dirname(os.path.dirname(JUEGO)), "placas", "comun", "tests"))
import compuertas  # noqa: E402
import oraculo  # noqa: E402
import programa_al_azar  # noqa: E402


class PuckMan(compuertas.Compuertas, unittest.TestCase):
    JUEGO = JUEGO
    # Donde no hay ningún chip (0x4800), los puertos y los interruptores, y los espejos de todo eso
    LECTURAS = "004800,004bfe,006800,00c900,00e800,005000,005040,005080,0050c0,005100,007fc0,00ff80,00bffe"
    # Los ciclos, contra MAME: la IRQ, exacta; un toque, 10 antes, que es lo que tarda LD (nn),A en llegar a la escritura (aquí cyc
    # avanza al terminar la instrucción), o 7 si es el primer byte que apila la IRQ
    CICLOS_IRQ, CICLOS_PERRO = {0}, {-10, -7}
    # El programa inventado: la IRQ se abre y se reconoce en el latch (0x5000) y el vector, en IM 2, va por el puerto 0
    PROGRAMA = dict(ram=0x4C00, pila=0x4FC0, vector=(0x3FC, 0), reconoce=((0x5000, 0), (0x5000, 1)), perro=0x50C0,
                    antes=((0x5000, 1),), vacio=0x4800)
    # Lo que hace la palanca en la primera partida está grabado: pasa los dos primeros niveles sin perder una vida, y sigue el primer
    # intermedio. Al acabarse, y en las otras dos, la mueve la regla de la ficha. En la mesa, la pantalla se voltea para el jugador 2
    PARTIDA = os.path.join(JUEGO, "tests", "partida.txt")
    PARTIDAS = {
        "dos niveles": (("--jugar", "--partida", PARTIDA), {"MAME_ENTRADA": "jugar", "MAME_PARTIDA": PARTIDA}),
        "dos jugadores en la mesa": (("--jugar", "--jugadores", "2", "--mesa"),
                                     {"MAME_ENTRADA": "jugar", "MAME_JUGADORES": "2", "MAME_MESA": "1"}),
        "de nivel en nivel": (("--jugar", "--tableros"), {"MAME_ENTRADA": "jugar", "MAME_TABLEROS": "1"}),
    }
    CUADROS_PARTIDA = 12000

    @compuertas.compuerta(1)
    def test_g1_las_demas_regiones_de_cada_clon_son_las_de_mame(self):
        """Aquí son pequeñas, y hay piratas con chips más grandes de los que la placa ve solo una parte."""
        self.con_mame()
        for s in list(self.juego.sets)[1:]:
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

    def programa_como_en_mame(self, programa, cuadros, cada):
        """Corre un programa inventado en MAME y aquí, con los gráficos y las ondas del padre: las capturas y el WAV de cada uno."""
        self.con_mame()
        tmp = self.tmp()
        ruta, nuestras = os.path.join(tmp, "programa.bin"), os.path.join(tmp, "nuestras")
        with open(ruta, "wb") as f:
            f.write(programa)
        os.mkdir(nuestras)
        if not hasattr(type(self), "con_programa"):
            type(self).con_programa = self.compilador.programa(
                "con_programa", [self.juego.en("tools", "puckmanrun.c"), compuertas.chasis.RUN, self.juego.en("tests", "programa.c")],
                ["-Dpuckman_cargar_set=cargar_con_programa"])
        self.mame("puckman", "programa.lua", tmp, "-norotate", "-wavwrite", os.path.join(tmp, "mame.wav"), MAME_PROGRAMA=ruta,
                  MAME_CADA=cada, MAME_CUADROS=cuadros - 1)
        with mock.patch.dict(os.environ, MAME_PROGRAMA=ruta):
            self.correr(self.roms(), "--sin-entrada", "--frames", cuadros, "--png", nuestras, "--cada", cada, "--wav", os.path.join(tmp, "nuestro.wav"),
                        exe=self.con_programa)
        return oraculo.imagenes(os.path.join(tmp, "snap", "puckman"), nuestras, cada), os.path.join(tmp, "mame.wav"), os.path.join(tmp, "nuestro.wav")

    @compuertas.compuerta(4)
    def test_g4_un_programa_que_escribe_al_azar_se_ve_como_en_mame(self):
        """Sprites en cualquier sitio, el volteo, y escrituras a uno y otro lado del corte del cuadro.

        Con otra semilla puede salir algún cuadro distinto en una sola loseta: si la escritura cae en el mismo ciclo del corte, el
        redondeo de los tiempos de MAME decide si se ve (pasó en 4 de los 19 empates que se miraron). Aquí nunca se ve."""
        r, _, _ = self.programa_como_en_mame(programa_al_azar.programa(1, programa_al_azar.VIDEO), 200, 1)
        self.assertEqual(len(r["capturas"]), 200)
        self.assertTrue(r["iguales"], [(c["archivo"], c["distintos"], c["caja"]) for c in r["capturas"] if c["distintos"]][:8])

    @compuertas.compuerta(5)
    def test_g5_un_programa_que_escribe_al_azar_suena_como_en_mame(self):
        for semilla in (1, 2, 3):
            with self.subTest(semilla=semilla):
                _, a, b = self.programa_como_en_mame(programa_al_azar.programa(semilla, programa_al_azar.SONIDO), 1500, 500)
                self.audios_iguales(a, b)

    @compuertas.compuerta(6)
    def test_g6_la_partida_grabada_pasa_dos_niveles_sin_perder_una_vida(self):
        ram = os.path.join(self.tmp(), "ram.bin")
        self.correr(self.roms(), "--frames", 10700, "--ram-final", ram, *self.PARTIDAS["dos niveles"][0])
        with open(ram, "rb") as f:
            r = f.read()
        self.assertEqual((r[0xE13], r[0xE14]), (2, 3))      # los niveles pasados y las vidas, en 0x4E13 y 0x4E14


if __name__ == "__main__":
    unittest.main()
