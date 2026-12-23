#!/usr/bin/env python3
"""Genera m68k_irq_tabla.h a partir de m68000_ack.txt (ver PROCEDENCIA.md). Solo biblioteca estándar.

    python nucleos/m68k_irq/gen_irq_tabla.py              # escribe la cabecera
    python nucleos/m68k_irq/gen_irq_tabla.py --comprobar  # sale con 1 si la cabecera no es la que saldría
"""
import os
import sys

AQUI = os.path.dirname(os.path.abspath(__file__))
DATOS = os.path.join(AQUI, "m68000_ack.txt")
CABECERA = os.path.join(AQUI, "m68k_irq_tabla.h")


def leer(ruta=DATOS):
    """[(valor, máscara, ((total, k), ...))] en el orden del archivo; k = -1 si ningún acceso precede al muestreo"""
    entradas = []
    with open(ruta, encoding="utf-8") as f:
        for linea in f:
            if linea.startswith("#") or "|" not in linea:
                continue
            cabeza, caminos = linea.split("|")
            valor, mascara = cabeza.split()[:2]
            puntos = {}
            for camino in caminos.split():
                partes = camino.split("/")
                total, k = int(partes[0]), -1 if partes[1] == "-" else int(partes[1])
                if puntos.setdefault(total, k) != k:
                    raise SystemExit("gen_irq_tabla.py: dos puntos distintos para el mismo total: %s" % linea.strip())
            entradas.append((int(valor, 16), int(mascara, 16), tuple(sorted(puntos.items()))))
    return entradas


def generar(entradas):
    inicio, caminos = {}, []
    for _, _, lista in entradas:
        if lista not in inicio:
            inicio[lista] = len(caminos)
            caminos.extend(lista)
    res = ["/* Generado por gen_irq_tabla.py desde m68000_ack.txt. No editar a mano. Procedencia y licencia: PROCEDENCIA.md */",
           "", "/* {ciclos de la instrucción, punto de muestreo desde su comienzo (-1: ningún acceso antes)} */",
           "static const struct { unsigned short total; short k; } CAMINOS[%d] = {" % len(caminos)]
    for i in range(0, len(caminos), 8):
        res.append("    " + " ".join("{%d,%d}," % c for c in caminos[i:i + 8]))
    res += ["};", "", "/* {valor, máscara, primer camino, cuántos}: vale la primera con (opcode & máscara) == valor */",
            "static const struct { unsigned short valor, mascara, primero, n; } ENTRADAS[%d] = {" % len(entradas)]
    for i in range(0, len(entradas), 4):
        res.append("    " + " ".join("{0x%04x,0x%04x,%d,%d}," % (v, m, inicio[l], len(l)) for v, m, l in entradas[i:i + 4]))
    res.append("};")
    return "\n".join(res) + "\n"


def main():
    texto = generar(leer())
    if "--comprobar" in sys.argv[1:]:
        with open(CABECERA, encoding="utf-8", newline="") as f:
            return 0 if f.read() == texto else 1
    with open(CABECERA, "w", encoding="utf-8", newline="\n") as f:
        f.write(texto)
    return 0


if __name__ == "__main__":
    sys.exit(main())
