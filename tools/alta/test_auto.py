"""Pruebas de auto.py sin MAME ni ROM: el veredicto de cada set y cómo se anota lo que falla.

    python -m unittest discover -s tools/alta -p "test_auto.py"
"""
import collections
import datetime
import os
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import auto  # noqa: E402

Compuerta = collections.namedtuple("Compuerta", "nombre pruebas contra_mame")
COMPUERTAS = [Compuerta("G1 CPU y ROM", ["t"], ["test_como_mame"]), Compuerta("G6 Partida", ["t"], [])]


def resultados(g1=(), g6=(), g0=()):
    return {"G0 Ficha": {"fallos": list(g0)}, "G1 CPU y ROM": {"fallos": list(g1)}, "G6 Partida": {"fallos": list(g6)}}


class Veredictos(unittest.TestCase):
    def test_sin_fallos_todos_son_buenos(self):
        self.assertEqual(auto.veredictos(["a", "b"], COMPUERTAS, resultados()), {"a": auto.BUENO, "b": auto.BUENO})

    def test_lo_que_solo_difiere_de_mame_deja_el_set_imperfecto(self):
        res = auto.veredictos(["a", "b"], COMPUERTAS, resultados([{"prueba": "t.C.test_como_mame", "set": "b", "texto": ""}]))
        self.assertEqual(res, {"a": auto.BUENO, "b": auto.IMPERFECTO})

    def test_gana_el_peor(self):
        res = auto.veredictos(["a"], COMPUERTAS, resultados([{"prueba": "t.C.test_como_mame", "set": "a", "texto": ""}],
                                                            [{"prueba": "t.C.test_se_juega", "set": "a", "texto": ""}]))
        self.assertEqual(res, {"a": auto.NO_FUNCIONA})

    def test_una_ficha_que_no_cumple_no_es_buena(self):
        res = auto.veredictos(["a"], COMPUERTAS, resultados(g0=[{"prueba": "validar_juego.py", "texto": ""}]))
        self.assertEqual(res, {"a": auto.IMPERFECTO})

    def test_un_fallo_sin_set_es_de_todos(self):
        res = auto.veredictos(["a", "b"], COMPUERTAS, resultados([{"prueba": "setUpClass (t.C)", "texto": "no compila"}]))
        self.assertEqual(set(res.values()), {auto.NO_FUNCIONA})


class Estado(unittest.TestCase):
    def filas(self, **fallos):
        nombres = ["G0 Ficha", "G1 CPU y ROM", "G2 Arranque", "G3 Recompilación", "G4 Vídeo + G5 Sonido", "G6 Partida", "G7 Cierre"]
        return auto.filas_de("a", {n: {"corridas": 2, "saltadas": [], "fallos": fallos.get(n[:2], [])} for n in nombres}, 3, "2026-12-26")

    def test_todo_bien(self):
        self.assertEqual({f[0] for f in self.filas().values()}, {"hecha"})

    def test_lo_que_sigue_a_una_que_falla_no_se_cierra(self):
        texto = "A: C:\\x\\audio.txt\nEventos W audio: iguales\nPRIMERA DIVERGENCIA: cuadro 0, flujo W main\n"
        filas = self.filas(G2=[{"prueba": "t", "set": "b", "texto": texto}])
        self.assertEqual([f[0] for f in filas.values()], ["hecha"] * 2 + ["en curso"] * 6)
        self.assertEqual(filas["G2 Arranque"][4], "Falla en b. Lo primero: PRIMERA DIVERGENCIA: cuadro 0, flujo W main")
        self.assertEqual(filas["G3 Recompilación"][4], "Pasa sus 2 pruebas; espera a G2 Arranque")

    def test_cumple_lo_que_pide_validar_juego(self):
        import validar_juego
        for filas in (self.filas(), self.filas(G3=[{"prueba": "t", "texto": "x | y"}])):
            lineas = ["| Compuerta | Estado | Evidencia (comando y resultado) | Fecha | PR | Pendiente o acotado |"]
            lineas += ["| %s |" % " | ".join([g] + [c.replace("|", "/") for c in f]) for g, f in filas.items()]
            inf = validar_juego.Informe()
            validar_juego.comprobar_estado("\n".join(lineas), inf, datetime.date(2026, 12, 26))
            self.assertEqual(inf.errores, [])


class Hijo(unittest.TestCase):
    PRUEBA = """import unittest
class C(unittest.TestCase):
    def test_a(self):
        for s in "ab":
            with self.subTest(set=s, modo="x"):
                self.assertEqual(s, "a")
    def test_b(self):
        self.skipTest("sin ROM")
class D(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        raise AssertionError("no compila")
    def test_c(self):
        pass
"""

    def test_los_fallos_llevan_su_set(self):
        with tempfile.TemporaryDirectory() as d:
            with open(os.path.join(d, "test_inventada.py"), "w", encoding="utf-8") as f:
                f.write(self.PRUEBA)
            res = auto.probar(d, ["test_inventada.C", "test_inventada.D"], dict(os.environ, PYTHONUTF8="1"))
        self.assertEqual(res["saltadas"], ["sin ROM"])
        self.assertEqual([(f.get("set"), f.get("modo")) for f in res["fallos"]], [("b", "x"), (None, None), (None, None)])
        self.assertIn("no compila", res["fallos"][1]["texto"])
        self.assertEqual(res["fallos"][2]["texto"], "se saltó: sin ROM")

    def test_si_el_hijo_no_llega_a_correr_es_un_fallo(self):
        with tempfile.TemporaryDirectory() as d:
            res = auto.probar(d, ["test_que_no_esta"], dict(os.environ, PYTHONUTF8="1"))
        self.assertEqual(len(res["fallos"]), 1)


if __name__ == "__main__":
    unittest.main()
