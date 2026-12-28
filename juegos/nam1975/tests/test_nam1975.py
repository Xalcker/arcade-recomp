"""Las pruebas de NAM-1975: las de cada compuerta (placas/comun/tests/compuertas.py, que dice qué variables de entorno las activan), con lo
de la placa (placas/neogeo/tests/neogeo_compuertas.py).

    python -m unittest discover -s juegos/nam1975/tests -p "test_*.py"

Las comprobaciones en C de la placa están en placas/neogeo/tests/test_neogeo.c.
"""
import os
import sys
import unittest

JUEGO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(os.path.dirname(os.path.dirname(JUEGO)), "placas", "neogeo", "tests"))
import neogeo_compuertas  # noqa: E402


class Nam1975(neogeo_compuertas.NeoGeo, unittest.TestCase):
    JUEGO = JUEGO


if __name__ == "__main__":
    unittest.main()
