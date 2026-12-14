#!/usr/bin/env python3
"""Compara las dos copias del K053260 con las mismas escrituras y atribuye las diferencias.

    python tools/inventario/k053260_variantes.py --simpsons RUTA_REPO --sunset RUTA_REPO [--escenarios 200]
                                                 [--trabajo DIR] [--cc clang]

Compila `k053260_diff.c` con la copia de Simpsons (`src/sound/k053260.c`) y la de Sunset (`src/machine/ss_k053260.c`) y mide
cuántas muestras salen distintas con escrituras aleatorias, por modos (PCM, apagar teclas, bucle, inversión, ADPCM). Después repite
la medida con copias de la de Simpsons a las que este script cambia el texto, para acercarlas a la de Sunset de una en una:
  pan     tabla de pan y mezcla como Sunset: multiplicadores de 16 bits y desplazamiento de 15
  keyon   la voz en ADPCM empieza en la posición 1
  keyoff  al apagar una tecla se ponen a cero la posición y la salida
Los cambios son de texto sobre una copia en --trabajo: no se toca ningún repo. Solo biblioteca estándar; hace falta un compilador de C.
"""
import argparse
import itertools
import os
import re
import subprocess
import sys
import tempfile

AQUI = os.path.dirname(os.path.abspath(__file__))
PATRON = re.compile(r"modo (\d) \((.*?)\): \d+ escenarios; con alguna muestra distinta: (\d+) \(([\d.]+) %\); "
                    r"muestras distintas: (\d+) de (\d+) \(([\d.]+) %\); diferencia máxima: (\d+)")


def variante(texto, pan, keyon, keyoff):
    t = texto
    if pan:
        t = re.sub(r"static const uint8_t pan_tab\[8\]\[2\] = \{.*?\};",
                   "static const int32_t pan_tab[8][2] = {\n"
                   "    { 0, 0 }, { 65536, 0 }, { 59870, 26656 }, { 53684, 37950 },\n"
                   "    { 46341, 46341 }, { 37950, 53684 }, { 26656, 59870 }, { 0, 65536 }\n};",
                   t, flags=re.S)
        t = t.replace("sl += (v->output * v->volume * pan_tab[v->pan][0]) >> 6;",
                      "sl += (v->output * (v->volume * pan_tab[v->pan][0])) >> 15;")
        t = t.replace("sr += (v->output * v->volume * pan_tab[v->pan][1]) >> 6;",
                      "sr += (v->output * (v->volume * pan_tab[v->pan][1])) >> 15;")
    if keyon:
        t = t.replace("    v->position = 0;\n    v->counter = 0x1000 - 64;",
                      "    v->position = v->kadpcm ? 1 : 0;\n    v->counter = 0x1000 - 64;")
    if keyoff:
        t = t.replace("                k->v[i].playing = 0;\n        }\n        k->keyon = d;",
                      "                { k->v[i].playing = 0; k->v[i].position = 0; k->v[i].output = 0; }\n        }\n        k->keyon = d;")
    return t


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--simpsons", required=True, help="raíz del repo simpsons-arcade-recomp")
    ap.add_argument("--sunset", required=True, help="raíz del repo sunsetriders-arcade-recomp")
    ap.add_argument("--escenarios", type=int, default=200)
    ap.add_argument("--trabajo", help="carpeta de trabajo (por omisión, una temporal)")
    ap.add_argument("--cc", default="clang")
    args = ap.parse_args(argv)

    trabajo = args.trabajo or tempfile.mkdtemp(prefix="k053260_")
    os.makedirs(trabajo, exist_ok=True)
    simp = os.path.join(args.simpsons, "src", "sound", "k053260.c")
    sun = os.path.join(args.sunset, "src", "machine", "ss_k053260.c")
    original = open(simp, encoding="utf-8").read()
    ext = ".exe" if os.name == "nt" else ""
    for pan, keyon, keyoff in itertools.product((0, 1), repeat=3):
        nombre = "pan%d_keyon%d_keyoff%d" % (pan, keyon, keyoff)
        v = variante(original, pan, keyon, keyoff)
        if (pan or keyon or keyoff) and v == original:
            print("%s: el cambio de texto no se aplicó; revisa los patrones de variante()" % nombre, file=sys.stderr)
            return 2
        fuente = os.path.join(trabajo, "k053260_%s.c" % nombre)
        with open(fuente, "w", encoding="utf-8", newline="\n") as f:
            f.write(v)
        exe = os.path.join(trabajo, "k053260_%s%s" % (nombre, ext))
        subprocess.run([args.cc, "-O1", "-w", "-I", os.path.dirname(simp), "-I", os.path.dirname(sun), "-o", exe,
                        os.path.join(AQUI, "k053260_diff.c"), fuente, sun], check=True)
        salida = subprocess.run([exe, str(args.escenarios)], capture_output=True, encoding="utf-8", check=True).stdout
        print("== pan=%d keyon=%d keyoff=%d%s" % (pan, keyon, keyoff, "  (copia de Simpsons sin cambios)" if not (pan or keyon or keyoff) else ""))
        for linea in salida.splitlines():
            m = PATRON.match(linea)
            if not m:
                print("   ?", linea)
                continue
            print("   modo %s %-16s escenarios distintos %3s (%5s %%)  muestras distintas %5s %%  diferencia máxima %s" % (
                m.group(1), m.group(2), m.group(3), m.group(4), m.group(7), m.group(8)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
