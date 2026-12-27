"""Las pruebas de Pac-Man: las de cada compuerta (placas/comun/tests/compuertas.py, que dice qué variables de entorno las activan), con lo que
es igual en toda la placa (placas/namco-pacman/tests/pac_compuertas.py), y lo que solo tiene este juego.

    python -m unittest discover -s juegos/puckman/tests -p "test_*.py"
"""
import os
import sys
import unittest

JUEGO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(os.path.dirname(os.path.dirname(JUEGO)), "placas", "namco-pacman", "tests"))
import pac_compuertas  # noqa: E402
from compuertas import compuerta  # noqa: E402


class PuckMan(pac_compuertas.Pac, unittest.TestCase):
    JUEGO = JUEGO
    # Al perro lo toca siempre con LD (nn),A, o con el primer byte que apila la IRQ
    CICLOS_PERRO = {-10, -7}
    # Lo que hace la palanca en la primera partida está grabado: pasa los dos primeros niveles sin perder una vida, y sigue el primer
    # intermedio. Al acabarse, y en las otras dos, la mueve la regla de la ficha. En la mesa, la pantalla se voltea para el jugador 2
    PARTIDA = os.path.join(JUEGO, "tests", "partida.txt")
    PARTIDAS = {
        "dos niveles": (("--jugar", "--partida", PARTIDA), {"MAME_ENTRADA": "jugar", "MAME_PARTIDA": PARTIDA}),
        "dos jugadores en la mesa": (("--jugar", "--jugadores", "2", "--mesa"),
                                     {"MAME_ENTRADA": "jugar", "MAME_JUGADORES": "2", "MAME_MESA": "1"}),
        "de nivel en nivel": (("--jugar", "--tableros"), {"MAME_ENTRADA": "jugar", "MAME_TABLEROS": "1"}),
    }
    CON_DIPS = ("--jugar", "--jugadores", "2"), {"MAME_ENTRADA": "jugar", "MAME_JUGADORES": "2"}

    @compuerta(6)
    def test_g6_la_partida_grabada_pasa_dos_niveles_sin_perder_una_vida(self):
        ram = os.path.join(self.tmp(), "ram.bin")
        self.correr(self.roms(), "--frames", 10700, "--ram-final", ram, *self.PARTIDAS["dos niveles"][0])
        with open(ram, "rb") as f:
            r = f.read()
        self.assertEqual((r[0xE13], r[0xE14]), (2, 3))      # los niveles pasados y las vidas, en 0x4E13 y 0x4E14


if __name__ == "__main__":
    unittest.main()
