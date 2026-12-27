#!/usr/bin/env python3
"""Da de alta un juego sin que nadie lo toque: crea su carpeta, mide en MAME lo que su placa necesita, corre las pruebas de cada compuerta y
dice cómo quedó. Es para los juegos de una placa que ya está en placas/ y que sabe medirse sola (placas/<placa>/tools/automatico.py).

    python tools/alta/auto.py SET [SET...] --roms RUTA [--rompath RUTA] [--mame RUTA] [--informe CARPETA]

RUTA de --roms es la carpeta que contiene la de cada juego: RUTA/<id>/, con cada clon en su subcarpeta.

El veredicto es como el estado de un driver en MAME, y lo hay por set:

  bueno        pasó todas las compuertas
  imperfecto   carga, se recompila entero y se juega, pero algo no es igual a MAME
  no funciona  no carga, no arranca, no se recompila o no se deja jugar

Las compuertas que pasan todos los sets quedan `hecha` en juegos/<id>/ESTADO.md, con su evidencia; las demás, `en curso`, con lo primero que
falló. El informe completo es CARPETA/<id>.json. Lo que escribe no es definitivo hasta que alguien lo revise: el PR se anota a mano.
Un juego que dio de alta este mismo comando se vuelve a medir y a probar: se reescriben su <id>_juego.c y su ESTADO.md, no su ficha. Los que
hizo alguien a mano no se tocan. Solo biblioteca estándar.
"""
import argparse
import concurrent.futures
import datetime
import json
import os
import subprocess
import sys
import tempfile
import time
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import comun  # noqa: E402
import ficha_desde_mame  # noqa: E402
import nuevo_juego  # noqa: E402
from comun import ErrorHerramienta  # noqa: E402

RAIZ = nuevo_juego.RAIZ
AQUI = os.path.dirname(os.path.abspath(__file__))
BUENO, IMPERFECTO, NO_FUNCIONA = "bueno", "imperfecto", "no funciona"
ORDEN = (BUENO, IMPERFECTO, NO_FUNCIONA)


# -- Correr pruebas de unittest y saber qué set falló ----------------------------------------------------------------------------
class Anotador(unittest.TestResult):
    """Guarda cada fallo con los datos de su subTest: {"prueba", "set", "modo"..., "texto"}."""

    def __init__(self):
        super().__init__()
        self.fallos = []

    def anotar(self, prueba, err, **datos):
        self.fallos.append(dict(datos, prueba=prueba.id().split(" ")[0], texto=str(err[1]).strip()))

    def addFailure(self, test, err):
        super().addFailure(test, err)
        self.anotar(test, err)

    def addError(self, test, err):
        super().addError(test, err)
        self.anotar(test, err)

    def addSubTest(self, test, subtest, err):
        super().addSubTest(test, subtest, err)
        if err:
            self.anotar(test, err, **{k: str(v) for k, v in subtest.params.items()})


def correr_pruebas(carpeta, nombres, salida):
    """Lo que corre el proceso hijo: esas pruebas, con el resultado en un JSON."""
    sys.path.insert(0, carpeta)
    r = Anotador()
    unittest.defaultTestLoader.loadTestsFromNames(nombres).run(r)
    with open(salida, "w", encoding="utf-8") as f:
        json.dump({"corridas": r.testsRun, "saltadas": [str(m) for _, m in r.skipped], "fallos": r.fallos}, f, ensure_ascii=False)


def probar(carpeta, nombres, entorno, trabajo=None):
    """El resultado de esas pruebas. Va en `trabajo` y no en la carpeta temporal: tras 11 minutos de partida, la suya ya no estaba."""
    with tempfile.TemporaryDirectory(dir=trabajo) as d:
        salida = os.path.join(d, "res.json")
        r = subprocess.run([sys.executable, os.path.abspath(__file__), "--interno", carpeta, salida] + list(nombres), env=entorno, cwd=RAIZ,
                           capture_output=True, encoding="utf-8", errors="replace")
        if not os.path.exists(salida):
            return {"corridas": 0, "saltadas": [], "fallos": [{"prueba": ", ".join(nombres), "texto": (r.stdout + r.stderr)[-2000:]}]}
        with open(salida, encoding="utf-8") as f:
            res = json.load(f)
    # Aquí está todo lo que piden las pruebas: una que se salta no comprobó nada
    res["fallos"] += [{"prueba": "saltada", "texto": "se saltó: " + m} for m in res["saltadas"]]
    if not res["corridas"] and not res["fallos"]:
        res["fallos"].append({"prueba": ", ".join(nombres), "texto": "no corrió ninguna prueba"})
    return res


# -- El alta -------------------------------------------------------------------------------------------------------------------
def crear(id_, args):
    """La carpeta del juego, si no está. Devuelve los avisos del informe (lo que no cabe)."""
    pedido = argparse.Namespace(set=id_, clones="todos", mame=args.mame, xml=None)
    _, maquinas = ficha_desde_mame.leer_de_mame(pedido)
    informe = nuevo_juego.Informe(maquinas)
    if not informe.placa or not os.path.exists(os.path.join(RAIZ, "placas", informe.placa, "tools", "automatico.py")):
        raise ErrorHerramienta("%s no es de una placa que se mida sola (camino: %s)" % (id_, informe.camino))
    if not os.path.isdir(os.path.join(RAIZ, "juegos", id_)):
        r = subprocess.run([sys.executable, os.path.join(AQUI, "nuevo_juego.py"), id_, "--clones", "todos", "--mame", args.mame], cwd=RAIZ,
                           capture_output=True, encoding="utf-8", errors="replace", env=dict(os.environ, PYTHONUTF8="1"))
        if r.returncode:
            raise ErrorHerramienta("nuevo_juego.py: %s" % (r.stderr or r.stdout).strip()[-800:])
    return informe.placa, informe.avisos + ["chip que la placa no tiene: %s" % c for c in informe.nuevos], [m.nombre for m in maquinas]


def escribir_estado(id_, filas):
    """ESTADO.md con esas filas: {compuerta: (estado, evidencia, fecha, PR, pendiente)}."""
    ruta = os.path.join(RAIZ, "juegos", id_, "ESTADO.md")
    lineas = []
    for linea in comun.plantilla_estado(id_).splitlines():
        nombre = linea.strip("| ").split(" | ")[0].strip()
        if nombre in filas:
            linea = "| %s |" % " | ".join([nombre] + [c.replace("|", "/").replace("\n", " ") for c in filas[nombre]])
        lineas.append(linea)
    with open(ruta, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lineas) + "\n")


def lo_primero(texto):
    """La línea de un fallo que dice en qué difiere: la primera divergencia del oráculo, el audio, las capturas o, si no, la última."""
    lineas = [x.strip() for x in texto.splitlines() if x.strip()]
    for clave in ("PRIMERA DIVERGENCIA", "audio", "píxeles"):
        for x in lineas:
            if clave in x and not x.startswith(("Eventos", "A:", "B:")):
                return x[:300]
    return lineas[-1][:300] if lineas else "sin texto"


def filas_de(id_, resultados, n_sets, hoy):
    """Las filas de ESTADO.md. Una compuerta que pasó no se cierra mientras falte una anterior: lo pide validar_juego.py."""
    filas, cerradas = {}, set()
    por_nombre = {nombre: res for g, res in resultados.items() for nombre in g.split(" + ")}
    for i, g in enumerate(comun.GATES):
        res = por_nombre[g]
        faltan = [comun.GATES[p] for p in comun.PREVIAS[i] if p not in cerradas]
        if res["fallos"]:
            f = res["fallos"][0]
            cuales = sorted({x.get("set", "todos") for x in res["fallos"]})
            filas[g] = "en curso", "", "", "", "Falla en %s. Lo primero: %s" % (", ".join(cuales), lo_primero(f["texto"]))
        elif faltan:
            filas[g] = "en curso", "", "", "", "Pasa sus %d pruebas; espera a %s" % (res["corridas"], ", ".join(faltan))
        else:
            cerradas.add(i)
            filas[g] = "hecha", "`python tools/alta/auto.py %s` con las ROM y MAME 0.289: %d pruebas con %d sets, sin fallos" % (
                id_, res["corridas"], n_sets), hoy, "-", ""
    return filas


def veredictos(sets, compuertas, resultados):
    """{set: veredicto}. Un fallo sin set es de todos. Los fallos de una prueba que solo compara con MAME dejan el set en imperfecto, y los de
    la ficha también: si el juego no funciona, lo dicen las demás."""
    res = {s: IMPERFECTO if resultados["G0 Ficha"]["fallos"] else BUENO for s in sets}
    for c in compuertas:
        for f in resultados[c.nombre]["fallos"]:
            nivel = IMPERFECTO if any(f["prueba"].endswith(p) for p in c.contra_mame) else NO_FUNCIONA
            for s in [f["set"]] if f.get("set") in res else sets:
                res[s] = max(res[s], nivel, key=ORDEN.index)
    return res


def alta(id_, args):
    inicio = time.time()
    informe = {"juego": id_, "avisos": [], "compuertas": {}, "sets": {}, "veredicto": NO_FUNCIONA}
    try:
        nombre_placa, informe["avisos"], sets = crear(id_, args)
    except ErrorHerramienta as e:
        informe["error"] = str(e)
        return informe
    placa = nuevo_juego.sets_desde_ficha.modulo_de(os.path.join(RAIZ, "placas", nombre_placa, "tools", "automatico.py"))
    if not placa.es_automatico(id_):
        informe["error"] = "juegos/%s no lo escribió este comando: no se toca" % id_
        return informe
    hoy = datetime.date.today().isoformat()
    entorno = dict(os.environ, PYTHONUTF8="1", MAME_EXE=args.mame, MAME_ROMPATH=args.rompath, **placa.entorno(id_, args.roms))

    r = subprocess.run([sys.executable, placa.MEDIR, id_, "--rompath", args.rompath, "--mame", args.mame], cwd=RAIZ, env=entorno,
                       capture_output=True, encoding="utf-8", errors="replace")
    informe["medida"] = (r.stdout + r.stderr).strip()
    if r.returncode:
        informe["error"] = informe["medida"]
        informe["sets"] = {s: NO_FUNCIONA for s in sets}
        informe["segundos"] = round(time.time() - inicio)
        return informe

    # Las pruebas solo miran los juegos que ya empezaron su compuerta
    filas = {g: ("en curso", "", "", "", "") for g in comun.GATES}
    escribir_estado(id_, filas)
    r = subprocess.run([sys.executable, os.path.join(AQUI, "validar_juego.py"), os.path.join(RAIZ, "juegos", id_), "--roms",
                        os.path.join(args.roms, id_), "--mame", args.mame], cwd=RAIZ, env=entorno, capture_output=True, encoding="utf-8",
                       errors="replace")
    resultados = {"G0 Ficha": {"corridas": 1, "saltadas": [], "segundos": 0, "fallos": [] if not r.returncode else [
        {"prueba": "validar_juego.py", "texto": (r.stdout + r.stderr).strip()[-1500:]}]}}

    def compuerta(c):
        t = time.time()
        res = probar(placa.PRUEBAS, c.pruebas, entorno, args.informe)
        res["segundos"] = round(time.time() - t)
        print("  %s: %s (%d s)" % (c.nombre, "%d fallos" % len(res["fallos"]) if res["fallos"] else "bien", res["segundos"]), flush=True)
        return res

    # Ninguna usa lo que deja otra: el veredicto necesita todas, también las que siguen a una que falla
    with concurrent.futures.ThreadPoolExecutor(args.hilos) as hilos:
        resultados.update(zip([c.nombre for c in placa.COMPUERTAS], hilos.map(compuerta, placa.COMPUERTAS)))

    informe["sets"] = veredictos(sets, placa.COMPUERTAS, resultados)
    informe["veredicto"] = informe["sets"][id_]
    informe["compuertas"] = resultados
    informe["segundos"] = round(time.time() - inicio)
    escribir_estado(id_, filas_de(id_, resultados, len(sets), hoy))
    return informe


def main(argv=None):
    comun.configurar_salida()
    argv = sys.argv[1:] if argv is None else argv
    if argv[:1] == ["--interno"]:
        correr_pruebas(argv[1], argv[3:], argv[2])
        return 0
    ap = argparse.ArgumentParser(description="Da de alta juegos de una placa que ya existe, sin intervención.")
    ap.add_argument("sets", nargs="+", metavar="SET", help="el set padre de cada juego")
    ap.add_argument("--roms", required=True, help="la carpeta que contiene la de cada juego")
    ap.add_argument("--rompath", help="el -rompath de MAME (por omisión, --roms)")
    ap.add_argument("--mame", help="mame.exe (o la variable MAME_EXE, o el PATH)")
    ap.add_argument("--hilos", type=int, default=1, help="cuántas compuertas corren a la vez (con 16 GB de memoria, no más de 2)")
    ap.add_argument("--informe", default=os.path.join(RAIZ, "build", "auto"), help="dónde dejar los informes")
    args = ap.parse_args(argv)
    try:
        args.mame = comun.encontrar_mame(args.mame)
    except ErrorHerramienta as e:
        print("error: %s" % e, file=sys.stderr)
        return 2
    args.roms = os.path.abspath(args.roms)
    args.rompath = args.rompath or args.roms
    os.makedirs(args.informe, exist_ok=True)
    res = []
    for id_ in args.sets:
        print("%s:" % id_, flush=True)
        informe = alta(id_, args)
        with open(os.path.join(args.informe, id_ + ".json"), "w", encoding="utf-8", newline="\n") as f:
            json.dump(informe, f, ensure_ascii=False, indent=1)
        res.append(informe)
        cuenta = ", ".join("%d %s" % (n, v) for v in ORDEN for n in [list(informe["sets"].values()).count(v)] if n)
        print("  VEREDICTO: %s (%s; %d s)%s" % (informe["veredicto"].upper(), cuenta or "sin sets", informe.get("segundos", 0),
                                                  "\n  " + informe["error"] if informe.get("error") else ""), flush=True)
    print("\n%d de %d buenos" % (sum(i["veredicto"] == BUENO for i in res), len(res)))
    return 0 if all(i["veredicto"] == BUENO for i in res) else 1


if __name__ == "__main__":
    sys.exit(main())
