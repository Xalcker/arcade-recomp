#!/usr/bin/env python3
"""Corre en local lo mismo que el CI: las pruebas de Python y la compilación de cada juego con CMake (y su ctest).

    python tools/pruebas.py

Necesita Python 3, cmake, ninja y clang (con clang++). Sin variables de entorno no usa ROMs. Con <ID>_ROMS (SNOWBROS_ROMS, XMEN_ROMS,
TMNT2_ROMS, SIMPSONS_ROMS y SS_ROMS, la de Sunset Riders), CPS1_ROMS, MAME_EXE o SST_M68K se activan además las pruebas que las usan
(ver placas/comun/tests/compuertas.py y placas/cps1/tests/test_cps1.py). Con SDL3_DIR (o SDL3 donde CMake lo encuentre) se
compila y prueba también la ventana común (frontal/README.md). Compila en build/pruebas/<juego>, aparte de tus otros builds.
Sale con 0 si todo pasa y con 1 si algo falla.
"""
import glob
import os
import re
import shutil
import subprocess
import sys

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def roms_de(juego, cmake, entorno):
    """La carpeta del set padre, para ARCADE_ROMS de CMake, o "" si no se dio: la de <ID>_ROMS o, en los juegos de CPS1, la que lleva
    su nombre dentro de CPS1_ROMS. `cmake` es el texto de su CMakeLists.txt."""
    de_cps1 = "/placas/cps1/" in cmake
    roms = entorno.get("CPS1_ROMS" if de_cps1 else "SS_ROMS" if juego == "ssriders" else juego.upper() + "_ROMS", "")
    if roms and de_cps1:
        roms = os.path.join(roms, juego)
    return os.path.abspath(roms).replace(os.sep, "/") if roms else ""


def correr(comando, entorno):
    return subprocess.run(comando, cwd=RAIZ, env=entorno).returncode == 0


def en_raiz(*patron):
    """Rutas relativas a la raíz, con «/», que cumplen el patrón."""
    return sorted(os.path.relpath(r, RAIZ).replace(os.sep, "/") for r in glob.glob(os.path.join(RAIZ, *patron)))


def pruebas_de_python(entorno, fallos):
    carpetas = ["tools/alta", "tools/oraculo", "tools/inventario"]
    carpetas += [c for c in en_raiz("nucleos", "*") if os.path.isdir(os.path.join(RAIZ, c))]
    carpetas += ["frontal/tests", "arcade/tests"]
    carpetas += en_raiz("placas", "*", "tests")
    carpetas += en_raiz("juegos", "*", "tests")
    for carpeta in carpetas:
        print("\n== pruebas de %s" % carpeta, flush=True)
        if not correr([sys.executable, "-m", "unittest", "discover", "-s", carpeta], entorno):
            fallos.append("pruebas de %s" % carpeta)


def compilaciones(entorno, fallos):
    faltan = [h for h in ("cmake", "ninja", "clang") if not shutil.which(h)]
    if faltan:
        fallos.append("no se compiló nada: falta %s en el PATH" % ", ".join(faltan))
        return
    for lista in en_raiz("juegos", "*", "CMakeLists.txt"):
        fuente = os.path.dirname(lista).replace(os.sep, "/")
        juego = os.path.basename(fuente)
        build = "build/pruebas/%s" % juego
        configurar = ["cmake", "-S", fuente, "-B", build, "-G", "Ninja", "-DCMAKE_C_COMPILER=clang", "-DCMAKE_BUILD_TYPE=Release"]
        with open(os.path.join(RAIZ, lista), encoding="utf-8") as f:
            cmake = f.read()
        if re.search(r"^project\([^)]*\bCXX\b", cmake, re.MULTILINE):
            # El C y el C++ con el mismo compilador, o los objetos pueden no enlazar entre sí
            configurar.append("-DCMAKE_CXX_COMPILER=clang++")
        # Siempre se pasa, también vacía: CMake la guarda en su caché y si no, quedaría la de la corrida anterior
        configurar.append("-DARCADE_ROMS=%s" % roms_de(juego, cmake, entorno))
        print("\n== compilación de %s" % juego, flush=True)
        pasos = (configurar, ["cmake", "--build", build], ["ctest", "--test-dir", build, "--output-on-failure"])
        if not all(correr(paso, entorno) for paso in pasos):
            fallos.append("compilación o ctest de %s" % juego)


def main():
    if len(sys.argv) > 1:
        print(__doc__)
        return 2
    if os.environ.get("SOLO_PADRE"):
        print("error: SOLO_PADRE está puesta y las pruebas de los juegos no correrían con todos sus sets. Quítala.", file=sys.stderr)
        return 2
    entorno = dict(os.environ, PYTHONUTF8="1")
    fallos = []
    pruebas_de_python(entorno, fallos)
    compilaciones(entorno, fallos)
    print()
    for f in fallos:
        print("FALLÓ: %s" % f)
    print("%d fallos" % len(fallos) if fallos else "Todo pasó.")
    return 1 if fallos else 0


if __name__ == "__main__":
    sys.exit(main())
