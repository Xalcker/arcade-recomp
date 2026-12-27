"""Lo que las pruebas de cada placa y de cada juego toman del chasis común.

  FUENTES, INCLUIR     lo mismo que agrega arcade_chasis() en CMake, para las pruebas que compilan sin él
  SIN_PLACA            de FUENTES, lo que no necesita el tipo de una placa (M68K_HOST)
  REPARTO              la pieza que agrega arcade_reparto()
  RECOMP               lo que el programa con el código recompilado lleva además de lo generado (ARCADE_DESPACHADOR en CMake)
  RUN                  el main de <id>run (arcade_run), que se compila junto al archivo donde la placa define su run_placa
  juegos_de(placa)     los juegos de una placa compartida, sin tener que anotarlos en sus pruebas
  juegos_en(placa, n)  los que ya empezaron la compuerta n (compuertas_de lee el ESTADO.md de uno)
  TablaDeLaFicha       la prueba de que la tabla de sets de un juego es la de su ficha.md
"""
import os
import re
import sys

COMUN = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
RAIZ = os.path.dirname(os.path.dirname(COMUN))
NUCLEOS = os.path.join(RAIZ, "nucleos")
sys.path.insert(0, os.path.join(RAIZ, "tools", "alta"))
sys.path.insert(0, os.path.join(COMUN, "tools"))
import comun  # noqa: E402
from sets_desde_ficha import juegos_de  # noqa: E402,F401

SIN_PLACA = [os.path.join(COMUN, "src", n) for n in ("arcade_maquina.c", "roms.c", "oraculo.c", "estado_placa.c")] + [
    os.path.join(NUCLEOS, n, n + ".c") for n in ("crc32", "estado", "png", "sha1", "zip")]
FUENTES = SIN_PLACA + [os.path.join(COMUN, "src", "planificador.c")]
REPARTO = os.path.join(COMUN, "src", "reparto.c")
RECOMP = os.path.join(COMUN, "src", "planificador_recomp.c")
INCLUIR = [os.path.join(COMUN, "src")] + [os.path.join(NUCLEOS, n) for n in ("crc32", "estado", "png", "sha1", "zip")]
RUN = os.path.join(COMUN, "src", "run.c")



def compuertas_de(carpeta):
    """{número: estado} de las compuertas de un juego."""
    with open(os.path.join(carpeta, "ESTADO.md"), encoding="utf-8") as f:
        return {int(fila["compuerta"][1]): fila["estado"] for fila in comun.parsear_estado(f.read())[0]}


def juegos_en(placa, n):
    return [j for j in juegos_de(placa) if compuertas_de(os.path.join(RAIZ, "juegos", j)).get(n) != "pendiente"]


FILA = re.compile(r'\{ "([^"]+)", (?:0|"[^"]+"), 0x([0-9a-f]+), 0x([0-9a-f]{8})u, "([0-9a-f]{40})",\n +([A-Z0-9_]+),')


def leer_tabla(ruta):
    """({set: {(nombre, tam, crc, sha1)}} con lo suyo y lo común, [sets en su orden]) de un <id>_sets.c, sin usar el generador."""
    with open(ruta, encoding="utf-8") as f:
        texto = f.read()
    trozos = {n: {(a, int(t, 16), c, s) for a, t, c, s, _ in FILA.findall(cuerpo)} for n, cuerpo in
              re.findall(r"static const RomTrozo (\w+)\[\] = \{\n(.*?)\n\};", texto, re.DOTALL)}
    sets = re.findall(r'^    GAME\("[^"]*", +([a-z0-9_]+),', texto, re.MULTILINE)
    return {s: trozos["t_" + s] | trozos.get("comunes", set()) for s in sets}, sets


class TablaDeLaFicha:
    """Se combina con unittest.TestCase: cada juego pone JUEGO (su carpeta), TABLA (el .c), LEIDAS (las regiones de la ficha que
    la placa lee) y N_SETS."""

    def test_la_tabla_de_sets_es_la_de_la_ficha(self):
        with open(os.path.join(self.JUEGO, "ficha.md"), encoding="utf-8") as f:
            _, _, ficha, errores = comun.parsear_ficha(f.read())
        self.assertEqual(errores, [])
        tabla, orden = leer_tabla(os.path.join(self.JUEGO, "src", self.TABLA))
        self.assertEqual(orden[0], os.path.basename(self.JUEGO), "el padre va primero")
        self.assertEqual(sorted(orden), sorted(ficha))
        self.assertEqual(len(orden), self.N_SETS)
        for s, (_, roms) in ficha.items():
            con_volcado = [r for r in roms if r.estado != "nodump"]
            todos = {(r.nombre, r.tam, r.crc, r.sha1) for r in con_volcado}
            leidos = {(r.nombre, r.tam, r.crc, r.sha1) for r in con_volcado if r.region in self.LEIDAS}
            # nada que no esté en la ficha y nada de lo que la placa lee se queda fuera
            self.assertEqual(tabla[s] - todos, set(), s)
            self.assertEqual(leidos - tabla[s], set(), s)
