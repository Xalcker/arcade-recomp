#!/usr/bin/env python3
"""Corre en local lo mismo que el CI: las pruebas de Python y la compilación de cada juego con CMake (y su ctest).

    python tools/pruebas.py [--hilos N]

Con --hilos N corre a la vez N carpetas de pruebas (o compilaciones), que no dependen unas de otras: son las mismas. Lo que dice cada una
sale junto, cuando termina. Sin la opción, una tras otra. Con las ROM y MAME, en un equipo de 16 GB no pases de 2: sin memoria, MAME y clang
fallan de una forma que parece un error del código (docs/LECCIONES.md).

Necesita Python 3, cmake, ninja y clang. Sin variables de entorno no usa ROMs. Con <ID>_ROMS (SNOWBROS_ROMS, XMEN_ROMS,
TMNT2_ROMS, SSRIDERS_ROMS...), CPS1_ROMS, MAME_EXE o SST_M68K se activan además las pruebas que las usan
(ver placas/comun/tests/compuertas.py y placas/cps1/tests/test_cps1.py). Con SDL3_DIR (o SDL3 donde CMake lo encuentre) se
compila y prueba también la ventana común (frontal/README.md). Compila en build/pruebas/<juego>, aparte de tus otros builds.
Sale con 0 si todo pasa y con 1 si algo falla.
"""
import argparse
import concurrent.futures
import glob
import os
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
    hilos = max(1, ap.parse_args().hilos)
    if os.environ.get("SOLO_PADRE"):
        print("error: SOLO_PADRE está puesta y las pruebas de los juegos no correrían con todos sus sets. Quítala.", file=sys.stderr)
        return 2
    for salida in (sys.stdout, sys.stderr):
        salida.reconfigure(encoding="utf-8", errors="replace")
    entorno = dict(os.environ, PYTHONUTF8="1")
    tareas, fallos = pruebas_de_python(), []
    faltan = [h for h in ("cmake", "ninja", "clang") if not shutil.which(h)]
    if faltan:
        fallos.append("no se compiló nada: falta %s en el PATH" % ", ".join(faltan))
    else:
        tareas += compilaciones(entorno)
    if hilos > 1:       # primero las de los juegos y las placas, que son las largas
        tareas.sort(key=lambda t: "de juegos/" not in t[0] and "de placas/" not in t[0])
    with concurrent.futures.ThreadPoolExecutor(hilos) as grupo:
        for (nombre, _), bien in zip(tareas, grupo.map(lambda t: hacer(t, entorno, hilos), tareas)):
            if not bien:
                fallos.append(nombre)
    print()
    for f in fallos:
        print("FALLÓ: %s" % f)
    print("%d fallos" % len(fallos) if fallos else "Todo pasó.")
    return 1 if fallos else 0


if __name__ == "__main__":
    sys.exit(main())
