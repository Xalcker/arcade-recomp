#!/usr/bin/env python3
"""Genera la tabla de sets del cargador común (placas/comun/src/roms.h) de cada juego, desde su ficha.md.

    python placas/comun/tools/sets_desde_ficha.py                  todos los juegos
    python placas/comun/tools/sets_desde_ficha.py sf2 xmen         los que se digan
    python placas/comun/tools/sets_desde_ficha.py --comprobar      no escribe: sale con 1 si alguna tabla no está al día

La ficha es la fuente única de nombres, tamaños, CRC-32, SHA-1 y desplazamientos. Lo que no trae, cómo entra cada archivo en su
región, lo dice el regiones.py de la placa (placas/<placa>/tools/) o, si el juego tiene placa propia, el del juego
(juegos/<id>/tools/):

  JUEGOS       los juegos de esa placa
  CABECERA     el .h de la placa con sus regiones
  REGIONES     {región de la ficha: (constante de C, modo de carga)}; lo que no está aquí no se pide
  NOMBRE       el RomJuego de C que se define
  ARCHIVO      (opcional) el .c, con %s para el id; si no, %s_sets.c
  COMUNES      (opcional) True: los trozos que llevan todos los sets van una sola vez
  opciones(set)        (opcional) los bits de RomSet.opciones, en C
  filas(set, roms)     (opcional) los trozos de un set, si no basta con REGIONES: [(rom, región, modo, bits07, desde, largo, desp)]
  definicion(juego)    (opcional) la definición final, si no es un RomJuego a secas (usa JUEGO, que ya está definido)
"""
import glob
import importlib.util
import os
import sys

AQUI = os.path.dirname(os.path.abspath(__file__))
RAIZ = os.path.dirname(os.path.dirname(os.path.dirname(AQUI)))
sys.path.insert(0, os.path.join(RAIZ, "tools", "alta"))
import comun  # noqa: E402

YO = "placas/comun/tools/sets_desde_ficha.py"


def placas():
    """{juego: el módulo regiones.py de su placa}"""
    res = {}
    for ruta in sorted(glob.glob(os.path.join(RAIZ, "placas", "*", "tools", "regiones.py")) +
                       glob.glob(os.path.join(RAIZ, "juegos", "*", "tools", "regiones.py"))):
        nombre = "regiones_" + os.path.basename(os.path.dirname(os.path.dirname(ruta))).replace("-", "_")
        spec = importlib.util.spec_from_file_location(nombre, ruta)
        modulo = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(modulo)
        for juego in modulo.JUEGOS:
            res[juego] = modulo
    return res


def filas_simples(placa, roms):
    """Los trozos de un set en el que cada archivo entra entero, con el modo de su región."""
    return [(r, r.region, placa.REGIONES[r.region][1], 0, 0, r.tam, int(r.offset or "0", 16))
            for r in roms if r.region in placa.REGIONES and r.estado != "nodump"]


def cadena(texto):
    return '"%s"' % texto.replace("\\", "\\\\").replace('"', '\\"')


def en_c(placa, fila):
    r, region, modo, bits07, desde, largo, desp = fila
    merge = cadena(r.merge) if r.merge and r.merge != r.nombre else "0"
    return "    { %s, %s, 0x%x, 0x%su, %s,\n      %s, %s, %d, 0x%x, 0x%x, 0x%x }," % (
        cadena(r.nombre), merge, r.tam, r.crc, cadena(r.sha1), placa.REGIONES[region][0], modo, bits07, desde, largo, desp)


def ruta_de(juego, placa):
    return os.path.join(RAIZ, "juegos", juego, "src", getattr(placa, "ARCHIVO", "%s_sets.c").replace("%s", juego))


def generar(juego, placa):
    with open(os.path.join(RAIZ, "juegos", juego, "ficha.md"), encoding="utf-8") as f:
        _, _, sets, errores = comun.parsear_ficha(f.read())
    if errores:
        raise SystemExit("\n".join(errores))
    nombres = sorted(sets, key=lambda s: (s != juego, s))  # el padre primero
    filas = {}
    for s in nombres:
        propias = placa.filas(s, sets[s][1]) if hasattr(placa, "filas") else filas_simples(placa, sets[s][1])
        filas[s] = [en_c(placa, f) for f in propias]
    comunes = []
    if getattr(placa, "COMUNES", False):
        comunes = [f for f in filas[juego] if all(f in filas[s] for s in nombres)]

    out = [
        "/*",
        " * Tabla de sets de %s. GENERADA por %s" % (juego, YO),
        " * desde juegos/%s/ficha.md: no la edites. Nombres, tamaños, CRC-32 y SHA-1 de MAME 0.289; no lleva ningún dato de" % juego,
        " * las ROM.",
        " */",
        '#include "%s"' % placa.CABECERA,
        "",
    ]
    if comunes:
        out += ["/* Los que llevan todos los sets */", "static const RomTrozo comunes[] = {"] + comunes + ["};", ""]
    for s in nombres:
        out += ["static const RomTrozo t_%s[] = {" % s] + [f for f in filas[s] if f not in comunes] + ["};", ""]
    out.append("static const RomSet sets[] = {")
    for s in nombres:
        sin_volcado = sum(1 for r in sets[s][1] if r.region in placa.REGIONES and r.estado == "nodump")
        opciones = placa.opciones(s) if hasattr(placa, "opciones") else "0"
        out.append("    { %s, t_%s, ROM_N(t_%s), %d, %s }," % (cadena(s), s, s, sin_volcado, opciones))
    out += ["};", ""]
    cuerpo = "{ %s, sets, ROM_N(sets), %s }" % (cadena(juego), "comunes, ROM_N(comunes)" if comunes else "0, 0")
    if hasattr(placa, "definicion"):
        out.append(placa.definicion(juego).replace("JUEGO", cuerpo))
    else:
        out.append("const RomJuego %s = %s;" % (placa.NOMBRE, cuerpo))
    out.append("")
    return "\n".join(out)


def main(argv):
    comprobar = "--comprobar" in argv
    todos = placas()
    juegos = [a for a in argv if a != "--comprobar"] or sorted(todos)
    if any(j not in todos for j in juegos):
        print(__doc__)
        return 2
    mal = 0
    for juego in juegos:
        ruta = ruta_de(juego, todos[juego])
        texto = generar(juego, todos[juego])
        if comprobar:
            actual = None
            if os.path.isfile(ruta):
                with open(ruta, encoding="utf-8", newline="") as f:
                    actual = f.read()
            if actual != texto:
                print("no está al día: %s" % ruta)
                mal = 1
            continue
        with open(ruta, "w", encoding="utf-8", newline="\n") as f:
            f.write(texto)
        print("%s: %d sets" % (ruta, texto.count("static const RomTrozo t_")))
    return mal


if __name__ == "__main__":
    comun.configurar_salida()
    sys.exit(main(sys.argv[1:]))
