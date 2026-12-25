"""Las pruebas de @TITULO@: las de cada compuerta (placas/comun/tests/compuertas.py, que dice qué variables de entorno las activan) y
lo que solo tiene este juego.

    python -m unittest discover -s juegos/mijuego/tests -p "test_*.py"

Las comprobaciones en C de lo que es de la placa (protección, latches, un puerto raro...), si hacen falta, van en test_mijuego.c, que
se compila y corre solo; juegos/snowbros/tests/test_snowbros.c es el ejemplo.
"""
import os
import sys
import unittest

JUEGO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(os.path.dirname(os.path.dirname(JUEGO)), "placas", "comun", "tests"))
import compuertas  # noqa: E402


class Mijuego(compuertas.Compuertas, unittest.TestCase):
    JUEGO = JUEGO
    LECTURAS = "@LECTURAS@"     # POR COMPLETAR (G1): direcciones sin dispositivo, para medir qué da MAME ahí
    # G6; la primera es también la de G3
    PARTIDAS = {
        "todos los jugadores": (("--avanzar", "--jugadores", "@JUGADORES@"), {"MAME_ENTRADA": "avanzar", "MAME_JUGADORES": "@JUGADORES@"}),
        "un jugador": (("--avanzar",), {"MAME_ENTRADA": "avanzar"}),
    }
    # POR COMPLETAR (G3): el mapa de verdad. Es el del programa inventado con el que se prueba el código recompilado sin ROM
    PROGRAMA = dict(ram=@RAM_BASE@, pila=@RAM_BASE@ + 0x4000, desde=0x400, irqs={4: None}, perro=@PERRO@)


if __name__ == "__main__":
    unittest.main()
