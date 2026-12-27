#!/usr/bin/env python3
"""Da de alta un juego sin que nadie lo toque: crea su carpeta, mide en MAME lo que su placa necesita, corre las pruebas de cada compuerta y
dice cómo quedó. Es para los juegos de una placa que ya está en placas/ y que sabe medirse sola (placas/<placa>/tools/automatico.py).

    python tools/alta/auto.py SET [SET...] --roms RUTA [--rompath RUTA] [--mame RUTA] [--informe CARPETA]

RUTA de --roms es la carpeta que contiene la de cada juego: RUTA/<id>/, con cada clon en su subcarpeta.

El veredicto es como el estado de un driver en MAME, y lo hay por set:

  bueno        pasó todas las compuertas
  imperfecto   carga, se recompila y se juega, pero algo no es igual a MAME o una parte del programa la corre el intérprete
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
import shutil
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
def crear(id_, clones, args):
    r = subprocess.run([sys.executable, os.path.join(AQUI, "nuevo_juego.py"), id_, "--clones", clones, "--mame", args.mame], cwd=RAIZ,
                       capture_output=True, encoding="utf-8", errors="replace", env=dict(os.environ, PYTHONUTF8="1"))
    if r.returncode:
        raise ErrorHerramienta("nuevo_juego.py: %s" % (r.stderr or r.stdout).strip()[-800:])


def mirar(id_, args):
    """Lo que dice MAME del juego: su placa, los avisos del informe (lo que no cabe) y sus sets, el padre primero."""
    _, maquinas = ficha_desde_mame.leer_de_mame(argparse.Namespace(set=id_, clones="todos", mame=args.mame, xml=None))
    informe = nuevo_juego.Informe(maquinas)
    if not informe.placa or not os.path.exists(os.path.join(RAIZ, "placas", informe.placa, "tools", "automatico.py")):
        raise ErrorHerramienta("%s no es de una placa que se mida sola (camino: %s)" % (id_, informe.camino))
    return informe.placa, informe.avisos + ["chip que la placa no tiene: %s" % c for c in informe.nuevos], [m.nombre for m in maquinas]


def sets_de_la_ficha(id_):
    with open(os.path.join(RAIZ, "juegos", id_, "ficha.md"), encoding="utf-8") as f:
        return list(comun.parsear_ficha(f.read())[2])


def medir(id_, placa, args, entorno):
    """(si se pudo medir, lo que dijo, {set que no se dejó: por qué})"""
    with tempfile.TemporaryDirectory(dir=args.informe) as d:
        fallidos = os.path.join(d, "fallidos.json")
        r = subprocess.run([sys.executable, placa.MEDIR, id_, "--rompath", args.rompath, "--mame", args.mame, "--fallidos", fallidos],
                           cwd=RAIZ, env=entorno, capture_output=True, encoding="utf-8", errors="replace")
        fuera = {}
        if os.path.exists(fallidos):
            with open(fallidos, encoding="utf-8") as f:
                fuera = json.load(f)
    return r.returncode == 0, (r.stdout + r.stderr).strip(), fuera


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


SIN_JUGAR = "Falta que alguien lo juegue en la ventana"


def lo_primero(texto):
    """La línea de un fallo que dice en qué difiere: la primera divergencia del oráculo, el audio, las capturas o, si no, la última."""
    lineas = [x.strip() for x in texto.splitlines() if x.strip()]
    for clave in ("PRIMERA DIVERGENCIA", "audio", "píxeles"):
        for x in lineas:
            if clave in x and not x.startswith(("Eventos", "A:", "B:")):
                return x[:300]
    return lineas[-1][:300] if lineas else "sin texto"


def filas_de(id_, resultados, n_sets, hoy, fuera=()):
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
            filas[g] = "hecha", "`python tools/alta/auto.py %s` con las ROM y MAME 0.289: pruebas corridas: %d; sets: %d; sin fallos" % (
                id_, res["corridas"], n_sets), hoy, "-", SIN_JUGAR if g == comun.GATES[-1] else ""
    if fuera:
        g0 = comun.GATES[0]
        filas[g0] = filas[g0][:4] + ("; ".join(x for x in (filas[g0][4], "Fuera de la ficha, porque no se dejaron medir: " + ", ".join(fuera)) if x),)
    return filas


def veredictos(sets, compuertas, resultados, leve=lambda texto: False):
    """{set: veredicto}. Un fallo sin set es de todos. Los fallos de una prueba que solo compara con MAME dejan el set en imperfecto, y los de
    la ficha también: si el juego no funciona, lo dicen las demás. `leve` es de la placa: si con ese texto el juego funciona de todos modos."""
    res = {s: IMPERFECTO if resultados["G0 Ficha"]["fallos"] else BUENO for s in sets}
    for c in compuertas:
        for f in resultados[c.nombre]["fallos"]:
            nivel = IMPERFECTO if any(f["prueba"].endswith(p) for p in c.contra_mame) or leve(f["texto"]) else NO_FUNCIONA
            for s in [f["set"]] if f.get("set") in res else sets:
                res[s] = max(res[s], nivel, key=ORDEN.index)
    return res


def programa(ruta, argumentos, entorno):
    """Corre ese programa de Python. Los fallos, como los de una prueba: ninguno o uno, con las líneas de error si las marca."""
    r = subprocess.run([sys.executable, ruta] + argumentos, cwd=RAIZ, env=entorno, capture_output=True, encoding="utf-8", errors="replace")
    if not r.returncode:
        return []
    lineas = (r.stdout + r.stderr).strip().splitlines()
    return [{"prueba": os.path.basename(ruta), "texto": "\n".join([x for x in lineas if x.lower().startswith("error")] or lineas[-20:])}]


def alta(id_, args):
    inicio = time.time()
    informe = {"juego": id_, "avisos": [], "compuertas": {}, "sets": {}, "veredicto": NO_FUNCIONA}
    nueva = not os.path.isdir(os.path.join(RAIZ, "juegos", id_))
    try:
        nombre_placa, informe["avisos"], de_mame = mirar(id_, args)
        if nueva:
            crear(id_, "todos", args)
    except ErrorHerramienta as e:
        informe["error"] = str(e)
        return informe
    placa = nuevo_juego.sets_desde_ficha.modulo_de(os.path.join(RAIZ, "placas", nombre_placa, "tools", "automatico.py"))
    if not placa.es_automatico(id_):
        informe["error"] = "juegos/%s no lo escribió este comando: no se toca" % id_
        return informe
    hoy = datetime.date.today().isoformat()
    entorno = dict(os.environ, PYTHONUTF8="1", MAME_EXE=args.mame, MAME_ROMPATH=args.rompath, **placa.entorno(id_, args.roms))

    bien, informe["medida"], fuera = medir(id_, placa, args, entorno)
    if not bien and nueva and fuera and id_ not in fuera:
        # Un clon que no se deja medir no tumba a los demás: la carpeta, que es de esta misma corrida, se rehace sin él
        shutil.rmtree(os.path.join(RAIZ, "juegos", id_))
        crear(id_, ",".join(s for s in de_mame if s != id_ and s not in fuera), args)
        bien, informe["medida"], _ = medir(id_, placa, args, entorno)
    if not bien:
        informe["error"] = informe["medida"]
        informe["sets"] = {s: NO_FUNCIONA for s in de_mame}
        informe["segundos"] = round(time.time() - inicio)
        return informe
    sets = sets_de_la_ficha(id_)
    fuera = {s: fuera.get(s, "no está en su ficha") for s in de_mame if s not in sets}
    informe["avisos"] += ["fuera de la ficha: %s: %s" % (s, por.replace(s + ": ", "")) for s, por in fuera.items()]

    # Las pruebas solo miran los juegos que ya empezaron su compuerta
    filas = {g: ("en curso", "", "", "", "") for g in comun.GATES}
    escribir_estado(id_, filas)
    fallos = programa(placa.COMPLETAR, [id_, "--roms", args.roms], entorno)
    resultados = {"G0 Ficha": {"corridas": 1, "saltadas": [], "segundos": 0, "fallos": fallos}}

    def compuerta(c):
        t = time.time()
        res = probar(placa.PRUEBAS, c.pruebas, entorno, args.informe)
        res["segundos"] = round(time.time() - t)
        print("  %s: %s (%d s)" % (c.nombre, "%d fallos" % len(res["fallos"]) if res["fallos"] else "bien", res["segundos"]), flush=True)
        return res

    # Ninguna usa lo que deja otra: el veredicto necesita todas, también las que siguen a una que falla
    with concurrent.futures.ThreadPoolExecutor(args.hilos) as hilos:
        resultados.update(zip([c.nombre for c in placa.COMPUERTAS], hilos.map(compuerta, placa.COMPUERTAS)))

    # El validador, con las compuertas ya cerradas: es cuando exige que no quede nada por completar. Si se queja, no se cierran
    escribir_estado(id_, filas_de(id_, resultados, len(sets), hoy, fuera))
    fallos += programa(os.path.join(AQUI, "validar_juego.py"), [os.path.join(RAIZ, "juegos", id_), "--roms", os.path.join(args.roms, id_), "--mame",
                                                                args.mame], entorno)
    if fallos:
        print("  G0 Ficha: %s" % lo_primero(fallos[0]["texto"]), flush=True)
        escribir_estado(id_, filas_de(id_, resultados, len(sets), hoy, fuera))

    informe["sets"] = dict(veredictos(sets, placa.COMPUERTAS, resultados, placa.leve), **{s: NO_FUNCIONA for s in fuera})
    informe["veredicto"] = informe["sets"][id_]
    informe["compuertas"] = resultados
    informe["segundos"] = round(time.time() - inicio)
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
