"""Las pruebas de Ponpoko: las de cada compuerta (placas/comun/tests/compuertas.py, que dice qué variables de entorno las activan), con lo
que es igual en toda la placa (placas/namco-pacman/tests/pac_compuertas.py), y lo que solo tiene este juego.

    python -m unittest discover -s juegos/ponpoko/tests -p "test_*.py"
"""
import os
import sys
import unittest

JUEGO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(os.path.dirname(os.path.dirname(JUEGO)), "placas", "namco-pacman", "tests"))
import pac_compuertas  # noqa: E402
from compuertas import compuerta  # noqa: E402


class Ponpoko(pac_compuertas.Pac, unittest.TestCase):
    JUEGO = JUEGO
    # Lo que hacen la palanca y el botón en la primera partida está grabado: pasa el primer nivel sin perder una vida. Al acabarse, y en la otra,
    # los mueve la regla de la ficha
    PARTIDA = os.path.join(JUEGO, "tests", "partida.txt")
    PARTIDAS = {
        "un nivel": (("--jugar", "--partida", PARTIDA), {"MAME_ENTRADA": "jugar", "MAME_PARTIDA": PARTIDA}),
        "dos jugadores": (("--jugar", "--jugadores", "2"), {"MAME_ENTRADA": "jugar", "MAME_JUGADORES": "2"}),
    }

    @compuerta(6)
    def test_g6_la_partida_grabada_pasa_un_nivel_sin_perder_una_vida(self):
        ram = os.path.join(self.tmp(), "ram.bin")
        self.correr(self.roms(), "--frames", 3100, "--ram-final", ram, *self.PARTIDAS["un nivel"][0])
        with open(ram, "rb") as f:
            r = f.read()
        self.assertEqual((r[0xC4E], r[0xC48]), (2, 4))      # el nivel, en 0x4C4E, y las vidas, en 0x4C48: las 3 y la que da el puntaje


if __name__ == "__main__":
    unittest.main()
