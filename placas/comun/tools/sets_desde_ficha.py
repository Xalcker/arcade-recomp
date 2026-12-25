#!/usr/bin/env python3
"""Genera la tabla de sets de cada juego (placas/comun/src/arcade_maquina.h) y la de las ROM de cada set (roms.h), desde su ficha.md.

    python placas/comun/tools/sets_desde_ficha.py                  todos los juegos
    python placas/comun/tools/sets_desde_ficha.py sf2 xmen         los que se digan
    python placas/comun/tools/sets_desde_ficha.py --comprobar      no escribe: sale con 1 si alguna tabla no está al día

La ficha es la fuente única del año, el padre, el fabricante, el título, los jugadores y los botones de cada set, y de los nombres,
tamaños, CRC-32, SHA-1 y desplazamientos de sus archivos. Lo que no trae lo dice el regiones.py de la placa
(placas/<placa>/tools/) o, si el juego tiene placa propia, el del juego (juegos/<id>/tools/):

  CABECERA     el .h de la placa con sus regiones y sus máquinas
  NOMBRE       el ArcadeSets de C que se define
  MAQUINA      la ArcadeMaquina de C de todos los sets, o maquina(hz): la de un juego cuya CPU principal va a ese reloj
  REGIONES     {región de la ficha: (constante de C, modo de carga)}; lo que no está aquí no se pide. Vacío si el juego tiene su
               propio cargador
  ARCHIVO      (opcional) el .c, con %s para el id; si no, %s_sets.c
  COMUNES      (opcional) True: los trozos que llevan todos los sets van una sola vez
  JUGADORES    (opcional) {set: cuántos}, donde la placa hace a propósito algo distinto de MAME
  opciones(set)        (opcional) los bits de ArcadeSet.opciones, en C
  filas(roms, raro)    (opcional) los trozos de un set, si no basta con REGIONES: [(rom, región, modo, bits07, desde, largo, desp)].
                       `raro` es lo que juegos/<id>/tools/rarezas.py diga de ese set en RAREZAS, o {}

Los juegos de una placa no se anotan en ningún lado: son los que la incluyen en su CMakeLists.txt.
"""
import glob
import importlib.util
import os
import re
import sys

AQUI = os.path.dirname(os.path.abspath(__file__))
RAIZ = os.path.dirname(os.path.dirname(os.path.dirname(AQUI)))
sys.path.insert(0, os.path.join(RAIZ, "tools", "alta"))
import comun  # noqa: E402

YO = "placas/comun/tools/sets_desde_ficha.py"


def modulo_de(ruta):
    """El módulo de Python de esa ruta. Hay varios con el mismo nombre de archivo, uno por placa o por juego."""
    partes = os.path.normpath(ruta).split(os.sep)
    nombre = "%s_%s" % (os.path.splitext(partes[-1])[0], partes[-3].replace("-", "_"))
    spec = importlib.util.spec_from_file_location(nombre, ruta)
    modulo = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(modulo)
    return modulo


def juegos_de(placa):
    """Los juegos de una placa compartida, en orden alfabético: los que incluyen su .cmake."""
    incluye = re.compile(r"^\s*include\([^)]*/placas/%s/" % re.escape(placa), re.MULTILINE)
    res = []
    for ruta in sorted(glob.glob(os.path.join(RAIZ, "juegos", "*", "CMakeLists.txt"))):
        with open(ruta, encoding="utf-8") as f:
            if incluye.search(f.read()):
                res.append(os.path.basename(os.path.dirname(ruta)))
    return res


def placas():
    """{juego: el módulo regiones.py de su placa}"""
    res = {}
    for ruta in glob.glob(os.path.join(RAIZ, "placas", "*", "tools", "regiones.py")):
        modulo = modulo_de(ruta)
        for juego in juegos_de(os.path.basename(os.path.dirname(os.path.dirname(ruta)))):
            res[juego] = modulo
    for ruta in glob.glob(os.path.join(RAIZ, "juegos", "*", "tools", "regiones.py")):
        res[os.path.basename(os.path.dirname(os.path.dirname(ruta)))] = modulo_de(ruta)
    return res


def rarezas(juego):
    """{set: lo que su placa necesita saber para cargarlo}, o {} si el juego no trae rarezas.py."""
    ruta = os.path.join(RAIZ, "juegos", juego, "tools", "rarezas.py")
    return modulo_de(ruta).RAREZAS if os.path.isfile(ruta) else {}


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


def maquina_de(juego, placa, cpu):
    """El nombre en C de la máquina del juego. `cpu` es el campo «CPU principal» de su ficha."""
    if not hasattr(placa, "maquina"):
        return placa.MAQUINA
    reloj = re.search(r"^- Reloj del dispositivo en MAME: (\d+) Hz", cpu, re.MULTILINE)
    if not reloj:
        raise SystemExit("%s: la ficha no dice el reloj de la CPU principal" % juego)
    return placa.maquina(int(reloj.group(1)))


def tabla_en_c(filas):
    """Las filas de la tabla de sets con sus columnas alineadas, como en MAME."""
    anchos = [max(len(f[i]) for f in filas) for i in range(len(filas[0]) - 1)]
    return ["    %s%s)," % ("".join((c + " ").ljust(a + 1) for c, a in zip(f, anchos)), f[-1]) for f in filas]


def generar(juego, placa):
    with open(os.path.join(RAIZ, "juegos", juego, "ficha.md"), encoding="utf-8") as f:
        _, campos, sets, errores = comun.parsear_ficha(f.read())
    tabla, mas = comun.tabla_de_sets(campos.get("Sets", ""))
    errores += mas
    if set(tabla) != set(sets):
        errores.append("%s: la tabla de sets de la ficha y las listas de archivos no tienen los mismos" % juego)
    if errores:
        raise SystemExit("\n".join(errores))
    nombres = sorted(sets, key=lambda s: (s != juego, s))  # el padre primero
    raros = rarezas(juego)
    if set(raros) - set(sets) or (raros and not hasattr(placa, "filas")):
        raise SystemExit("%s: rarezas.py dice algo que no se usaría: %s" % (juego, ", ".join(sorted(set(raros) - set(sets)) or raros)))
    filas = {}
    for s in nombres:
        propias = placa.filas(sets[s][1], raros.get(s, {})) if hasattr(placa, "filas") else filas_simples(placa, sets[s][1])
        filas[s] = [en_c(placa, f) for f in propias]
    comunes = []
    if getattr(placa, "COMUNES", False):
        comunes = [f for f in filas[juego] if all(f in filas[s] for s in nombres)]

    out = [
        "/*",
        " * Tabla de sets de %s. GENERADA por %s" % (juego, YO),
        " * desde juegos/%s/ficha.md: no la edites. Datos de MAME 0.289; no lleva ningún dato de las ROM." % juego,
        " */",
        '#include "%s"' % placa.CABECERA,
        "",
    ]
    if comunes:
        out += ["/* Los que llevan todos los sets */", "static const RomTrozo comunes[] = {"] + comunes + ["};", ""]
    for s in nombres if placa.REGIONES else ():
        out += ["static const RomTrozo t_%s[] = {" % s] + [f for f in filas[s] if f not in comunes] + ["};", ""]
    maquina = maquina_de(juego, placa, campos["CPU principal"])
    otros = getattr(placa, "JUGADORES", {})
    if set(otros) - set(sets):
        raise SystemExit("%s: JUGADORES nombra sets que no están en la ficha" % juego)
    game = []
    for s in nombres:
        t = tabla[s]
        columnas = ["%s(%s," % ("GAME" if placa.REGIONES else "GAME_SIN_ROMS", cadena(t.anio)), s + ",",
                    (cadena(t.padre) if t.padre else "NULL") + ",", maquina + ",", "%s," % otros.get(s, t.jugadores), t.botones + ",",
                    (placa.opciones(s) if hasattr(placa, "opciones") else "0") + ",", cadena(t.fabricante) + ","]
        if placa.REGIONES:
            sin_volcado = sum(1 for r in sets[s][1] if r.region in placa.REGIONES and r.estado == "nodump")
            columnas += [cadena(t.titulo) + ",", "%d" % sin_volcado]
        else:
            columnas.append(cadena(t.titulo))
        game.append(columnas)
    out += ["/* Año, set, padre, máquina, jugadores, botones, opciones, fabricante, título%s */" % (
                " y cuántas de sus ROM no tiene volcadas MAME" if placa.REGIONES else ""),
            "static const ArcadeSet sets[] = {"] + tabla_en_c(game) + ["};", ""]
    cuerpo = "{ %s, sets, %d, %s }" % (cadena(juego), len(nombres), "comunes, ROM_N(comunes)" if comunes else "NULL, 0")
    out += ["const ArcadeSets %s = %s;" % (placa.NOMBRE, cuerpo), ""]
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
        print("%s: %d sets" % (ruta, texto.count("\n    GAME")))
    return mal


if __name__ == "__main__":
    comun.configurar_salida()
    sys.exit(main(sys.argv[1:]))
