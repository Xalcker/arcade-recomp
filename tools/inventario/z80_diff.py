#!/usr/bin/env python3
"""Compara el Z80 de Simpsons con el núcleo común de retrorecomp que usa Sunset Riders, una instrucción por prueba.

    python tools/inventario/z80_diff.py --simpsons RUTA_REPO --sunset RUTA_REPO [--semillas 4] [--pruebas 100000]
                                        [--trabajo DIR] [--cc clang] [--json ARCHIVO] [--ejemplos]

Compila `z80_uno.c` dos veces (con el Z80 de `simpsons/src/cpu/z80.c` y con el de `sunsetriders-arcade-recomp/src/cpu/z80/z80.c`),
corre las mismas pruebas aleatorias en los dos (estado, memoria y bytes de la instrucción salen de la semilla) y compara el estado
final, las escrituras y los accesos a puertos. Cada prueba que difiere se clasifica por lo que cambia:
  R          el registro R (el único campo distinto)
  orden      las mismas escrituras en otro orden (PUSH, CALL, RST...)
  XY         solo los bits 3 y 5 de F (los no documentados)
  ciclos     la cuenta de ciclos T
  semantica  cualquier otro registro, bandera, PC, SP, IFF, modo, HALT, o una escritura o acceso a puerto distinto
Una prueba puede caer en varias clases. No modifica ningún repo: todo se compila en --trabajo.
Solo biblioteca estándar de Python 3.8 o posterior; hace falta un compilador de C (por omisión, clang).
"""
import argparse
import collections
import json
import os
import subprocess
import sys
import tempfile

CAMPOS = ["bytes", "cyc", "af", "bc", "de", "hl", "af2", "bc2", "de2", "hl2", "ix", "iy", "sp", "pc", "i", "r",
          "iff1", "iff2", "im", "halted"]
CATEGORIAS = ["R", "orden", "XY", "ciclos", "semantica"]
AQUI = os.path.dirname(os.path.abspath(__file__))


def analizar(linea):
    t = linea.split()
    d = dict(zip(CAMPOS, t[:20]))
    w = t[20:]
    i = next(k for k, x in enumerate(w) if x.startswith("P"))
    d["w"] = w[1:i]
    d["p"] = w[i + 1:]
    return d


def clase(bytes_hex):
    b = [int(bytes_hex[i:i + 2], 16) for i in range(0, 8, 2)]
    if b[0] in (0xDD, 0xFD) and b[1] == 0xCB:
        return "%02X CB op=%02X" % (b[0], b[3])
    if b[0] in (0xCB, 0xED, 0xDD, 0xFD):
        return "%02X %02X" % (b[0], b[1])
    return "%02X" % b[0]


def categorias(a, b):
    cats = set()
    otros = False
    for c in CAMPOS:
        if c == "bytes" or a[c] == b[c]:
            continue
        if c == "r":
            cats.add("R")
        elif c == "cyc":
            cats.add("ciclos")
        elif c == "af":
            if a["af"][:2] == b["af"][:2] and (int(a["af"][2:], 16) ^ int(b["af"][2:], 16)) & ~0x28 == 0:
                cats.add("XY")
            else:
                otros = True
        else:
            otros = True
    if a["w"] != b["w"]:
        if sorted(a["w"]) == sorted(b["w"]):
            cats.add("orden")
        else:
            otros = True
    if a["p"] != b["p"]:
        otros = True
    if otros:
        cats.add("semantica")
    return cats


def compilar_comun(cc, trabajo, carpeta, nombre="z80_uno"):
    """Compila `nombre`.c (en esta carpeta) con el núcleo común de `carpeta` (z80.c, z80.h y z80_ops.h; por ejemplo
    `nucleos/z80` de este repo o `src/cpu/z80` de Sunset); devuelve el ejecutable"""
    ext = ".exe" if os.name == "nt" else ""
    exe = os.path.join(trabajo, nombre + "_comun" + ext)
    subprocess.run([cc, "-O1", "-w", "-DCORE_COMUN", "-I", os.path.join(AQUI, "host"), "-I", carpeta, "-o", exe,
                    os.path.join(AQUI, nombre + ".c"), os.path.join(carpeta, "z80.c")], check=True)
    return exe


ORIGEN_SIMPSONS = "d1d271e5eca66cd91ff3477d3b508fe4369f6394"   # `main` de Simpsons con su Z80 propio, antes de adoptar el núcleo común
ARCHIVOS_SIMPSONS = ("src/cpu/z80.c", "src/cpu/z80.h", "src/cpu/z80_ops.h", "src/machine/memlog.c", "src/machine/memlog.h")


def raiz_simpsons_con_su_z80(trabajo, simpsons):
    """La raíz de Simpsons de donde compilar su Z80 propio: la del árbol de trabajo o, si ya adoptó el núcleo común (y quitó
    `src/cpu/z80.c`), una carpeta con los archivos que hacen falta sacados de git, del commit ORIGEN_SIMPSONS"""
    if os.path.exists(os.path.join(simpsons, "src", "cpu", "z80.c")):
        return simpsons
    destino = os.path.join(trabajo, "simpsons_origen")
    for ruta in ARCHIVOS_SIMPSONS:
        r = subprocess.run(["git", "-C", simpsons, "show", "%s:%s" % (ORIGEN_SIMPSONS, ruta)], capture_output=True)
        if r.returncode != 0:
            raise FileNotFoundError("%s (ni en el árbol de trabajo ni en el commit %s de %s)" % (ruta, ORIGEN_SIMPSONS[:8], simpsons))
        os.makedirs(os.path.dirname(os.path.join(destino, ruta)), exist_ok=True)
        with open(os.path.join(destino, ruta), "wb") as f:
            f.write(r.stdout)
    return destino


def compilar(cc, trabajo, simpsons, sunset, nombre="z80_uno", nucleo_comun=None):
    """Compila `nombre`.c (en esta carpeta) con cada núcleo; devuelve los dos ejecutables (Simpsons, común). El de Simpsons es
    su Z80 propio (si ya adoptó el núcleo común, el del commit ORIGEN_SIMPSONS). El común es el de Sunset
    (`src/cpu/z80` o, si ya lo adoptó, `src/nucleos/z80`) salvo que se dé `nucleo_comun`"""
    ext = ".exe" if os.name == "nt" else ""
    fuente = os.path.join(AQUI, nombre + ".c")
    exe_a = os.path.join(trabajo, nombre + "_simpsons" + ext)
    simpsons = raiz_simpsons_con_su_z80(trabajo, simpsons)
    subprocess.run([cc, "-O1", "-w", "-DCORE_SIMPSONS", "-I", os.path.join(simpsons, "src", "cpu"), "-o", exe_a, fuente,
                    os.path.join(simpsons, "src", "cpu", "z80.c"), os.path.join(simpsons, "src", "machine", "memlog.c")],
                   check=True)
    if nucleo_comun is None:
        nucleo_comun = os.path.join(sunset, "src", "cpu", "z80")
        if not os.path.exists(os.path.join(nucleo_comun, "z80.c")):
            nucleo_comun = os.path.join(sunset, "src", "nucleos", "z80")
    return exe_a, compilar_comun(cc, trabajo, nucleo_comun, nombre)


def ejecutar(exe, semilla, n):
    p = subprocess.run([exe, str(semilla), str(n)], capture_output=True, text=True, check=True)
    return p.stdout.splitlines()


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--simpsons", required=True, help="raíz del repo simpsons-arcade-recomp")
    ap.add_argument("--sunset", required=True, help="raíz del repo sunsetriders-arcade-recomp")
    ap.add_argument("--semillas", type=int, default=4)
    ap.add_argument("--pruebas", type=int, default=100000, help="pruebas por semilla")
    ap.add_argument("--trabajo", help="carpeta para los ejecutables (por omisión, una temporal)")
    ap.add_argument("--cc", default="clang")
    ap.add_argument("--json", help="guarda las cuentas por clase de instrucción")
    ap.add_argument("--ejemplos", action="store_true", help="imprime un par de salidas por clase y categoría")
    ap.add_argument("--filas", type=int, default=40, help="filas máximas por tabla")
    args = ap.parse_args(argv)

    trabajo = args.trabajo or tempfile.mkdtemp(prefix="z80_diff_")
    os.makedirs(trabajo, exist_ok=True)
    exe_a, exe_b = compilar(args.cc, trabajo, args.simpsons, args.sunset)

    total = iguales = 0
    por_clase = collections.defaultdict(collections.Counter)   # clase -> categoría -> pruebas
    pruebas_clase = collections.Counter()
    ejemplo = {}
    combos = collections.Counter()
    for s in range(1, args.semillas + 1):
        la, lb = ejecutar(exe_a, s, args.pruebas), ejecutar(exe_b, s, args.pruebas)
        if not (len(la) == len(lb) == args.pruebas):
            print("error: salidas de %d y %d líneas, se esperaban %d" % (len(la), len(lb), args.pruebas), file=sys.stderr)
            return 2
        for x, y in zip(la, lb):
            total += 1
            k = clase(x.split()[0])
            pruebas_clase[k] += 1
            if x == y:
                iguales += 1
                continue
            cats = categorias(analizar(x), analizar(y))
            for c in cats:
                por_clase[k][c] += 1
                ejemplo.setdefault((k, c), (x, y))
            combos[tuple(sorted(cats))] += 1
    print("pruebas: %d; idénticas: %d (%.2f %%); clases de instrucción: %d" % (total, iguales, 100.0 * iguales / total,
                                                                              len(pruebas_clase)))
    print("distintas por categoría (una prueba puede estar en varias): " + ", ".join(
        "%s %d" % (c, sum(v[c] for v in por_clase.values())) for c in CATEGORIAS))
    print("combinaciones más frecuentes: " + "; ".join("%s: %d" % ("+".join(k), v) for k, v in combos.most_common(8)))
    print()
    for cat in ("semantica", "ciclos"):
        filas = [(k, v[cat], pruebas_clase[k]) for k, v in por_clase.items() if v[cat]]
        print("Clases con diferencias de «%s»: %d de %d" % (cat, len(filas), len(pruebas_clase)))
        for k, v, t in sorted(filas, key=lambda f: (-f[1], f[0]))[:args.filas]:
            print("  %-16s %5d de %5d pruebas (%.0f %%)" % (k, v, t, 100.0 * v / t))
        print()
    if args.json:
        with open(args.json, "w", encoding="utf-8", newline="\n") as f:
            json.dump({"pruebas": total, "iguales": iguales,
                       "clases": {k: dict({"pruebas": pruebas_clase[k]},
                                          **{c: por_clase[k][c] for c in CATEGORIAS if por_clase[k][c]})
                                  for k in sorted(pruebas_clase)}}, f, indent=1, sort_keys=True)
    if args.ejemplos:
        for (k, c), (x, y) in list(ejemplo.items())[:12]:
            print("%s [%s]\n  simpsons: %s\n  comun:    %s" % (k, c, x, y))
    return 0


if __name__ == "__main__":
    sys.exit(main())
