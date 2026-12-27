"""Las pruebas de Snow Bros: las de cada compuerta (placas/comun/tests/compuertas.py, que dice qué variables de entorno las activan)
y lo que solo tiene este juego.

    python -m unittest discover -s juegos/snowbros/tests -p "test_*.py"

Las comprobaciones en C de la placa (bus, E/S, IRQ, perro guardián, volcado del oráculo...) están en test_snowbros.c.
"""
import os
import sys
import unittest

JUEGO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(os.path.dirname(os.path.dirname(JUEGO)), "placas", "comun", "tests"))
import compuertas  # noqa: E402


class SnowBros(compuertas.Compuertas, unittest.TestCase):
    JUEGO = JUEGO
    LECTURAS = "040000,080000,104000,400002,500006,c00000,fffffe"       # en todas, MAME da 0
    # Caminan, saltan y disparan. Con DSW2 = BF son invulnerables y llegan más lejos
    PARTIDAS = {
        "dos jugadores invulnerables": (("--avanzar", "--jugadores", "2", "--dsw2", "BF"),
                                        {"MAME_ENTRADA": "avanzar", "MAME_JUGADORES": "2", "MAME_DSW2": "BF"}),
        "dos jugadores": (("--avanzar", "--jugadores", "2"), {"MAME_ENTRADA": "avanzar", "MAME_JUGADORES": "2"}),
    }
    CON_DIPS = PARTIDAS["dos jugadores"]
    PROGRAMA = dict(ram=0x100000, pila=0x103FFE, desde=0x400, irqs={4: 0x800000, 3: 0x900000, 2: 0xA00000}, perro=0x200000,
                    manejadores={4: 0xC0}, vacio=0xC00000)      # el de nivel 4 está donde lo pone el juego: entre los vectores

    def test_g2_las_tres_irq_se_atienden_en_cada_cuadro(self):
        self.assertRegex(self.correr(self.roms(), "--frames", 800), r"irq nivel 4 (\d+), nivel 3 \1, nivel 2 \1\b")

    def test_g4_la_pantalla_volteada_es_la_de_mame(self):
        guion = os.path.join(self.tmp(), "volteada.lua")
        captura = os.path.join(JUEGO, "mame", "captura.lua").replace(os.sep, "/")
        with open(guion, "w", encoding="utf-8", newline="\n") as f:
            f.write("for _, c in pairs(manager.machine.ioport.ports[':DSW1'].fields) do\n"
                    "  if c.mask == 0x02 then c.user_value = 0 end\nend\ndofile([[%s]])\n" % captura)
        self.capturas_como_mame("snowbros", 3000, 100, ("--dsw1", "FC"), guion=guion)


if __name__ == "__main__":
    unittest.main()
