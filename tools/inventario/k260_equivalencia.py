#!/usr/bin/env python3
"""Comprueba que la copia común del K053260 (nucleos/k053260) da lo mismo que la de cada juego.

    python tools/inventario/k260_equivalencia.py [--sunset RUTA_REPO] [--simpsons RUTA_REPO] [--escenarios 200]
                                                 [--trabajo DIR] [--cc clang]

Compila `k260_equivalencia.c` una vez por juego y lo corre: con las mismas escrituras al azar, las muestras, el estado de las
voces y la lectura de la ROM por 0x2E tienen que ser idénticos (ver el comentario de ese archivo). Con Sunset se compara
también la estructura entera. Hace falta un compilador de C; los repos de los juegos no se modifican.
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


def compilar_sunset(cc, trabajo, raiz):
    """Compila ss_k053260.c con sus nombres cambiados (sunset renombra las cinco funciones y los dos tipos) y el arnés."""
    fuente = os.path.join(raiz, "src", "machine", "ss_k053260.c")
    cabecera_dir = os.path.dirname(fuente)
    if not os.path.exists(fuente):
        raise FileNotFoundError(fuente)
    defs = ["-D%s=ss_%s" % (n, n) for n in RENOMBRES] + ["-DK260=SsK260", "-DK260Voz=SsK260Voz"]
    objeto = os.path.join(trabajo, "ss_k053260.o")
    subprocess.run([cc, "-O1", "-w", "-c", "-I", cabecera_dir, *defs, "-o", objeto, fuente], check=True)
    exe = os.path.join(trabajo, "k260_equivalencia_sunset" + (".exe" if os.name == "nt" else ""))
    subprocess.run([cc, "-O1", "-w", "-DCONTRA_SUNSET", "-I", NUCLEO, "-I", cabecera_dir, "-o", exe,
                    os.path.join(AQUI, "k260_equivalencia.c"), os.path.join(NUCLEO, "k260.c"), objeto], check=True)
    return exe


def compilar_simpsons(cc, trabajo, raiz):
    fuente = os.path.join(raiz, "src", "sound", "k053260.c")
    if not os.path.exists(fuente):
        raise FileNotFoundError(fuente)
    exe = os.path.join(trabajo, "k260_equivalencia_simpsons" + (".exe" if os.name == "nt" else ""))
    subprocess.run([cc, "-O1", "-w", "-DCONTRA_SIMPSONS", "-I", NUCLEO, "-I", os.path.dirname(fuente), "-o", exe,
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
