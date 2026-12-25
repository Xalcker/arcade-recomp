"""La tabla del cargador de mijuego es la de su ficha. Lo demás de G1 a G5 (cargador, bus, E/S, arranque, vídeo y sonido contra MAME)
lo prueba placas/cps1/tests con todos los juegos de la placa. Las partidas de G6 van en test_mijuego_partida.py, como en
juegos/ffight/tests.

    python -m unittest discover -s juegos/mijuego/tests -p "test_*.py"
"""
import os
import sys
import unittest

JUEGO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(os.path.dirname(os.path.dirname(JUEGO)), "placas", "comun", "tests"))
import chasis  # noqa: E402


class Tabla(chasis.TablaDeLaFicha, unittest.TestCase):
    JUEGO, TABLA, N_SETS = JUEGO, "mijuego_sets.c", @N_SETS@
    LEIDAS = ("maincpu", "gfx", "audiocpu", "oki")


if __name__ == "__main__":
    unittest.main()
