"""Las pruebas de TMNT2: las de cada compuerta (placas/comun/tests/compuertas.py, que dice qué variables de entorno las activan) y lo que
solo tiene este juego.

    python -m unittest discover -s juegos/tmnt2/tests -p "test_*.py"

Las comprobaciones en C de la placa y de la protección están en test_tmnt2.c.
"""
import os
import sys
import unittest

JUEGO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(os.path.dirname(os.path.dirname(JUEGO)), "placas", "comun", "tests"))
import compuertas  # noqa: E402


class Tmnt2(compuertas.Compuertas, unittest.TestCase):
    JUEGO = JUEGO
    # Sin dispositivo o de solo escritura: en todas, MAME da 0. La ROM solo llena la mitad de su ventana
    LECTURAS = ("080000,0ffffe,100000,103ffe,108000,150000,184000,1c0010,1c0104,1c0200,1c0300,1c0600,1c0800,1c0810,5a0020,5c0604,5c0700,"
                "604000,800000,fffffe")
    # Parte de lo que hacen los enemigos está en tablas de dos o tres punteros entre datos (0x042B3E en el padre), que el análisis no ve
    CON_TRAZA = ("tmnt2", "tmht22pe", "tmht24pe", "tmnt22pu", "tmnt24pu", "tmnt2a", "tmnt2o")
    PARTIDAS = {
        "un jugador": (("--avanzar",), {"MAME_ENTRADA": "avanzar"}),
        "cuatro, al azar": (("--juego", "--jugadores", "4"), {"MAME_ENTRADA": "azar", "MAME_JUGADORES": "4"}),
    }
    PROGRAMA = dict(ram=0x104000, pila=0x104B00, desde=0x400, irqs={4: [(0x603A00, 0), (0x603A00, 4)]}, perro=0x1C0400, vacio=0x200000,
                    antes=[(0x603A00, 4)])                      # el K052109 deja pasar la IRQ

    def test_g4_las_36_variantes_de_atenuado_y_sombra_son_las_de_mame(self):
        self.capturas_como_mame("tmnt2", 1860, 10, ("--variantes",), guion="variantes.lua", desde=1500)

    def test_g6_cada_set_completa_el_primer_nivel(self):
        """0x104095 de la RAM es el número de nivel: 0 el primero, con su jefe Baxter, y 1 el segundo. En MAME cambia en el cuadro 24 500."""
        roms = self.roms()
        for s in self.sets():
            for cuadros, nivel in ((20000, 0), (30000, 1))[s != "tmnt2":]:
                with self.subTest(set=s, cuadros=cuadros):
                    ram = os.path.join(self.tmp(), "ram.bin")
                    self.sin_reinicios(self.correr(roms, "--set", s, "--frames", cuadros, "--avanzar", "--jugadores",
                                                   1 if s == "tmnt2" else self.juego.sets[s]["jugadores"], "--ram-final", ram))
                    with open(ram, "rb") as f:
                        self.assertEqual(f.read()[0x95], nivel)


if __name__ == "__main__":
    unittest.main()
