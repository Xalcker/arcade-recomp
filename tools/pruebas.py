#!/usr/bin/env python3
"""Corre en local las pruebas de lo que cambió: las de Python y la compilación con CMake (y su ctest) de los juegos que lo usan.

    uv run python tools/pruebas.py [--hilos N] [--cambios REF | --todo | --pendientes [--minutos N]]

Con --hilos N corre a la vez N carpetas de pruebas (o compilaciones), que no dependen unas de otras: son las mismas. Lo que dice cada una
sale junto, cuando termina. Sin la opción, una tras otra. Con las ROM y MAME, en un equipo de 16 GB no pases de 2: sin memoria, MAME y clang
fallan de una forma que parece un error del código (docs/LECCIONES.md).

Casi todo el tiempo se va en comparar cada set de cada juego con MAME. Por eso corre todo lo corto y, de los juegos, solo unos, según lo que
cambió desde que la rama salió de origin/main (o de la que diga --cambios), con lo que todavía no está en git:

  - lo de un juego: ese juego. De los de CPS1, que se prueban juntos en placas/cps1/tests, van solo los elegidos (CPS1_JUEGOS);
  - lo que comparten varios (un núcleo, una placa, placas/comun, las herramientas y pruebas comunes, cómo se compila, la ventana): un juego
    de cada placa que lo usa, según sus CMakeLists.txt. Es uno que ya esté elegido o, si no hay, el que lleva menos sets.

Con eso se cierra una compuerta. La batería entera, con todos los juegos, es --todo: tarda horas y corre cuando se pide.

Los que no se eligieron quedan pendientes, no olvidados. Cuando un juego pasa sus pruebas con todos sus sets contra MAME, se anota la huella
de su código en juegos/<id>/comparado.json, que va en el commit; si después cambia algo de lo que lleva dentro, también un núcleo o su placa,
está pendiente hasta que se compare otra vez. --pendientes dice cuáles son, y con --minutos N los compara de uno en uno, empezando por el que
lleva más tiempo así, mientras quepan en esos minutos.

Necesita Python 3, cmake, ninja y clang. Sin variables de entorno no usa ROMs. Con <ID>_ROMS (SNOWBROS_ROMS, XMEN_ROMS,
TMNT2_ROMS, SSRIDERS_ROMS...), CPS1_ROMS, MAME_EXE o SST_M68K se activan además las pruebas que las usan
(ver placas/comun/tests/compuertas.py y placas/cps1/tests/test_cps1.py). Con MAME_GUARDADO, una carpeta, lo que deja MAME se guarda
y no se repite (placas/comun/tests/mame_guardado.py). Con SDL3_DIR (o SDL3 donde CMake lo encuentre) se
compila y prueba también la ventana común (frontal/README.md). Compila en build/pruebas/<juego>, aparte de tus otros builds.
Sale con 0 si todo pasa y con 1 si algo falla.
"""
import argparse
import concurrent.futures
import datetime
import functools
import glob
import hashlib
import json
import math
import os
import re
import shutil
import subprocess
import sys
import tempfile
import time

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def roms_de(juego, cmake, entorno):
    """La carpeta del set padre, para ARCADE_ROMS de CMake, o "" si no se dio: la de <ID>_ROMS o, en los juegos de CPS1, la que lleva
    su nombre dentro de CPS1_ROMS. `cmake` es el texto de su CMakeLists.txt."""
    de_cps1 = "/placas/cps1/" in cmake
    roms = entorno.get("CPS1_ROMS" if de_cps1 else juego.upper() + "_ROMS", "")
    if roms and de_cps1:
        roms = os.path.join(roms, juego)
    return os.path.abspath(roms).replace(os.sep, "/") if roms else ""


def correr(comando, entorno, salida):
    return subprocess.run(comando, cwd=RAIZ, env=entorno, stdout=salida, stderr=salida and subprocess.STDOUT).returncode == 0


def en_raiz(*patron):
    """Rutas relativas a la raíz, con «/», que cumplen el patrón."""
    return sorted(os.path.relpath(r, RAIZ).replace(os.sep, "/") for r in glob.glob(os.path.join(RAIZ, *patron)))


# -- Qué juegos usan lo que cambió ----------------------------------------------------------------------------------------------
# Lo que no cambia ningún juego: documentos (menos la ficha y el estado de cada uno), cuándo se comparó, las plantillas de los nuevos, este
# archivo, y lo que se prueba solo en su carpeta
SIN_JUEGOS = re.compile(r"^(docs|arcade|\.claude|\.github)/|^juegos/[^/]+/comparado\.json$|^tools/(inventario/|pruebas\.py$)|"
                        r"^tools/alta/(nuevo_juego|ficha_desde_mame|test_\w+)\.py$|"
                        r"^(nucleos/\w+|placas/comun/tests|tools/\w+)/(test_[^/]+|pruebas/.*)$|^placas/[\w-]+/plantilla(_\w+)?/|"
                        r"(?<!/ficha)(?<!/ESTADO)\.md$|^[^/]+$")


def leer(ruta):
    with open(os.path.join(RAIZ, ruta), encoding="utf-8") as f:
        return f.read()


def nucleos_de(textos):
    """Los núcleos que nombran esos .cmake, el recompilador de su CPU y los que ellos incluyen por su ruta."""
    nombres = set(re.findall(r"\w+", re.sub(r"#.*", "", "\n".join(textos))))
    pendientes = [n for n in nombres if os.path.isdir(os.path.join(RAIZ, "nucleos", n))]
    res = set()
    while pendientes:
        n = pendientes.pop()
        if n in res or not os.path.isdir(os.path.join(RAIZ, "nucleos", n)):
            continue
        res.add(n)
        if n.endswith("_placa"):
            pendientes.append(n[:-len("placa")] + "gen")
        for ruta in en_raiz("nucleos", n, "*.[ch]"):
            pendientes += re.findall(r'#include "\.\./(\w+)/', leer(ruta))
    return res


@functools.lru_cache(maxsize=None)
def usos():
    """{juego: (su placa de placas/ o None, sus núcleos)}"""
    res = {}
    # A los de otra CPU les da también la carpeta del 68000, pero solo por metrica.h (en afectados): no lo llevan
    comun = re.sub(r".*include_directories.*", "", leer("placas/comun/comun.cmake"))
    for lista in en_raiz("juegos", "*", "CMakeLists.txt"):
        textos = [leer(lista), comun]
        placa = next((p for p in re.findall(r"/placas/([\w-]+)/", textos[0]) if p != "comun"), None)
        if placa:
            textos += [leer(r) for r in en_raiz("placas", placa, "*.cmake")]
        res[lista.split("/")[1]] = placa, nucleos_de(textos)
    return res


def quienes(ruta):
    """Los juegos que usan ese archivo."""
    juegos, partes = usos(), ruta.split("/")
    if SIN_JUEGOS.search(ruta):
        return set()
    if partes[0] == "juegos" and len(partes) > 2:
        return {partes[1]} & set(juegos)
    if partes[0] == "placas" and partes[1] != "comun":
        return {j for j, (placa, _) in juegos.items() if placa == partes[1]}
    if partes[0] == "nucleos" and len(partes) > 2 and partes[2] != "metrica.h":      # esa la incluyen todos
        return {j for j, (_, nucleos) in juegos.items() if partes[1] in nucleos}
    return set(juegos)


def sets_de(juego):
    return {s["set"] for s in json.loads(leer("juegos/%s/juego.json" % juego))["sets"]}


def cuesta(juego):
    """Para ordenarlos: primero el que lleva menos sets."""
    return len(sets_de(juego)), juego


def muestra(juegos, ya):
    """De esos juegos, uno de cada placa que no tenga ya uno de ellos en `ya`: el que lleva menos sets. El que tiene placa propia es el de la
    suya."""
    placas = {}
    for juego in juegos:
        placas.setdefault(usos()[juego][0] or juego, []).append(juego)
    return {min(de_ella, key=cuesta) for de_ella in placas.values() if not ya.intersection(de_ella)}


def afectados(rutas):
    """Los juegos que hay que probar si cambian esos archivos: cada uno que cambió y, por lo que comparten varios, uno de cada placa que lo usa.
    Lo que solo falle en otro no se ve hasta que se compare ese."""
    res, compartidos = set(), set()
    for ruta in rutas:
        if ruta.startswith("juegos/"):
            res |= quienes(ruta)
        else:
            compartidos.add(frozenset(quienes(ruta)))
    for juegos in sorted(compartidos, key=lambda j: (len(j), sorted(j))):       # primero lo que usan menos: el elegido sirve para lo demás
        res |= muestra(juegos, res)
    return res


def git(*orden):
    """Lo que contesta, por líneas."""
    r = subprocess.run(["git", "-c", "core.quotePath=off"] + list(orden), cwd=RAIZ, capture_output=True, encoding="utf-8")
    if r.returncode:
        sys.exit("error: git %s: %s" % (" ".join(orden), r.stderr.strip()))
    return r.stdout.splitlines()


def cambiados(ref):
    """Los archivos que cambiaron desde que esta rama se separó de `ref`, también los que todavía no están en git."""
    return git("diff", "--name-only", "--no-renames", "--merge-base", ref, "--") + git("ls-files", "--others", "--exclude-standard")


def juegos_de(nombre):
    """Los juegos que prueba esa tarea, o None si es de las cortas, que corren siempre."""
    de = re.search(r"de (juegos|placas)/([\w-]+)/tests$|ctest de (\w+)$", nombre)
    if not de or de.group(2) == "comun":
        return None
    if de.group(1) == "placas":
        return {j for j, (placa, _) in usos().items() if placa == de.group(2)}
    return {de.group(2) or de.group(3)}


def de_los_juegos(tareas, juegos):
    """Las tareas cortas y, de las de un juego o una placa, las de esos juegos."""
    return [t for t in tareas if juegos_de(t[0]) is None or juegos_de(t[0]) & juegos]


def solo_de_cps1(juegos):
    """Las variables con que placas/cps1/tests prueba solo esos juegos. Ninguna si están todos los de la placa: así comprueba también que no
    falte ninguno."""
    de_cps1 = {j for j, (placa, _) in usos().items() if placa == "cps1"}
    return {} if de_cps1 <= juegos else {"CPS1_JUEGOS": " ".join(sorted(de_cps1 & juegos))}


# -- Con qué código se comparó cada juego con MAME ------------------------------------------------------------------------------
# Lo que usan varios y no va dentro de ningún juego: las herramientas, las pruebas comunes y las de una placa, cómo se compila y la ventana. No
# entra en la huella: si contara, cambiar una línea de una herramienta dejaría pendientes a todos
HERRAMIENTAS = re.compile(r"^(tools|frontal)/|^placas/[\w-]+/tests/|^placas/comun/(tools|mame)/|^(nucleos|placas/comun)/[^/]+\.cmake$")


def huellas():
    """{juego: huella} de todo lo que lleva dentro y de sus pruebas, como está ahora en disco, sin los documentos."""
    sumas = {j: hashlib.sha256() for j in usos()}
    for ruta in sorted(set(git("ls-files", "--cached", "--others", "--exclude-standard"))):
        juegos = set() if ruta.endswith(".md") or HERRAMIENTAS.search(ruta) else quienes(ruta)
        if juegos and os.path.isfile(os.path.join(RAIZ, ruta)):
            with open(os.path.join(RAIZ, ruta), "rb") as f:
                suma = hashlib.sha256(f.read().replace(b"\r\n", b"\n")).hexdigest()
            for j in juegos:
                sumas[j].update(("%s %s\n" % (ruta, suma)).encode())
    return {j: s.hexdigest()[:16] for j, s in sumas.items()}


def anotado(juego):
    """Lo de su comparado.json, o nada si nunca se comparó."""
    try:
        return json.loads(leer("juegos/%s/comparado.json" % juego))
    except FileNotFoundError:
        return {}


def anotar(juego, huella, commit, segundos):
    """`segundos` es lo que tardó, o None si no se sabe: queda lo de la vez anterior. Si ya estaba comparado así, el commit y la fecha siguen
    siendo los de entonces: repetirlo no deja cambios en git."""
    antes = anotado(juego)
    datos = {"huella": huella, "commit": commit, "fecha": datetime.date.today().isoformat()}
    if antes.get("huella") == huella:
        datos, segundos = {c: antes[c] for c in datos}, antes.get("segundos") or segundos
    segundos = segundos or antes.get("segundos")
    if segundos:
        datos["segundos"] = round(segundos)
    with open(os.path.join(RAIZ, "juegos", juego, "comparado.json"), "w", encoding="utf-8", newline="\n") as f:
        f.write(json.dumps(datos, indent=2) + "\n")


def pendientes():
    """Los juegos que ya no son como cuando se compararon con MAME: primero los que nunca se compararon y luego los que llevan más tiempo."""
    faltan = [j for j, huella in huellas().items() if anotado(j).get("huella") != huella]
    return sorted(faltan, key=lambda j: (anotado(j).get("fecha", ""), cuesta(j)))


def comparados(hechas, juegos):
    """{juego: (los sets que faltó correr en MAME, cuánto tardó o None)} de los que pasaron todas sus pruebas, se compilaron y corrieron en MAME
    alguno. `hechas` es {tarea: (si pasó, segundos, sets que corrieron en MAME)}. Lo que tardó no se sabe si una tarea probó varios juegos."""
    res = {}
    for juego in sorted(juegos):
        suyas = {n: juegos_de(n) & juegos for n in hechas if juego in (juegos_de(n) or ())}
        en_mame = sets_de(juego) & set().union(*(hechas[n][2] for n in suyas))
        if en_mame and COMPILA % juego in suyas and all(hechas[n][0] for n in suyas):
            solas = all(de == {juego} for de in suyas.values())
            res[juego] = sets_de(juego) - en_mame, sum(hechas[n][1] for n in suyas) if solas else None
    return res


# -- Las tareas ------------------------------------------------------------------------------------------------------------------
COMPILA = "compilación y ctest de %s"


def pruebas_de_python():
    """[(qué es, sus pasos)] de cada carpeta con pruebas de Python."""
    # Solo las carpetas con pruebas: hay núcleos que no tienen (los prueban los que los usan), y unittest da por fallida una sin ninguna
    carpetas = []
    for patron in (("tools", "*"), ("nucleos", "*"), ("frontal", "tests"), ("arcade", "tests"), ("placas", "*", "tests"), ("juegos", "*", "tests")):
        carpetas += sorted({os.path.dirname(r) for r in en_raiz(*patron, "test*.py")})
    return [("pruebas de %s" % c, [[sys.executable, "-m", "unittest", "discover", "-s", c]]) for c in carpetas]


def compilaciones(entorno):
    """Lo mismo de cada juego que se compila con CMake."""
    tareas = []
    for lista in en_raiz("juegos", "*", "CMakeLists.txt"):
        fuente = os.path.dirname(lista).replace(os.sep, "/")
        juego = os.path.basename(fuente)
        build = "build/pruebas/%s" % juego
        configurar = ["cmake", "-S", fuente, "-B", build, "-G", "Ninja", "-DCMAKE_C_COMPILER=clang", "-DCMAKE_BUILD_TYPE=Release"]
        with open(os.path.join(RAIZ, lista), encoding="utf-8") as f:
            cmake = f.read()
        # Siempre se pasa, también vacía: CMake la guarda en su caché y si no, quedaría la de la corrida anterior
        configurar.append("-DARCADE_ROMS=%s" % roms_de(juego, cmake, entorno))
        tareas.append((COMPILA % juego,
                       [configurar, ["cmake", "--build", build], ["ctest", "--test-dir", build, "--output-on-failure"]]))
    return tareas


def hacer(tarea, entorno, hilos):
    """Corre los pasos de una tarea: (si pasó, cuántos segundos tardó, los sets que corrieron en MAME). Con varios hilos, lo que escribe se guarda
    y sale junto al final."""
    nombre, pasos = tarea
    inicio = time.monotonic()
    with tempfile.TemporaryDirectory() as d:
        lista = os.path.join(d, "sets")
        entorno = dict(entorno, SETS_CON_MAME=lista)            # la escribe placas/comun/tests/mame_guardado.py
        if hilos == 1:
            print("\n== %s" % nombre, flush=True)
            bien = all(correr(paso, entorno, None) for paso in pasos)
        else:
            with open(os.path.join(d, "salida"), "w+b") as salida:
                bien = all(correr(paso, entorno, salida) for paso in pasos)
                salida.seek(0)
                texto = salida.read().decode("utf-8", "replace")
        segundos, sets = time.monotonic() - inicio, set()
        if os.path.exists(lista):
            with open(lista, encoding="utf-8") as f:
                sets = set(f.read().split())
    if hilos > 1:
        print("\n== %s: %s en %d s\n%s" % (nombre, "pasó" if bien else "FALLÓ", segundos, texto), end="", flush=True)
    return bien, segundos, sets


def correr_tareas(tareas, juegos, entorno, hilos):
    """Corre las tareas, anota los juegos que se compararon con MAME y da las que fallaron."""
    # Una copia sacada con git archive no tiene dónde anotar
    anota = bool(entorno.get("MAME_EXE")) and os.path.exists(os.path.join(RAIZ, ".git"))
    antes = huellas() if anota else {}
    commit = git("describe", "--always", "--exclude", "*", "--dirty=+")[0] if anota else ""         # con «+», había cambios sin commit
    if hilos > 1:       # primero las de los juegos y las placas, que son las largas
        tareas = sorted(tareas, key=lambda t: "de juegos/" not in t[0] and "de placas/" not in t[0])
    with concurrent.futures.ThreadPoolExecutor(hilos) as grupo:
        hechas = dict(zip([nombre for nombre, _ in tareas], grupo.map(lambda t: hacer(t, entorno, hilos), tareas)))
    if anota:
        ahora = huellas()
        for juego, (faltan, segundos) in comparados(hechas, juegos).items():
            if faltan:
                print("\nNo se anota %s: faltó correr en MAME %s." % (juego, ", ".join(sorted(faltan))))
            elif antes[juego] != ahora[juego]:
                print("\nNo se anota %s: cambió mientras se probaba." % juego)
            else:
                anotar(juego, ahora[juego], commit, segundos)
                print("\nComparado con MAME: %s. Queda en juegos/%s/comparado.json, que va en el commit." % (juego, juego))
    return [nombre for nombre, (bien, _, _) in hechas.items() if not bien]


def decir_pendientes():
    """Los pendientes, con cuándo se compararon la última vez."""
    faltan = pendientes()
    print("\nPendientes de comparar con MAME: %d de %d." % (len(faltan), len(usos())))
    for juego in faltan:
        a = anotado(juego)
        tarda = ", tardó %d min" % math.ceil(a["segundos"] / 60) if "segundos" in a else ""
        print("  %-12s %s" % (juego, "comparado el %s, en %s%s" % (a["fecha"], a["commit"], tarda) if a else "nunca se comparó"))


def comparar_pendientes(tareas, entorno, hilos, minutos):
    """Compara los pendientes de uno en uno mientras quepan en esos minutos, por lo que tardó cada uno la última vez. Da lo que falló."""
    limite, fallos = time.monotonic() + 60 * minutos, []
    for juego in pendientes():
        if not roms_de(juego, leer("juegos/%s/CMakeLists.txt" % juego), entorno):
            print("\n%s se queda pendiente: no se dieron sus ROM." % juego)
        elif time.monotonic() + anotado(juego).get("segundos", 0) < limite:
            print("\n=== %s" % juego, flush=True)
            fallos += correr_tareas([t for t in tareas if juego in (juegos_de(t[0]) or ())], {juego}, dict(entorno, **solo_de_cps1({juego})), hilos)
    return fallos


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--hilos", type=int, default=1, metavar="N", help="carpetas que corren a la vez (por omisión, 1)")
    cuales = ap.add_mutually_exclusive_group()
    cuales.add_argument("--cambios", metavar="REF", default="origin/main",
                        help="los juegos que pide lo que cambió desde esa rama o commit (por omisión, origin/main)")
    cuales.add_argument("--todo", action="store_true", help="la batería entera, con todos los juegos: tarda horas")
    cuales.add_argument("--pendientes", action="store_true", help="dice qué juegos cambiaron desde que se compararon con MAME, sin correr nada")
    ap.add_argument("--minutos", type=float, metavar="N", help="con --pendientes, los compara mientras quepan en N minutos")
    args = ap.parse_args()
    if args.minutos is not None and not args.pendientes:
        ap.error("--minutos va con --pendientes")
    hilos = max(1, args.hilos)
    for salida in (sys.stdout, sys.stderr):
        salida.reconfigure(encoding="utf-8", errors="replace")
    if args.pendientes and args.minutos is None:
        decir_pendientes()
        return 0
    if args.pendientes and not os.path.isfile(os.environ.get("MAME_EXE", "")):
        print("error: para comparar los pendientes hace falta MAME_EXE, con el ejecutable de MAME, y las ROM de cada juego.", file=sys.stderr)
        return 2
    for variable, falta in (("SOLO_PADRE", "todos sus sets"), ("CPS1_JUEGOS", "todos los juegos que hacen falta")):
        if os.environ.get(variable):
            print("error: %s está puesta y las pruebas no correrían con %s. Quítala." % (variable, falta), file=sys.stderr)
            return 2
    entorno = dict(os.environ, PYTHONUTF8="1")
    tareas, fallos = pruebas_de_python(), []
    faltan = [h for h in ("cmake", "ninja", "clang") if not shutil.which(h)]
    if faltan:
        fallos.append("no se compiló nada: falta %s en el PATH" % ", ".join(faltan))
    else:
        tareas += compilaciones(entorno)
    if args.pendientes:
        fallos += comparar_pendientes(tareas, entorno, hilos, args.minutos)
    elif args.todo:
        fallos += correr_tareas(tareas, set(usos()), entorno, hilos)
    else:
        juegos = afectados(cambiados(args.cambios))
        entorno.update(solo_de_cps1(juegos))
        print("Juegos que se prueban por lo que cambió desde %s: %s" % (args.cambios, ", ".join(sorted(juegos)) or "ninguno"), flush=True)
        fallos += correr_tareas(de_los_juegos(tareas, juegos), juegos, entorno, hilos)
    if not args.todo:
        decir_pendientes()
    print()
    for f in fallos:
        print("FALLÓ: %s" % f)
    print("%d fallos" % len(fallos) if fallos else "Todo pasó." if args.todo else "Pasó todo lo que se corrió.")
    return 1 if fallos else 0


if __name__ == "__main__":
    sys.exit(main())
