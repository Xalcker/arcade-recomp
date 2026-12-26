"""Las pruebas de Double Dragon II: las de cada compuerta (placas/comun/tests/compuertas.py, que dice qué variables de entorno las activan) y lo que
solo tiene este juego.

    python -m unittest discover -s juegos/ddragon2/tests -p "test_*.py"

Las comprobaciones en C, de lo que no comparte con Double Dragon, están en test_ddragon2.c.
"""
import os
import sys
import unittest

JUEGO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(os.path.dirname(os.path.dirname(JUEGO)), "placas", "comun", "tests"))
import compuertas  # noqa: E402

DOS = ("--avanzar", "--jugadores", "2"), {"MAME_ENTRADA": "avanzar", "MAME_JUGADORES": "2"}


class DoubleDragon2(compuertas.Compuertas, unittest.TestCase):
    JUEGO = JUEGO
    PARTIDAS = {"dos jugadores": DOS}
    CUADROS_PARTIDA = CUADROS_LARGA = 21000     # vence al jefe del primer nivel cerca del 18 000
    # Las memorias y sus orillas, los huecos, los puertos, lo que solo se escribe, el banco y la parte fija. No, 0x380B-0x380F: leerlas pide algo
    LECTURAS = ("000000,000fff,001000,0017ff,001800,001fff,002800,002fff,003000,0037ff,003800,003801,003803,003804,003805,003807,003808,003809,"
                "00380a,003810,003bff,003c00,003dff,003e00,003fff,004000,007fff,008000,00ffff")
    # MAME anota la lectura del vector y aquí, el final de la entrada
    CICLOS_IRQ = {3}
    FOTOGRAMAS_TIEMPOS = 6000       # los tramos de los dos Z80 y del HD6309 tienen orillas que salen una vez en miles de cuadros
    # El programa inventado: la NMI, que suelta 0x380B, y la FIRQ, 0x380C. El bit 4 de 0x3808 detiene a la segunda CPU
    PROGRAMA = dict(ventana=(0x4000, 0x4000), puerto=(0x3808, 5, 0x10), ram=0, pila=0x0F00, rom=0x28000,
                    irqs={3: [(0x380B, 0)], 2: [(0x380C, 0)]}, antes=[(0x3808, 0x10)], vacio=0x3810)


if __name__ == "__main__":
    unittest.main()
