"""Pruebas de Sunset Riders que no necesitan ni ROM ni compilador: la tabla del cargador y los archivos de la carpeta.

    python -m unittest discover -s juegos/ssriders/tests -p "test_*.py"

Las pruebas en C (test_*.c, con y sin ROM) las corre ctest desde el CMakeLists.txt del juego.
"""
import os
import sys
import unittest

JUEGO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(os.path.dirname(os.path.dirname(JUEGO)), "placas", "comun", "tests"))
import chasis  # noqa: E402


class TablaDeSets(chasis.TablaDeLaFicha, unittest.TestCase):
    """La tabla del cargador es la de la ficha (la ficha es la fuente única; el cargador es C)."""
    JUEGO, TABLA, N_SETS = JUEGO, "kt2_sets.c", 13
    LEIDAS = ("maincpu", "audiocpu", "k052109", "k053245", "k053260", "eeprom")

    def test_son_11_archivos_por_set_y_solo_ssriderseaa_cambia_el_z80(self):
        sets, _ = chasis.leer_tabla(os.path.join(JUEGO, "src", "kt2_sets.c"))
        self.assertEqual({len(archivos) for archivos in sets.values()}, {11})
        z80 = {s: [n for n, *_ in archivos if n.endswith(".2f")] for s, archivos in sets.items()}
        self.assertEqual({s for s, n in z80.items() if n != ["064e01.2f"]}, {"ssriderseaa"})
        self.assertEqual(z80["ssriderseaa"], ["064eaa01.2f"])


class Archivos(unittest.TestCase):
    def test_finales_de_linea_lf_y_solo_texto(self):
        textos = {".c", ".h", ".py", ".lua", ".md", ".json"}
        for raiz, carpetas, nombres in os.walk(JUEGO):
            carpetas[:] = [c for c in carpetas if c not in ("__pycache__", "roms")]
            for n in nombres:
                if n != "CMakeLists.txt":
                    self.assertIn(os.path.splitext(n)[1], textos, "archivo que no es de texto en juegos/ssriders: %s" % n)
                with open(os.path.join(raiz, n), "rb") as f:
                    self.assertNotIn(b"\r", f.read(), os.path.join(raiz, n))


if __name__ == "__main__":
    unittest.main()
