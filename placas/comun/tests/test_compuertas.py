"""Las pruebas de lo que usan las de cada compuerta (compuertas.py) para correr varios sets a la vez. No hace falta ninguna ROM.

    python -m unittest discover -s placas/comun/tests -p "test_compuertas.py"
"""
import concurrent.futures
import subprocess
import tempfile
import threading
import time
import types
import unittest
from unittest import mock

import compuertas


def correr(trabajo, casos):
    """El resultado de una prueba que hace trabajo(set) con esos sets."""
    class Una(compuertas.Compuertas, unittest.TestCase):
        setUpClass = classmethod(lambda cls: None)

        def runTest(self):
            self.a_la_vez([{"set": s} for s in casos], lambda s: trabajo(self, s))
    resultado = unittest.TestResult()
    Una().run(resultado)
    return resultado


class ALaVez(unittest.TestCase):
    def test_corren_a_la_vez(self):
        juntos = threading.Barrier(3, timeout=20)       # se rompe si no llegan los tres
        with mock.patch.object(compuertas, "A_LA_VEZ", 3):
            r = correr(lambda _, s: juntos.wait(), "abc")
        self.assertTrue(r.wasSuccessful(), r.errors)

    def test_no_corren_mas_de_los_que_dice(self):
        candado, ahora, visto = threading.Lock(), [], []

        def trabajo(_, s):
            with candado:
                ahora.append(s)
                visto.append(len(ahora))
            time.sleep(0.02)
            with candado:
                ahora.remove(s)
        with mock.patch.object(compuertas, "A_LA_VEZ", 2):
            r = correr(trabajo, "abcdefgh")
        self.assertTrue(r.wasSuccessful(), r.errors)
        self.assertEqual((len(visto), max(visto)), (8, 2))

    def test_un_fallo_dice_de_que_set_es_y_los_demas_siguen(self):
        hechos = []

        def trabajo(prueba, s):
            hechos.append(s)
            if s == "b":
                prueba.assertEqual(1, 2, "no es igual")
            if s == "c":
                raise OSError("sin disco")
            if s == "d":
                prueba.skipTest("no toca")
        r = correr(trabajo, "abcde")
        self.assertFalse(r.wasSuccessful())
        self.assertEqual(sorted(hechos), list("abcde"))
        self.assertEqual([p.params["set"] for p, _ in r.failures], ["b"])
        self.assertIn("no es igual", r.failures[0][1])
        self.assertEqual([p.params["set"] for p, _ in r.errors], ["c"])
        self.assertIn("sin disco", r.errors[0][1])
        self.assertEqual([m for _, m in r.skipped], ["no toca"])


class PorTurnos(unittest.TestCase):
    def test_no_hay_dos_tandas_de_compilacion_a_la_vez(self):
        candado, ahora, mezcladas = threading.Lock(), [], []

        def ejecutar(*orden, **_):
            tanda = orden[-1].split("/")[0]             # la fuente dice de qué tanda es
            with candado:
                ahora.append(tanda)
                mezcladas.extend({frozenset(ahora)} if len(set(ahora)) > 1 else ())
            time.sleep(0.005)
            with candado:
                ahora.remove(tanda)
            return subprocess.CompletedProcess(orden, 0, "", "")
        with tempfile.TemporaryDirectory() as d, mock.patch.object(compuertas, "ejecutar", ejecutar), \
                mock.patch.object(compuertas.shutil, "which", lambda _: "cc"):
            c = compuertas.Compilador(types.SimpleNamespace(fuentes=["placa/0.c"], definir=[], incluir=[]), d)
            with concurrent.futures.ThreadPoolExecutor(4) as hilos:
                tandas = list(hilos.map(lambda t: c.objetos(["%d/%d.c" % (t, i) for i in range(10)]), range(4)))
        self.assertEqual(mezcladas, [])
        self.assertEqual(len({o for t in tandas for o in t} | set(c.placa)), 41)        # y ningún objeto pisa a otro


if __name__ == "__main__":
    unittest.main()
