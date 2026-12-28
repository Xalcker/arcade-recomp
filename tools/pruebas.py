#!/usr/bin/env python3
"""Corre en local las pruebas de lo que cambió: las de Python y la compilación con CMake (y su ctest) de los juegos que lo usan.

    uv run python tools/pruebas.py [--hilos N] [--cambios REF | --todo]

Con --hilos N corre a la vez N carpetas de pruebas (o compilaciones), que no dependen unas de otras: son las mismas. Lo que dice cada una
sale junto, cuando termina. Sin la opción, una tras otra. Con las ROM y MAME, en un equipo de 16 GB no pases de 2: sin memoria, MAME y clang
fallan de una forma que parece un error del código (docs/LECCIONES.md).

Casi todo el tiempo se va en comparar cada set de cada juego con MAME. Por eso corre todo lo corto y, de los juegos, solo unos, según lo que
cambió desde que la rama salió de origin/main (o de la que diga --cambios), con lo que todavía no está en git:

  - lo de un juego: ese juego. De los de CPS1, que se prueban juntos en placas/cps1/tests, van solo los elegidos (CPS1_JUEGOS);
  - lo que comparten varios (un núcleo, una placa, placas/comun, las herramientas y pruebas comunes, cómo se compila, la ventana): un juego
    de cada placa que lo usa, según sus CMakeLists.txt. Es uno que ya esté elegido o, si no hay, el que lleva menos sets.

Con eso se cierra una compuerta. La batería entera, con todos los juegos, es --todo: tarda horas y corre cuando se pide.

Necesita Python 3, cmake, ninja y clang. Sin variables de entorno no usa ROMs. Con <ID>_ROMS (SNOWBROS_ROMS, XMEN_ROMS,
TMNT2_ROMS, SSRIDERS_ROMS...), CPS1_ROMS, MAME_EXE o SST_M68K se activan además las pruebas que las usan
(ver placas/comun/tests/compuertas.py y placas/cps1/tests/test_cps1.py). Con MAME_GUARDADO, una carpeta, lo que deja MAME se guarda
y no se repite (placas/comun/tests/mame_guardado.py). Con SDL3_DIR (o SDL3 donde CMake lo encuentre) se
compila y prueba también la ventana común (frontal/README.md). Compila en build/pruebas/<juego>, aparte de tus otros builds.
Sale con 0 si todo pasa y con 1 si algo falla.
"""
import argparse
import concurrent.futures
import functools
import glob
import json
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
# Lo que no cambia ningún juego: documentos (menos la ficha y el estado de cada uno), las plantillas de los nuevos, este archivo, y lo que se
# prueba solo en su carpeta
SIN_JUEGOS = re.compile(r"^(docs|arcade|\.claude|\.github)/|^tools/(inventario/|pruebas\.py$)|"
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


def muestra(juegos, ya):
    """De esos juegos, uno de cada placa que no tenga ya uno de ellos en `ya`: el que lleva menos sets. El que tiene placa propia es el de la
    suya."""
    placas = {}
    for juego in juegos:
        placas.setdefault(usos()[juego][0] or juego, []).append(juego)

    def cuesta(juego):
        return len(json.loads(leer("juegos/%s/juego.json" % juego))["sets"]), juego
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


def cambiados(ref):
    """Los archivos que cambiaron desde que esta rama se separó de `ref`, también los que todavía no están en git."""
    res = []
    for orden in (["diff", "--name-only", "--no-renames", "--merge-base", ref, "--"], ["ls-files", "--others", "--exclude-standard"]):
        r = subprocess.run(["git", "-c", "core.quotePath=off"] + orden, cwd=RAIZ, capture_output=True, encoding="utf-8")
        if r.returncode:
            sys.exit("error: git no pudo comparar con %s (di otra con --cambios, o --todo): %s" % (ref, r.stderr.strip()))
        res += r.stdout.splitlines()
    return res


def de_los_juegos(tareas, juegos):
    """Las tareas cortas y, de las de un juego o una placa, las de esos juegos."""
    placas = {placa for j, (placa, _) in usos().items() if j in juegos}

    def toca(nombre):
        de = re.search(r"de (juegos|placas)/([\w-]+)/tests$|ctest de (\w+)$", nombre)
        if not de or de.group(2) == "comun":
            return True
        return de.group(2) in placas if de.group(1) == "placas" else (de.group(2) or de.group(3)) in juegos
    return [t for t in tareas if toca(t[0])]


def solo_de_cps1(juegos):
    """Las variables con que placas/cps1/tests prueba solo esos juegos. Ninguna si están todos los de la placa: así comprueba también que no
    falte ninguno."""
    de_cps1 = {j for j, (placa, _) in usos().items() if placa == "cps1"}
    return {} if de_cps1 <= juegos else {"CPS1_JUEGOS": " ".join(sorted(de_cps1 & juegos))}


# -- Las tareas ------------------------------------------------------------------------------------------------------------------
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
        tareas.append(("compilación y ctest de %s" % juego,
                       [configurar, ["cmake", "--build", build], ["ctest", "--test-dir", build, "--output-on-failure"]]))
    return tareas


def hacer(tarea, entorno, hilos):
    """Corre los pasos de una tarea y dice si pasó. Con varios hilos, lo que escribe se guarda y sale junto al final."""
    nombre, pasos = tarea
    if hilos == 1:
        print("\n== %s" % nombre, flush=True)
        return all(correr(paso, entorno, None) for paso in pasos)
    inicio = time.monotonic()
    with tempfile.TemporaryFile() as salida:
        bien = all(correr(paso, entorno, salida) for paso in pasos)
        salida.seek(0)
        texto = salida.read().decode("utf-8", "replace")
    print("\n== %s: %s en %d s\n%s" % (nombre, "pasó" if bien else "FALLÓ", time.monotonic() - inicio, texto), end="", flush=True)
    return bien


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--hilos", type=int, default=1, metavar="N", help="carpetas que corren a la vez (por omisión, 1)")
    cuales = ap.add_mutually_exclusive_group()
    cuales.add_argument("--cambios", metavar="REF", default="origin/main",
                        help="los juegos que toca lo que cambió desde esa rama o commit (por omisión, origin/main)")
    cuales.add_argument("--todo", action="store_true", help="la batería entera, con todos los juegos: tarda horas")
    args = ap.parse_args()
    hilos = max(1, args.hilos)
    for salida in (sys.stdout, sys.stderr):
        salida.reconfigure(encoding="utf-8", errors="replace")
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
    fuera = ""
    if not args.todo:
        juegos = afectados(cambiados(args.cambios))
        tareas = de_los_juegos(tareas, juegos)
        entorno.update(solo_de_cps1(juegos))
        fuera = ", ".join(sorted(set(usos()) - juegos))
        print("Juegos que se prueban por lo que cambió desde %s: %s" % (args.cambios, ", ".join(sorted(juegos)) or "ninguno"), flush=True)
    if hilos > 1:       # primero las de los juegos y las placas, que son las largas
        tareas.sort(key=lambda t: "de juegos/" not in t[0] and "de placas/" not in t[0])
    with concurrent.futures.ThreadPoolExecutor(hilos) as grupo:
        for (nombre, _), bien in zip(tareas, grupo.map(lambda t: hacer(t, entorno, hilos), tareas)):
            if not bien:
                fallos.append(nombre)
    print()
    for f in fallos:
        print("FALLÓ: %s" % f)
    print("%d fallos" % len(fallos) if fallos else "Todo pasó." if not fuera else "Pasó lo que toca lo que cambió. Sin correr (con --todo "
          "corren): %s." % fuera)
    return 1 if fallos else 0


if __name__ == "__main__":
    sys.exit(main())
