"""Las pruebas de Pengo: las de cada compuerta (placas/comun/tests/compuertas.py, que dice qué variables de entorno las activan) y
lo que solo tiene este juego.

    python -m unittest discover -s juegos/pengo/tests -p "test_*.py"
"""
import os
import sys
import unittest

JUEGO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(os.path.dirname(os.path.dirname(JUEGO)), "placas", "comun", "tests"))
import compuertas  # noqa: E402
import programa_al_azar  # noqa: E402


class Pengo(programa_al_azar.AlAzar, compuertas.Compuertas, unittest.TestCase):
    JUEGO = JUEGO
    # Los puertos y los interruptores, sus orillas, y donde no hay nada
    LECTURAS = "009000,00903e,009040,00907e,009080,0090be,0090c0,0090fe,009100,009800,00a000,00c000,00fffe"
    # Los ciclos, contra MAME: la IRQ, exacta; un toque, 10 antes, que es lo que tarda LD (nn),A en llegar a la escritura (aquí cyc
    # avanza al terminar la instrucción)
    CICLOS_IRQ, CICLOS_PERRO = {0}, {-10}
    # El programa inventado: la IRQ se abre y se reconoce en el latch (0x9040)
    PROGRAMA = dict(ram=0x8800, pila=0x8FF0, reconoce=((0x9040, 0), (0x9040, 1)), perro=0x9070, antes=((0x9040, 1),), vacio=0xA000)
    # El que escribe al azar: en las losetas, los sprites, dónde van y las cuatro salidas del latch que se ven, y en los registros del WSG
    SE_VE = ((0x8000, 0x800, 6), (0x8FF0, 0x10, 2), (0x9020, 0x10, 2), (0x9042, 2, 1), (0x9046, 2, 1))
    SE_OYE = ((0x9000, 0x20, 16), (0x9041, 1, 1))
    PERRO, SONIDO = 0x9070, 0x9041
    # Los mandos de la primera partida están grabados: pasa los dos primeros niveles sin perder una vida y ve el primer intermedio. Al
    # acabarse, y en las otras dos, los mueve la regla de la ficha. En la mesa, la pantalla se voltea para el jugador 2
    PARTIDA = os.path.join(JUEGO, "tests", "partida.txt")
    PARTIDAS = {
        "dos niveles": (("--jugar", "--partida", PARTIDA), {"MAME_ENTRADA": "jugar", "MAME_PARTIDA": PARTIDA}),
        "dos jugadores en la mesa": (("--jugar", "--jugadores", "2", "--mesa"),
                                     {"MAME_ENTRADA": "jugar", "MAME_JUGADORES": "2", "MAME_DIP": ":DSW1 04 00 04"}),
        "de nivel en nivel": (("--jugar", "--tableros"), {"MAME_ENTRADA": "jugar", "MAME_DIP": ":DSW1 20 20 00"}),
    }
    CUADROS_PARTIDA = 12000
    CON_DIPS = ("--jugar", "--jugadores", "2"), {"MAME_ENTRADA": "jugar", "MAME_JUGADORES": "2"}

    @compuertas.compuerta(6)
    def test_g6_la_partida_grabada_pasa_dos_niveles_sin_perder_una_vida(self):
        ram = os.path.join(self.tmp(), "ram.bin")
        self.correr(self.roms(), "--frames", 6400, "--ram-final", ram, *self.PARTIDAS["dos niveles"][0])
        with open(ram, "rb") as f:
            r = f.read()
        self.assertEqual((r[0x812], r[0x814]), (3, 3))      # el nivel y las vidas, en 0x8812 y 0x8814


if __name__ == "__main__":
    unittest.main()
