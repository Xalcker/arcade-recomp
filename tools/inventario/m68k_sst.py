#!/usr/bin/env python3
"""Corre las SingleStepTests del 68000 contra el núcleo común (nucleos/m68k) o contra el que lleva Sunset Riders.

    python tools/inventario/m68k_sst.py --sst RUTA/testroms/680x0/68000/v1 (--nucleo nucleos/m68k [--host DIR [--incluir DIR]...] | --sunset RUTA_REPO)
                                        [--modo interprete|recomp|bus] [--familias SUBCADENA] [--trabajo DIR]
                                        [--cc clang] [--hilos 8] [--json ARCHIVO]

Con `--nucleo` compila `pruebas/m68ktest.c` del propio núcleo (copia sin cambios del de retrorecomp) con la placa mínima de
`pruebas/`; con `--sunset`, el `tests/cpu/m68ktest.c` y el `src/cpu/m68k/m68k.c` del repo de Sunset (o, ya adoptado el núcleo
común, el que tenga en `src/cpu/m68k`).

`--sst` es la carpeta con los `*.json.gz` de https://github.com/SingleStepTests/680x0 (la baja `make testroms` de retrorecomp, con el
commit fijado en `shared/testroms.py`). Compila `tests/cpu/m68ktest.c` de Sunset con su `src/cpu/m68k/m68k.c` y corre cada familia de
instrucciones por el mismo camino que `shared/sst.py` de retrorecomp:
  interprete  estado final, ciclos y RAM de cada prueba (por omisión)
  recomp      cada instrucción como la ejecuta el código generado (las funciones k_* de m68k_ops.h, sin cola de prefetch)
  bus         además, la secuencia de accesos al bus (dirección, tamaño, sentido y valor), ciclo a ciclo
El núcleo de Simpsons es otro (el CPU de Konami 053248, parecido al 6809) y no tiene SingleStepTests: no entra aquí.
No modifica ningún repo ni las pruebas. Solo biblioteca estándar de Python 3.8 o posterior; hace falta un compilador de C.
"""
import argparse
import concurrent.futures
import gzip
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile

MODOS = {"interprete": [], "recomp": ["--recomp"], "bus": ["--bus"]}


def compilar(cc, trabajo, sunset):
    exe = os.path.join(trabajo, "m68ktest_sunset" + (".exe" if os.name == "nt" else ""))
    inc = [os.path.join(sunset, "src", d) for d in ("machine", os.path.join("cpu", "m68k"), os.path.join("cpu", "z80"), "common")]
    cmd = [cc, "-O2", "-std=gnu99", "-w", "-D_CRT_SECURE_NO_WARNINGS"]
    for d in inc + [os.path.join(sunset, "tests", "cpu")]:
        cmd += ["-I", d]
    cmd += ["-o", exe, os.path.join(sunset, "tests", "cpu", "m68ktest.c"), os.path.join(sunset, "src", "cpu", "m68k", "m68k.c")]
    subprocess.run(cmd, check=True)
    return exe


def compilar_nucleo(cc, trabajo, nucleo, host=None, extra=()):
    """El núcleo común (nucleos/m68k) con el arnés de SingleStepTests y la placa mínima de nucleos/m68k/pruebas, o, con
    `host`, con el m68k_host.h y la cabecera de la placa de un juego (la carpeta que los tiene, por ejemplo placas/konami-tmnt2/src, con --incluir juegos/tmnt2/src);
    `extra`, carpetas de cabeceras más que pide esa placa (por ejemplo nucleos/er5911)"""
    exe = os.path.join(trabajo, "m68ktest_" + ("host" if host else "nucleo") + (".exe" if os.name == "nt" else ""))
    pruebas = os.path.join(nucleo, "pruebas")
    nucleos = os.path.dirname(os.path.abspath(nucleo))
    # Los -I van en este orden: la carpeta del juego primero, para que su m68k_host.h tape al de pruebas/. Al final, las
    # cabeceras que comparten las placas con 68000 (m68k_vectores.h y las del chasis)
    incluir = ([host] if host else []) + list(extra) + [pruebas, nucleo, os.path.join(nucleos, "m68k_placa"),
                                                        os.path.join(os.path.dirname(nucleos), "placas", "comun", "src")]
    # El arnés se compila desde otra carpeta: en Windows, un #include entre comillas busca antes que en los -I junto a todos los archivos
    # que llevaron hasta él, y en pruebas/ está el m68k_host.h de la placa mínima. Con él, el arnés y el núcleo no verían la misma
    # estructura
    arnes = shutil.copy(os.path.join(pruebas, "m68ktest.c"), trabajo) if host else os.path.join(pruebas, "m68ktest.c")
    # El marco del error de dirección es distinto en las SingleStepTests y en MAME: el núcleo sigue a MAME, y aquí se le pide el de ellas
    cmd = [cc, "-O2", "-std=gnu99", "-w", "-D_CRT_SECURE_NO_WARNINGS", "-DM68K_ERROR_COMO_SST"]
    for d in incluir:
        cmd += ["-I", d]
    cmd += ["-o", exe, arnes, os.path.join(nucleo, "m68k.c")]
    subprocess.run(cmd, check=True)
    return exe


def cuenta(texto):
    """La última palabra «pasan/total» del texto (0/1 si no hay: se cayó, cuenta como falla)"""
    c = "0/1"
    for w in texto.split():
        if re.search(r"[0-9]/[0-9]", w):
            c = w
    p, t = c.split("/", 1)
    return int(re.sub(r"\D", "", p) or 0), int(re.sub(r"\D", "", t) or 0)


def familia(arg):
    exe, ruta, opciones = arg
    nombre = os.path.basename(ruta)[:-len(".json.gz")]
    with gzip.open(ruta, "rb") as f:
        datos = f.read()
    p = subprocess.run([exe, "-", "--name", nombre] + opciones, input=datos, capture_output=True)
    pasan, total = cuenta(p.stdout.decode("utf-8", "replace"))
    return nombre, pasan, total


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--sst", required=True, help="carpeta con los *.json.gz de las SingleStepTests del 68000 (testroms/680x0/68000/v1)")
    ap.add_argument("--sunset", help="raíz del repo sunsetriders-arcade-recomp (su copia del núcleo y su arnés)")
    ap.add_argument("--nucleo", help="carpeta del núcleo común (nucleos/m68k de este repo), en lugar de la copia de Sunset")
    ap.add_argument("--host", help="con --nucleo: la carpeta con el m68k_host.h y la cabecera de la placa de un juego "
                                   "(placas/konami-tmnt2/src), en lugar de la placa mínima de pruebas/")
    ap.add_argument("--incluir", action="append", default=[],
                    help="con --host: otra carpeta de cabeceras que pide la placa (por ejemplo nucleos/er5911); se puede repetir")
    ap.add_argument("--modo", choices=sorted(MODOS), default="interprete")
    ap.add_argument("--familias", help="solo las familias cuyo nombre contenga esta subcadena")
    ap.add_argument("--trabajo", help="carpeta para el ejecutable (por omisión, una temporal)")
    ap.add_argument("--cc", default="clang")
    ap.add_argument("--hilos", type=int, default=min(8, os.cpu_count() or 1))
    ap.add_argument("--json", help="guarda las cuentas por familia")
    args = ap.parse_args(argv)
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8")   # con `python -I` no vale PYTHONIOENCODING

    trabajo = args.trabajo or tempfile.mkdtemp(prefix="m68k_sst_")
    os.makedirs(trabajo, exist_ok=True)
    if bool(args.sunset) == bool(args.nucleo):
        print("error: da exactamente uno de --sunset y --nucleo", file=sys.stderr)
        return 2
    if args.host and not args.nucleo:
        print("error: --host solo se usa con --nucleo", file=sys.stderr)
        return 2
    exe = compilar_nucleo(args.cc, trabajo, args.nucleo, args.host, args.incluir) if args.nucleo else compilar(args.cc, trabajo, args.sunset)
    archivos = sorted(f for f in os.listdir(args.sst) if f.endswith(".json.gz") and (not args.familias or args.familias in f))
    if not archivos:
        print("error: no hay archivos *.json.gz en %s" % args.sst, file=sys.stderr)
        return 2
    trabajos = [(exe, os.path.join(args.sst, f), MODOS[args.modo]) for f in archivos]
    with concurrent.futures.ThreadPoolExecutor(max_workers=args.hilos) as ex:
        res = list(ex.map(familia, trabajos))
    total = sum(t for _, _, t in res)
    pasan = sum(p for _, p, _ in res)
    limpias = [n for n, p, t in res if p == t]
    print("68000 %s, modo %s: %d de %d pruebas (%.2f %%); familias sin ningún fallo: %d de %d" % (
        ("común, con la placa de %s" % args.host if args.host else "común") if args.nucleo else "de Sunset", args.modo, pasan, total, 100.0 * pasan / total, len(limpias), len(res)))
    for n, p, t in sorted(res, key=lambda x: (x[1] - x[2], x[0])):
        if p != t:
            print("  %-14s %5d de %5d" % (n, p, t))
    if args.json:
        with open(args.json, "w", encoding="utf-8", newline="\n") as f:
            json.dump({n: {"pasan": p, "pruebas": t} for n, p, t in res}, f, indent=1, sort_keys=True)
    return 0 if pasan == total else 1


if __name__ == "__main__":
    sys.exit(main())
