#!/usr/bin/env python3
"""Corre las SingleStepTests del Z80 contra el núcleo de Simpsons y el común de retrorecomp (el que usa Sunset Riders).

    python tools/inventario/z80_sst.py --sst RUTA/testroms/z80/v1 --simpsons RUTA_REPO --sunset RUTA_REPO
                                       [--archivos SUBCADENA] [--trabajo DIR] [--cc clang] [--json ARCHIVO]
                                       [--hilos 8] [--filas 40] [--ejemplos]
    python tools/inventario/z80_sst.py --sst RUTA/testroms/z80/v1 --nucleo nucleos/z80    (solo el núcleo común de esa carpeta)

`--sst` es la carpeta con los `*.json.gz` de https://github.com/SingleStepTests/z80 (la baja `make testroms` de retrorecomp, con el
commit fijado en `shared/testroms.py`). Cada prueba da los registros, la RAM y los puertos antes y después de UNA instrucción, y
sus ciclos T. `z80_sst.c` la ejecuta en cada núcleo y aquí se compara todo; lo que difiere se clasifica así:
  regs        un registro (o IFF, IM, PC, SP) distinto
  banderas    F distinto en bits que no son el 3 ni el 5
  XY          F distinto solo en los bits 3 y 5 (los no documentados)
  R           el registro R
  wz, q, p, ei  los registros internos (solo en el núcleo común: el de Simpsons no los modela y no se comparan)
  ciclos      la cuenta de ciclos T
  orden       las mismas escrituras en otro orden (PUSH, CALL, RST...)
  escrituras  otras escrituras a la RAM
  puertos     otros accesos a puertos (dirección, valor o sentido)
Una prueba puede caer en varias clases; `pasa` es la que no cae en ninguna. No modifica ningún repo ni las pruebas: todo se compila
en --trabajo. Solo biblioteca estándar de Python 3.8 o posterior; hace falta un compilador de C (por omisión, clang).
"""
import argparse
import collections
import concurrent.futures
import gzip
import json
import os
import subprocess
import sys
import tempfile

AQUI = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, AQUI)
import z80_diff  # noqa: E402

NUCLEOS = ("simpsons", "comun")
CLASES = ["regs", "banderas", "XY", "R", "wz", "q", "p", "ei", "ciclos", "orden", "escrituras", "puertos"]
REGS = ["a", "b", "c", "d", "e", "h", "l", "i"]
REGS16 = ["af_", "bc_", "de_", "hl_", "ix", "iy", "sp", "pc"]
SALIDA = ["cyc", "a", "f", "b", "c", "d", "e", "h", "l", "i", "r", "af_", "bc_", "de_", "hl_", "ix", "iy", "sp", "pc",
          "iff1", "iff2", "im", "wz", "q", "p", "ei", "halted"]


def linea_entrada(t):
    """La prueba como la lee z80_sst.c"""
    s = t["initial"]
    v = [s["pc"], s["sp"], s["a"], s["b"], s["c"], s["d"], s["e"], s["f"], s["h"], s["l"], s["i"], s["r"], s["ei"], s["wz"],
         s["ix"], s["iy"], s["af_"], s["bc_"], s["de_"], s["hl_"], s["im"], s["p"], s["q"], s["iff1"], s["iff2"]]
    v.append(len(s["ram"]))
    for a, x in s["ram"]:
        v += [a, x]
    lect = [p for p in t.get("ports", []) if p[2] == "r"]
    v.append(len(lect))
    for a, x, _ in lect:
        v += [a, x]
    return " ".join(map(str, v))


def analizar_salida(linea):
    tok = linea.split()
    d = dict(zip(SALIDA, map(int, tok[:len(SALIDA)])))
    resto = tok[len(SALIDA):]
    assert resto[0] == "W"
    n = int(resto[1])
    d["w"] = [(int(resto[2 + 2 * k]), int(resto[3 + 2 * k])) for k in range(n)]
    resto = resto[2 + 2 * n:]
    assert resto[0] == "P"
    m = int(resto[1])
    d["p_io"] = [(int(resto[2 + 3 * k]), int(resto[3 + 3 * k]), int(resto[4 + 3 * k])) for k in range(m)]
    return d


def clases_de(t, o, modela_interno):
    """Las clases en que cae la prueba `t` (dict de SingleStepTests) si el núcleo dio `o`"""
    fin = t["final"]
    cl = set()
    for r in REGS + REGS16 + ["iff1", "iff2", "im"]:
        if o[r] != fin[r]:
            cl.add("regs")
    if o["f"] != fin["f"]:
        cl.add("XY" if (o["f"] ^ fin["f"]) & ~0x28 == 0 else "banderas")
    if o["r"] != fin["r"]:
        cl.add("R")
    if modela_interno:
        for r in ("wz", "q", "p", "ei"):
            if o[r] != fin[r]:
                cl.add(r)
    if o["cyc"] != len(t["cycles"]):
        cl.add("ciclos")
    # el tercer campo de cada ciclo es "r/w en la 1.ª y 2.ª posición; m (memoria) en la 3.ª, i/o (puerto) en la 4.ª"
    esperadas = [(c[0], c[1]) for c in t["cycles"] if c[2][1] == "w" and c[2][2] == "m"]
    if o["w"] != esperadas:
        cl.add("orden" if sorted(o["w"]) == sorted(esperadas) else "escrituras")
    ports = [(0 if p[2] == "r" else 1, p[0], p[1]) for p in t.get("ports", [])]
    if o["p_io"] != ports:
        cl.add("puertos")
    return cl


def procesar(arg):
    """Un archivo de pruebas, en cada núcleo de `exes` (pares nombre, ejecutable): {núcleo: {clase: pruebas, "pasa": n,
    "pruebas": n}} y un ejemplo por clase"""
    ruta, exes = arg
    with gzip.open(ruta, "rt", encoding="utf-8") as f:
        pruebas = json.load(f)
    entrada = "\n".join(linea_entrada(t) for t in pruebas) + "\n"
    res = {}
    ejemplos = {}
    for nombre, exe in exes:
        p = subprocess.run([exe], input=entrada, capture_output=True, text=True, check=True)
        lineas = p.stdout.splitlines()
        if len(lineas) != len(pruebas):
            raise RuntimeError("%s: %d resultados para %d pruebas en %s" % (ruta, len(lineas), len(pruebas), nombre))
        cuenta = collections.Counter()
        for t, l in zip(pruebas, lineas):
            o = analizar_salida(l)
            cl = clases_de(t, o, nombre == "comun")
            cuenta["pruebas"] += 1
            if not cl:
                cuenta["pasa"] += 1
            if not cl - {"R"}:
                cuenta["pasa_sin_R"] += 1
            if not cl - {"R", "XY"}:
                cuenta["pasa_sin_R_XY"] += 1
            for c in cl:
                cuenta[c] += 1
                ejemplos.setdefault((nombre, c), (t["name"], l))
        res[nombre] = dict(cuenta)
    return os.path.basename(ruta)[:-len(".json.gz")], res, ejemplos


def familia(nombre):
    """llana, CB, ED, DD, FD, DDCB o FDCB, a partir del nombre del archivo ("dd cb __ 46", "ed b0", "3e")"""
    p = nombre.split()
    if p[0] in ("dd", "fd") and len(p) > 1 and p[1] == "cb":
        return p[0].upper() + "CB"
    if p[0] in ("cb", "ed", "dd", "fd") and len(p) > 1:
        return p[0].upper()
    return "llana"


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--sst", required=True, help="carpeta con los *.json.gz de las SingleStepTests del Z80 (testroms/z80/v1)")
    ap.add_argument("--simpsons", help="raíz del repo simpsons-arcade-recomp (con --sunset; no hace falta con --nucleo)")
    ap.add_argument("--sunset", help="raíz del repo sunsetriders-arcade-recomp (con --simpsons; no hace falta con --nucleo)")
    ap.add_argument("--nucleo", help="carpeta del núcleo común (z80.c, z80.h y z80_ops.h; por ejemplo nucleos/z80 de este repo): "
                                     "corre solo ese núcleo y no hacen falta --simpsons ni --sunset")
    ap.add_argument("--archivos", help="solo los archivos cuyo nombre contenga esta subcadena")
    ap.add_argument("--trabajo", help="carpeta para los ejecutables (por omisión, una temporal)")
    ap.add_argument("--cc", default="clang")
    ap.add_argument("--hilos", type=int, default=min(8, os.cpu_count() or 1))
    ap.add_argument("--json", help="guarda las cuentas por archivo")
    ap.add_argument("--filas", type=int, default=40, help="filas máximas por tabla")
    ap.add_argument("--ejemplos", action="store_true", help="imprime una salida de ejemplo por núcleo y clase")
    args = ap.parse_args(argv)
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8")   # con `python -I` no vale PYTHONIOENCODING

    if not args.nucleo and not (args.simpsons and args.sunset):
        ap.error("hace falta --nucleo, o --simpsons y --sunset")
    trabajo = args.trabajo or tempfile.mkdtemp(prefix="z80_sst_")
    os.makedirs(trabajo, exist_ok=True)
    if args.nucleo:
        exes = [("comun", z80_diff.compilar_comun(args.cc, trabajo, args.nucleo, "z80_sst"))]
    else:
        exes = list(zip(NUCLEOS, z80_diff.compilar(args.cc, trabajo, args.simpsons, args.sunset, "z80_sst")))
    archivos = sorted(f for f in os.listdir(args.sst) if f.endswith(".json.gz") and (not args.archivos or args.archivos in f))
    if not archivos:
        print("error: no hay archivos *.json.gz en %s" % args.sst, file=sys.stderr)
        return 2
    trabajos = [(os.path.join(args.sst, f), exes) for f in archivos]
    porarchivo = {}
    ejemplos = {}
    with concurrent.futures.ProcessPoolExecutor(max_workers=args.hilos) as ex:
        for nombre, res, ej in ex.map(procesar, trabajos, chunksize=4):
            porarchivo[nombre] = res
            for k, v in ej.items():
                ejemplos.setdefault(k, (nombre,) + v)

    for nucleo in [n for n, _ in exes]:
        total = sum(r[nucleo]["pruebas"] for r in porarchivo.values())
        pasan = sum(r[nucleo].get("pasa", 0) for r in porarchivo.values())
        limpios = sum(1 for r in porarchivo.values() if r[nucleo].get("pasa", 0) == r[nucleo]["pruebas"])
        print("== Núcleo %s ==" % ("de Simpsons" if nucleo == "simpsons" else "común (%s)" % (args.nucleo if args.nucleo else "Sunset")))
        print("pruebas: %d; pasan: %d (%.2f %%); archivos sin ningún fallo: %d de %d" % (
            total, pasan, 100.0 * pasan / total, limpios, len(porarchivo)))
        sin_r = sum(r[nucleo].get("pasa_sin_R", 0) for r in porarchivo.values())
        sin_rxy = sum(r[nucleo].get("pasa_sin_R_XY", 0) for r in porarchivo.values())
        print("sin contar R: %d (%.2f %%); sin contar R ni los bits 3 y 5 de F: %d (%.2f %%)" % (
            sin_r, 100.0 * sin_r / total, sin_rxy, 100.0 * sin_rxy / total))
        print("pruebas que fallan por clase (una puede estar en varias): " + ", ".join(
            "%s %d" % (c, sum(r[nucleo].get(c, 0) for r in porarchivo.values()))
            for c in CLASES if any(r[nucleo].get(c, 0) for r in porarchivo.values())))
        fam = collections.defaultdict(lambda: [0, 0, 0, 0])
        for n, r in porarchivo.items():
            x = fam[familia(n)]
            x[0] += 1
            x[1] += r[nucleo]["pruebas"]
            x[2] += r[nucleo].get("pasa", 0)
            x[3] += r[nucleo].get("pasa", 0) == r[nucleo]["pruebas"]
        print("por familia (archivos, archivos limpios, pruebas, pasan): " + "; ".join(
            "%s %d/%d, %d/%d" % (k, v[3], v[0], v[2], v[1]) for k, v in sorted(fam.items())))
        malos = sorted(((n, r[nucleo]) for n, r in porarchivo.items() if r[nucleo].get("pasa", 0) != r[nucleo]["pruebas"]),
                       key=lambda x: (x[1].get("pasa", 0) - x[1]["pruebas"], x[0]))
        print("archivos con fallos: %d" % len(malos))
        for n, r in malos[:args.filas]:
            print("  %-12s %4d de %4d pasan; %s" % (n, r.get("pasa", 0), r["pruebas"], ", ".join(
                "%s %d" % (c, r[c]) for c in CLASES if r.get(c))))
        if len(malos) > args.filas:
            print("  ... y %d más (usa --filas o --json)" % (len(malos) - args.filas))
        print()
    if args.json:
        with open(args.json, "w", encoding="utf-8", newline="\n") as f:
            json.dump(porarchivo, f, indent=1, sort_keys=True)
    if args.ejemplos:
        for (nucleo, c), (n, nombre_test, l) in sorted(ejemplos.items()):
            print("%s [%s] %s (%s)\n  salida: %s" % (nucleo, c, n, nombre_test, l))
    return 0


if __name__ == "__main__":
    sys.exit(main())
