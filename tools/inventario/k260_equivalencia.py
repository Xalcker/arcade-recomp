#!/usr/bin/env python3
"""Comprueba que la copia común del K053260 (nucleos/k053260) da lo mismo que la de cada juego.

    python tools/inventario/k260_equivalencia.py [--sunset RUTA_REPO] [--simpsons RUTA_REPO] [--escenarios 200]
                                                 [--trabajo DIR] [--cc clang]

Compila `k260_equivalencia.c` una vez por juego y lo corre: con las mismas escrituras al azar, las muestras, el estado de las
voces y la lectura de la ROM por 0x2E tienen que ser idénticos (ver el comentario de ese archivo). Con Sunset se compara
también la estructura entera. Hace falta un compilador de C; los repos de los juegos no se modifican.
La copia de Sunset es `src/machine/ss_k053260.c`; si ya no está en el árbol de trabajo (Sunset adoptó el núcleo común y la quitó),
se saca del commit de origen del núcleo (ORIGEN_SUNSET) con `git show`, así que la comparación sigue siendo contra el original.
Con Simpsons pasa lo mismo: su `src/sound/k053260.c` ahora es un adaptador sobre el núcleo, y la copia propia de antes se saca del
commit ORIGEN_SIMPSONS (el adaptador completo se compara en `k053260_adaptador.py`).
Código de salida: 0 si todo es igual, 1 si hay diferencias, 2 si falta algo.
"""
import argparse
import os
import subprocess
import sys
import tempfile

AQUI = os.path.dirname(os.path.abspath(__file__))
NUCLEO = os.path.join(os.path.dirname(os.path.dirname(AQUI)), "nucleos", "k053260")
RENOMBRES = ("k260_reiniciar", "k260_escribir", "k260_estado", "k260_leer_rom", "k260_muestra")
ORIGEN_SUNSET = "72e62165d0d8fee3b0d56729604ce223b6eeac6b"   # commit de Sunset de donde salió el núcleo (ver PROCEDENCIA.md)
ORIGEN_SIMPSONS = "8403af30df0a4a8c4e038b2180cbbc9dfc83bf19"  # `main` de Simpsons con su copia propia, tras #12 y #13, antes de adoptar el núcleo


def carpeta_sunset(trabajo, raiz):
    """Carpeta con ss_k053260.c y ss_k053260.h: la del árbol de trabajo de Sunset o, si ya no están, la del commit de origen."""
    carpeta = os.path.join(raiz, "src", "machine")
    if os.path.exists(os.path.join(carpeta, "ss_k053260.c")):
        return carpeta
    destino = os.path.join(trabajo, "sunset_origen")
    os.makedirs(destino, exist_ok=True)
    for nombre in ("ss_k053260.c", "ss_k053260.h"):
        r = subprocess.run(["git", "-C", raiz, "show", "%s:src/machine/%s" % (ORIGEN_SUNSET, nombre)], capture_output=True)
        if r.returncode != 0:
            raise FileNotFoundError("%s (ni en el árbol de trabajo ni en el commit %s de %s)" % (nombre, ORIGEN_SUNSET[:8], raiz))
        with open(os.path.join(destino, nombre), "wb") as f:
            f.write(r.stdout)
    return destino


def compilar_sunset(cc, trabajo, raiz):
    """Compila ss_k053260.c con sus nombres cambiados (sunset renombra las cinco funciones y los dos tipos) y el arnés."""
    cabecera_dir = carpeta_sunset(trabajo, raiz)
    fuente = os.path.join(cabecera_dir, "ss_k053260.c")
    defs = ["-D%s=ss_%s" % (n, n) for n in RENOMBRES] + ["-DK260=SsK260", "-DK260Voz=SsK260Voz"]
    objeto = os.path.join(trabajo, "ss_k053260.o")
    subprocess.run([cc, "-O1", "-w", "-c", "-I", cabecera_dir, *defs, "-o", objeto, fuente], check=True)
    exe = os.path.join(trabajo, "k260_equivalencia_sunset" + (".exe" if os.name == "nt" else ""))
    subprocess.run([cc, "-O1", "-w", "-DCONTRA_SUNSET", "-I", NUCLEO, "-I", cabecera_dir, "-o", exe,
                    os.path.join(AQUI, "k260_equivalencia.c"), os.path.join(NUCLEO, "k260.c"), objeto], check=True)
    return exe


def carpeta_simpsons(trabajo, raiz):
    """Carpeta con k053260.c y k053260.h de la copia propia de Simpsons: la del árbol de trabajo o, si ya es el adaptador
    sobre el núcleo común (incluye k260.h), la del commit ORIGEN_SIMPSONS."""
    carpeta = os.path.join(raiz, "src", "sound")
    fuente = os.path.join(carpeta, "k053260.c")
    if not os.path.exists(fuente):
        raise FileNotFoundError(fuente)
    with open(os.path.join(carpeta, "k053260.h"), encoding="utf-8", errors="replace") as f:
        es_adaptador = "k260.h" in f.read()
    if not es_adaptador:
        return carpeta
    destino = os.path.join(trabajo, "simpsons_origen")
    os.makedirs(destino, exist_ok=True)
    for nombre in ("k053260.c", "k053260.h"):
        r = subprocess.run(["git", "-C", raiz, "show", "%s:src/sound/%s" % (ORIGEN_SIMPSONS, nombre)], capture_output=True)
        if r.returncode != 0:
            raise FileNotFoundError("%s (el árbol de trabajo ya es el adaptador y el commit %s no está en %s)" % (nombre, ORIGEN_SIMPSONS[:8], raiz))
        with open(os.path.join(destino, nombre), "wb") as f:
            f.write(r.stdout)
    return destino


def compilar_simpsons(cc, trabajo, raiz):
    carpeta = carpeta_simpsons(trabajo, raiz)
    fuente = os.path.join(carpeta, "k053260.c")
    exe = os.path.join(trabajo, "k260_equivalencia_simpsons" + (".exe" if os.name == "nt" else ""))
    subprocess.run([cc, "-O1", "-w", "-DCONTRA_SIMPSONS", "-I", NUCLEO, "-I", carpeta, "-o", exe,
                    os.path.join(AQUI, "k260_equivalencia.c"), os.path.join(NUCLEO, "k260.c"), fuente], check=True)
    return exe


def correr(exe, escenarios):
    r = subprocess.run([exe, str(escenarios)], capture_output=True, encoding="utf-8")
    return r.returncode, r.stdout


def main(argv=None):
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8")   # con -I no vale PYTHONIOENCODING, y la salida lleva acentos
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--sunset", help="raíz del repo sunsetriders-arcade-recomp")
    ap.add_argument("--simpsons", help="raíz del repo simpsons-arcade-recomp")
    ap.add_argument("--escenarios", type=int, default=200)
    ap.add_argument("--trabajo", help="carpeta de trabajo (por omisión, una temporal)")
    ap.add_argument("--cc", default="clang")
    args = ap.parse_args(argv)
    if not (args.sunset or args.simpsons):
        print("indica al menos --sunset o --simpsons", file=sys.stderr)
        return 2
    trabajo = args.trabajo or tempfile.mkdtemp(prefix="k260_")
    os.makedirs(trabajo, exist_ok=True)
    resultado = 0
    for nombre, raiz, compilar in (("Sunset", args.sunset, compilar_sunset), ("Simpsons", args.simpsons, compilar_simpsons)):
        if not raiz:
            continue
        try:
            exe = compilar(args.cc, trabajo, raiz)
        except FileNotFoundError as e:
            print("falta %s" % e, file=sys.stderr)
            return 2
        codigo, salida = correr(exe, args.escenarios)
        print("== copia común contra la de %s" % nombre)
        print(salida, end="")
        if codigo != 0:
            resultado = 1
    return resultado


if __name__ == "__main__":
    sys.exit(main())
