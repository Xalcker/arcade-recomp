"""Las pruebas de Woodpecker: las de cada compuerta (placas/comun/tests/compuertas.py, que dice qué variables de entorno las activan), con lo
que es igual en toda la placa (placas/namco-pacman/tests/pac_compuertas.py), y lo que solo tenga este juego.

    python -m unittest discover -s juegos/woodpeck/tests -p "test_*.py"
"""
import os
import sys
import unittest

JUEGO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(os.path.dirname(os.path.dirname(JUEGO)), "placas", "namco-pacman", "tests"))
import pac_compuertas  # noqa: E402


class Woodpeck(pac_compuertas.Pac, unittest.TestCase):
    JUEGO = JUEGO


if __name__ == "__main__":
    unittest.main()
