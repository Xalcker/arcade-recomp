"""Los interruptores DIP de los juegos de CPS1, contra MAME: el set padre de cada uno juega tantas partidas cortas como hagan falta para que
cada valor del menú de la ventana salga al menos una vez (placas/comun/tests/interruptores.py), y el volcado, el audio y las capturas son
los de MAME. Entre ellas van la pantalla volteada, el mueble de mesa, el modo de prueba y las partidas de cuatro.

    python -m unittest discover -s placas/cps1/tests -p "test_cps1_interruptores.py"

  CPS1_ROMS, MAME_EXE, MAME_ROMPATH, MAME_GUARDADO y CPS1_JUEGOS, como en test_cps1.py
"""
import concurrent.futures
import os
import unittest

import test_cps1 as placa
import test_cps1_partida as partida
from test_cps1_automaticos import MODOS, jugadores_de

import interruptores

FOTOGRAMAS = 2500       # el Start es en el 1000


class ContraMame(partida.Comparador):
    juegos = tuple(placa.juegos_en(6))

    def test_cada_valor_del_menu_es_como_en_mame(self):
        casos = [(j, i, p) for j in self.juegos for i, p in enumerate(interruptores.partidas(j))]

        def uno(caso):
            juego, i, p = caso
            return self.comparar(juego, juego, FOTOGRAMAS, jugadores_de(juego)[juego], capturas=True, modo=MODOS[i % len(MODOS)], dips=p)

        with concurrent.futures.ThreadPoolExecutor(max(1, (os.cpu_count() or 2) // 2)) as hilos:
            for (juego, _, p), falla in zip(casos, hilos.map(uno, casos)):
                with self.subTest(juego=juego, interruptores=str(p)):
                    if falla:
                        self.fail(falla)


if __name__ == "__main__":
    unittest.main()
