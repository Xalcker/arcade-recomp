"""Las pruebas de Sunset Riders: las de cada compuerta (placas/comun/tests/compuertas.py, que dice qué variables de entorno las activan) y
lo que solo tiene este juego.

    python -m unittest discover -s juegos/ssriders/tests -p "test_*.py"

Las comprobaciones en C de la placa y de la protección (test_*.c) las corre ctest desde el CMakeLists.txt del juego.
"""
import os
import sys
import unittest

JUEGO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(os.path.dirname(os.path.dirname(JUEGO)), "placas", "comun", "tests"))
import compuertas  # noqa: E402


class SunsetRiders(compuertas.Compuertas, unittest.TestCase):
    JUEGO = JUEGO
    # Sin dispositivo o de solo escritura: en todas, MAME da 0
    LECTURAS = ("0c0000,0ffffe,100000,103ffe,108000,150000,184000,1c0010,1c0104,1c0200,1c0300,1c0600,1c0802,1c0810,5a0020,5c0604,5c0700,"
                "604000,800000,fffffe")
    PARTIDAS = {
        "un jugador": (("--juego",), {"MAME_ENTRADA": "juego"}),
        "cuatro, rodeando obstáculos": (("--juego2", "--jugadores", "4"), {"MAME_ENTRADA": "juego2", "MAME_JUGADORES": "4"}),
    }
    PROGRAMA = dict(ram=0x104000, pila=0x104E00, desde=0x400, irqs={4: [(0x603A00, 0), (0x603A00, 4)]}, perro=0x1C0400, vacio=0x200000,
                    antes=[(0x603A00, 4)])                      # el K052109 deja pasar la IRQ

    def test_g4_las_36_variantes_de_atenuado_y_sombra_son_las_de_mame(self):
        self.capturas_como_mame("ssriders", 1860, 10, ("--variantes",), guion="variantes.lua", desde=1500)

    def test_g6_cada_set_completa_el_primer_nivel(self):
        """0x104300 de la RAM es el número de nivel: 0 el primero, con Simon Greedwell al final, y 1 el segundo."""
        roms = self.roms()
        for s in self.sets():
            for cuadros, nivel in ((18000, 0), (30000, 1))[s != "ssriders":]:
                with self.subTest(set=s, cuadros=cuadros):
                    ram = os.path.join(self.tmp(), "ram.bin")
                    self.sin_reinicios(self.correr(roms, "--set", s, "--frames", cuadros, "--pasar", "--ram-final", ram))
                    with open(ram, "rb") as f:
                        self.assertEqual(f.read()[0x300], nivel)

    def test_g6_el_primer_nivel_con_su_jefe_es_el_de_mame(self):
        self.con_mame()
        self.como_mame("ssriders", 30000, ("--pasar",), {"MAME_ENTRADA": "pasar"})


if __name__ == "__main__":
    unittest.main()
