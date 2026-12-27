"""Las pruebas de cada compuerta con el juego que diga PAC_JUEGO: las que corre tools/alta/auto.py para darlo de alta (tools/automatico.py dice
cuáles). Son las de todos los juegos de la placa (pac_compuertas.py) y no saben nada de ninguno. Sin PAC_JUEGO no hay nada que correr: las de
cada juego están en su carpeta.

    PAC_JUEGO=ponpoko python -m unittest discover -s placas/namco-pacman/tests -p "test_pac_automaticos.py"

  <ID>_ROMS, MAME_EXE, MAME_ROMPATH y MAME_GUARDADO, como en placas/comun/tests/compuertas.py
  PAC_LARGA   fotogramas de cada partida larga contra MAME, con la que se cierra G6 (30000)
"""
import os
import sys
import unittest
import unittest.mock

AQUI = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, AQUI)
import pac_compuertas  # noqa: E402
from compuertas import compuerta  # noqa: E402

if os.environ.get("PAC_JUEGO"):
    class Automatico(pac_compuertas.Pac, unittest.TestCase):
        JUEGO = os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(AQUI))), "juegos", os.environ["PAC_JUEGO"])

        @compuerta(6)
        def test_g6_la_partida_larga_de_cada_set_es_la_de_mame(self):
            """La de los juegos hechos a mano se corre aparte, con CUADROS_PARTIDA."""
            with unittest.mock.patch.dict(os.environ, CUADROS_PARTIDA=os.environ.get("PAC_LARGA", "30000")):
                self.test_g6_las_partidas_son_las_de_mame()


if __name__ == "__main__":
    unittest.main()
