#!/usr/bin/env python3
"""Comprueba que el K053260 de Simpsons sobre el núcleo común hace lo mismo que su copia propia de antes.

    python tools/inventario/k053260_adaptador.py --simpsons RUTA_REPO [--origen COMMIT] [--escenarios 200]
                                                 [--trabajo DIR] [--cc clang]

RUTA_REPO es el repo de Simpsons con el adaptador (src/sound/k053260.c y src/nucleos/k053260/k260.c). La copia de antes se saca
con `git show` del commit --origen (por omisión, ORIGEN_SIMPSONS: `main` de Simpsons tras #12 y #13, antes de adoptar el núcleo). Se
compilan las dos con `k053260_adaptador.c`, que hace las mismas operaciones al azar en las dos y exige resultados idénticos.
Hace falta un compilador de C; el repo de Simpsons no se modifica.
Código de salida: 0 si todo es igual, 1 si hay diferencias, 2 si falta algo.
"""
import argparse
import os
import subprocess
import sys
import tempfile

AQUI = os.path.dirname(os.path.abspath(__file__))
ORIGEN_SIMPSONS = "8403af30df0a4a8c4e038b2180cbbc9dfc83bf19"
FUNCIONES = ("k053260_reset", "k053260_main_write", "k053260_main_read", "k053260_write", "k053260_read", "k053260_sample")


def sacar_original(trabajo, raiz, origen):
    destino = os.path.join(trabajo, "orig")
    os.makedirs(destino, exist_ok=True)
    for nombre in ("k053260.c", "k053260.h"):
        r = subprocess.run(["git", "-C", raiz, "show", "%s:src/sound/%s" % (origen, nombre)], capture_output=True)
        if r.returncode != 0:
            raise FileNotFoundError("src/sound/%s en el commit %s de %s" % (nombre, origen[:8], raiz))
        with open(os.path.join(destino, nombre), "wb") as f:
            f.write(r.stdout)
    return destino


def main(argv=None):
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8")
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--simpsons", required=True, help="raíz del repo simpsons-arcade-recomp (con el adaptador)")
    ap.add_argument("--origen", default=ORIGEN_SIMPSONS, help="commit de Simpsons con la copia propia de antes")
    ap.add_argument("--escenarios", type=int, default=200)
    ap.add_argument("--trabajo", help="carpeta de trabajo (por omisión, una temporal)")
    ap.add_argument("--cc", default="clang")
    args = ap.parse_args(argv)

    adaptador = os.path.join(args.simpsons, "src", "sound", "k053260.c")
    nucleo = os.path.join(args.simpsons, "src", "nucleos", "k053260", "k260.c")
    for ruta in (adaptador, nucleo):
        if not os.path.exists(ruta):
            print("falta %s" % ruta, file=sys.stderr)
            return 2
    trabajo = args.trabajo or tempfile.mkdtemp(prefix="k053260_adaptador_")
    os.makedirs(trabajo, exist_ok=True)
    try:
        orig = sacar_original(trabajo, args.simpsons, args.origen)
    except FileNotFoundError as e:
        print("falta %s" % e, file=sys.stderr)
        return 2
    defs = ["-D%s=orig_%s" % (n, n) for n in FUNCIONES] + ["-Dg_k053260=orig_g_k053260", "-DK053260=OrigK053260",
                                                          "-DK053260Voice=OrigK053260Voice"]
    objeto = os.path.join(trabajo, "orig_k053260.o")
    subprocess.run([args.cc, "-O1", "-w", "-c", *defs, "-o", objeto, os.path.join(orig, "k053260.c")], check=True)
    exe = os.path.join(trabajo, "k053260_adaptador" + (".exe" if os.name == "nt" else ""))
    subprocess.run([args.cc, "-O1", "-w", "-I", trabajo, "-I", os.path.dirname(adaptador), "-o", exe,
                    os.path.join(AQUI, "k053260_adaptador.c"), adaptador, nucleo, objeto], check=True)
    r = subprocess.run([exe, str(args.escenarios)], capture_output=True, encoding="utf-8")
    print(r.stdout, end="")
    return 0 if r.returncode == 0 else 1


if __name__ == "__main__":
    sys.exit(main())
