"""Las pruebas de Double Dragon: las de cada compuerta (placas/comun/tests/compuertas.py, que dice qué variables de entorno las activan) y lo que
solo tiene este juego.

    python -m unittest discover -s juegos/ddragon/tests -p "test_*.py"

Las comprobaciones en C de la placa están en test_ddragon.c.
"""
import os
import sys
import unittest

JUEGO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(os.path.dirname(os.path.dirname(JUEGO)), "placas", "comun", "tests"))
import compuertas  # noqa: E402

DOS = ("--avanzar", "--jugadores", "2"), {"MAME_ENTRADA": "avanzar", "MAME_JUGADORES": "2"}


class DoubleDragon(compuertas.Compuertas, unittest.TestCase):
    JUEGO = JUEGO
    PARTIDAS = {"dos jugadores": DOS}
    CUADROS_PARTIDA = 12000         # pasa al segundo nivel cerca del 9500
    # Las memorias y sus orillas, los huecos, los puertos, lo que solo se escribe, el banco y la parte fija. No, 0x380B-0x380F: leerlas pide algo
    LECTURAS = ("000000,000fff,001000,0011ff,001200,0013ff,001400,0017ff,001800,001fff,002800,002fff,003000,0037ff,003800,003801,003803,003804,"
                "003805,003807,003808,003809,00380a,003810,003fff,004000,007fff,008000,00ffff")
    # MAME anota la lectura del vector y aquí, el final de la entrada
    CICLOS_IRQ = {3}
    CUADROS_CLON = 1500             # en los dos japoneses, el primer sonido llega en el fotograma 786
    # El programa inventado: la NMI, que suelta 0x380B, y la FIRQ, 0x380C. El bit 4 de 0x3808 detiene a la segunda CPU
    PROGRAMA = dict(ventana=(0x4000, 0x4000), puerto=(0x3808, 5, 0x10), ram=0, pila=0x0F00, rom=0x28000,
                    irqs={3: [(0x380B, 0)], 2: [(0x380C, 0)]}, antes=[(0x3808, 0x10)], vacio=0x1400)

    @compuertas.compuerta(4)
    def test_g4_la_pantalla_volteada_es_la_de_mame(self):
        guion = os.path.join(self.tmp(), "volteada.lua")
        captura = os.path.join(JUEGO, "mame", "captura.lua").replace(os.sep, "/")
        with open(guion, "w", encoding="utf-8", newline="\n") as f:
            f.write("for _, c in pairs(manager.machine.ioport.ports[':DSW0'].fields) do\n"
                    "  if c.mask == 0x80 then c.user_value = 0 end\nend\ndofile([[%s]])\n" % captura)
        self.capturas_como_mame("ddragon", 3000, 100, ("--dsw0", "7F"), guion=guion)


if __name__ == "__main__":
    unittest.main()
