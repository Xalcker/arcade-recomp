"""La tabla del cargador de ffight es la de su ficha. Lo demás de G1 (cargador, bus y 68000) se prueba en placas/cps1/tests.

    python -m unittest discover -s juegos/ffight/tests -p "test_*.py"
"""
import os
import sys
import unittest

JUEGO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(os.path.dirname(os.path.dirname(JUEGO)), "placas", "comun", "tests"))
import chasis  # noqa: E402


class Tabla(chasis.TablaDeLaFicha, unittest.TestCase):
    JUEGO, TABLA, N_SETS = JUEGO, "ffight_sets.c", 13
    LEIDAS = ("maincpu", "gfx", "audiocpu", "oki")


if __name__ == "__main__":
    unittest.main()
