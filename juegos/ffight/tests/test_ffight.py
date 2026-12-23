"""La tabla del cargador de ffight es la de su ficha. Lo demás de G1 (cargador, bus y 68000) se prueba en placas/cps1/tests.

    python -m unittest discover -s juegos/ffight/tests -p "test_*.py"
"""
import os
import re
import sys
import unittest

JUEGO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
RAIZ = os.path.dirname(os.path.dirname(JUEGO))
sys.path.insert(0, os.path.join(RAIZ, "tools", "alta"))
import comun  # noqa: E402

ID = os.path.basename(JUEGO)


class Tabla(unittest.TestCase):
    def test_los_sets_de_la_tabla_son_los_de_la_ficha(self):
        with open(os.path.join(JUEGO, "ficha.md"), encoding="utf-8") as f:
            _, _, sets, errores = comun.parsear_ficha(f.read())
        self.assertEqual(errores, [])
        with open(os.path.join(JUEGO, "src", ID + "_sets.c"), encoding="utf-8") as f:
            texto = f.read()
        tabla = re.findall(r'^    \{ "([a-z0-9_]+)", t_', texto, re.MULTILINE)
        self.assertEqual(tabla[0], ID)
        self.assertEqual(sorted(tabla), sorted(sets))

        for s in tabla:
            filas = re.search(r"static const Cps1Trozo t_%s\[\] = \{\n(.*?)\n\};" % s, texto, re.DOTALL).group(1)
            pedidos = set(re.findall(r'\{ "([^"]+)", [^,]+, 0x([0-9a-f]+), 0x([0-9a-f]+)u, "([0-9a-f]{40})",', filas))
            con_volcado = [r for r in sets[s][1] if r.estado != "nodump"]
            todos = {(r.nombre, "%x" % r.tam, r.crc, r.sha1) for r in con_volcado}
            leidos = {(r.nombre, "%x" % r.tam, r.crc, r.sha1) for r in con_volcado
                      if r.region in ("maincpu", "gfx", "audiocpu", "oki")}
            # nada que no esté en la ficha y nada de lo que la placa lee se queda fuera
            self.assertEqual(pedidos - todos, set(), s)
            self.assertEqual(leidos - pedidos, set(), s)


if __name__ == "__main__":
    unittest.main()
