#!/usr/bin/env python3
"""Genera, desde la ficha.md de cada juego, lo que el repo necesita saber de sus sets:

  src/<id>_sets.c   la tabla de sets (placas/comun/src/arcade_maquina.h) y las ROM de cada uno (roms.h), para el propio juego
  juego.json        los mismos sets y archivos, para el programa `arcade` (arcade/), que los lee antes de compilar el juego

    python placas/comun/tools/sets_desde_ficha.py                  todos los juegos
    python placas/comun/tools/sets_desde_ficha.py sf2 xmen         los que se digan
    python placas/comun/tools/sets_desde_ficha.py --comprobar      no escribe: sale con 1 si alguno no está al día

La ficha es la fuente única del año, el padre, el fabricante, el título, los jugadores y los botones de cada set, y de los nombres,
tamaños, CRC-32, SHA-1 y desplazamientos de sus archivos. Lo que no trae lo dice el regiones.py de la placa
(placas/<placa>/tools/) o, si el juego tiene placa propia, el del juego (juegos/<id>/tools/):

  CABECERA     el .h de la placa con sus regiones y sus máquinas
  NOMBRE       el ArcadeSets de C que se define
  MAQUINA      la ArcadeMaquina de C de todos los sets, o maquina(hz, giro, chips): la de un juego cuya CPU principal va a ese reloj, cuya
               pantalla va girada esos grados y que lleva además esos chips, por su etiqueta en MAME
  REGIONES     {región de la ficha: (constante de C, modo de carga)}; lo que no está aquí no se pide
  ARCHIVO      (opcional) el .c, con %s para el id; si no, %s_sets.c
  COMUNES      (opcional) True: los trozos que llevan todos los sets van una sola vez
  JUGADORES    (opcional) {set: cuántos}, donde la placa hace a propósito algo distinto de MAME
  DIPS_DE_F2   (opcional) los (banco, máscara) de los interruptores que ya mueve F2: no salen en el menú
  opciones(set)        (opcional) los bits de ArcadeSet.opciones, en C
  filas(roms, raro)    (opcional) los trozos de un set, si no basta con REGIONES: [(rom, región, modo, bits07, desde, largo, desp)].
                       `raro` es lo que juegos/<id>/tools/rarezas.py diga de ese set en RAREZAS, o {}

Los juegos de una placa no se anotan en ningún lado: son los que la incluyen en su CMakeLists.txt.
"""
import glob
import importlib.util
import json
import os
import re
import sys

AQUI = os.path.dirname(os.path.abspath(__file__))
RAIZ = os.path.dirname(os.path.dirname(os.path.dirname(AQUI)))
sys.path.insert(0, os.path.join(RAIZ, "tools", "alta"))
import comun  # noqa: E402

sys.path.insert(0, AQUI)
import dips_menu  # noqa: E402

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


def maquina_de(juego, placa, cpu, video, chips):
    """El nombre en C de la máquina del juego. `cpu`, `video` y `chips` son los campos «CPU principal», «Vídeo» y «CPU de sonido y chips» de su
    ficha."""
    if not hasattr(placa, "maquina"):
        return placa.MAQUINA
    reloj = re.search(r"^- Reloj del dispositivo en MAME: (\d+) Hz", cpu, re.MULTILINE)
    giro = re.search(r"^- Pantalla .* rotación (\d+),", video, re.MULTILINE)
    if not reloj or not giro:
        raise SystemExit("%s: la ficha no dice el reloj de la CPU principal o la rotación de la pantalla" % juego)
    return placa.maquina(int(reloj.group(1)), int(giro.group(1)), re.findall(r"^- .* \(`(\w+)`, \w+\): ", chips, re.MULTILINE))


def tabla_en_c(filas):
    """Las filas de la tabla de sets con sus columnas alineadas, como en MAME."""
    anchos = [max(len(f[i]) for f in filas) for i in range(len(filas[0]) - 1)]
    return ["    %s%s)," % ("".join((c + " ").ljust(a + 1) for c, a in zip(f, anchos)), f[-1]) for f in filas]


def leer(juego, placa):
    """(campos de la ficha, su tabla de sets, los archivos de cada set, los sets con el padre primero, los trozos de cada set)"""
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
    trozos = {s: placa.filas(sets[s][1], raros.get(s, {})) if hasattr(placa, "filas") else filas_simples(placa, sets[s][1])
              for s in nombres}
    otros = getattr(placa, "JUGADORES", {})
    if set(otros) - set(sets):
        raise SystemExit("%s: JUGADORES nombra sets que no están en la ficha" % juego)
    for s, jugadores in otros.items():
        tabla[s] = tabla[s]._replace(jugadores=str(jugadores))
    return campos, tabla, sets, nombres, trozos


def sin_volcado(placa, roms):
    """Cuántos de los archivos que la placa usa no los tiene volcados MAME."""
    return sum(1 for r in roms if r.region in placa.REGIONES and r.estado == "nodump")


def otros_nombres(r, sets):
    """Con qué otros nombres busca el cargador ese archivo: los que lleva en los demás sets. El de un dispositivo, además, a secas y junto a la
    carpeta (placas/comun/src/roms.c)."""
    suyos = {o.nombre for _, roms in sets.values() for o in roms if (o.tam, o.crc) == (r.tam, r.crc)} - {r.nombre}
    return sorted(suyos) + comun.otros_nombres_de_dispositivo(r.nombre)


def generar_json(juego, placa):
    """juego.json: la fila de cada set y los archivos que pide el cargador del juego, con los otros nombres con los que lo busca
    («tambien»). Un archivo por línea, para leer los cambios."""
    _, tabla, sets, nombres, trozos = leer(juego, placa)
    texto = lambda s: json.dumps(s, ensure_ascii=False)
    de_sets = []
    for s in nombres:
        t = tabla[s]
        roms = []
        for r in (f[0] for f in trozos[s]):
            tambien = otros_nombres(r, sets)
            linea = '        {"nombre": %s%s, "tam": %d, "crc": "%s"}' % (
                texto(r.nombre), ', "tambien": %s' % texto(tambien) if tambien else "", r.tam, r.crc)
            if linea not in roms:
                roms.append(linea)
        de_sets.append("\n".join([
            "    {",
            '      "set": %s, "padre": %s, "anio": %s, "fabricante": %s,' % (
                texto(s), texto(t.padre) if t.padre else "null", texto(t.anio), texto(t.fabricante)),
            '      "titulo": %s,' % texto(t.titulo),
            '      "jugadores": %s, "botones": %s, "sin_volcado": %d,' % (t.jugadores, t.botones, sin_volcado(placa, sets[s][1])),
            '      "roms": [',
            ",\n".join(roms),
            "      ]",
            "    }"]))
    return '{\n  "generado": "por %s desde ficha.md: no lo edites",\n  "id": %s,\n  "sets": [\n%s\n  ]\n}\n' % (
        YO, texto(juego), ",\n".join(de_sets))


def interruptores_en_c(juego, placa, almacenamiento, nombres):
    """([líneas de C], los cuatro últimos campos de ArcadeSets) con los interruptores que muestra el menú (dips_menu.py)."""
    try:
        por_set = comun.dips.de_ficha(almacenamiento)
    except comun.dips.ErrorDips as e:
        raise SystemExit("%s: %s" % (juego, e))
    if por_set is None:
        raise SystemExit("%s: la ficha no trae los interruptores (los escribe tools/alta/dips.py)" % juego)
    bancos = dips_menu.bancos([d for s in nombres for d in por_set.get(s, [])])
    grupos = {}
    for s in nombres:
        suyos = por_set.get(s, []), getattr(placa, "DIPS_DE_F2", ())
        for aviso in dips_menu.avisos(*suyos):
            print("aviso: %s, interruptores de %s: %s (placas/comun/tools/dips_menu.py)" % (juego, s, aviso), file=sys.stderr)
        filas = tuple(dips_menu.filas(*suyos))
        if filas:
            grupos.setdefault(filas, []).append(s)
    if not grupos:
        return [], "NULL, 0, NULL, 0"
    listas = {}         # los valores y sus bits, una vez cada uno aunque los usen varios interruptores
    def lista(tipo, letra, elementos):
        texto = "static const %s%%s[] = { %s };" % (tipo, ", ".join(elementos))
        return listas.setdefault(texto, "%s%d" % (letra, sum(1 for x in listas.values() if x[0] == letra)))
    tablas, renglones = [], []
    for i, (filas, sets) in enumerate(grupos.items()):
        tablas.append("static const ArcadeDip dips%d[] = {" % i)
        for f in filas:
            valores = lista("char *const ", "v", [cadena(v) for _, v in f.valores])
            bits = lista("uint8_t ", "b", ["0x%02X" % b for b, _ in f.valores])
            si = "%d, 0x%02X, 0x%02X" % ((bancos.index(f.solo_si[0]),) + f.solo_si[1:] if f.solo_si else (0, 0, 0))
            tablas.append("    { %s, %s, %d, 0x%02X, 0x%02X, %s, ROM_N(%s), %s, %s }," % (
                cadena(f.clave), cadena(f.nombre), bancos.index(f.banco), f.mascara, f.fabrica, si, bits, valores, bits))
        tablas += ["};", ""]
        renglones.append("    { %s, dips%d, ROM_N(dips%d) }," % (cadena(" ".join(sets)), i, i))
    out = ["/* Los interruptores del menú (placas/comun/tools/dips_menu.py dice cuáles): clave, nombre, banco, máscara, bits de fábrica, condición (banco,",
           " * máscara y bits) y valores */"]
    out += [texto % nombre for texto, nombre in listas.items()] + [""] + tablas
    out += ["static const ArcadeDips dips[] = {"] + renglones + ["};", "static const char *const bancos[] = { %s };" % ", ".join(map(cadena, bancos)), ""]
    return out, "bancos, ROM_N(bancos), dips, ROM_N(dips)"


def generar(juego, placa):
    """El <id>_sets.c."""
    campos, tabla, sets, nombres, trozos = leer(juego, placa)
    filas = {s: [en_c(placa, f) for f in trozos[s]] for s in nombres}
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
    for s in nombres:
        out += ["static const RomTrozo t_%s[] = {" % s] + [f for f in filas[s] if f not in comunes] + ["};", ""]
    maquina = maquina_de(juego, placa, campos["CPU principal"], campos["Vídeo"], campos["CPU de sonido y chips"])
    game = []
    for s in nombres:
        t = tabla[s]
        game.append(["GAME(%s," % cadena(t.anio), s + ",", (cadena(t.padre) if t.padre else "NULL") + ",", maquina + ",",
                     t.jugadores + ",", t.botones + ",", (placa.opciones(s) if hasattr(placa, "opciones") else "0") + ",",
                     cadena(t.fabricante) + ",", cadena(t.titulo) + ",", "%d" % sin_volcado(placa, sets[s][1])])
    out += ["/* Año, set, padre, máquina, jugadores, botones, opciones, fabricante, título y cuántas de sus ROM no tiene volcadas MAME */",
            "static const ArcadeSet sets[] = {"] + tabla_en_c(game) + ["};", ""]
    tablas, campos_dips = interruptores_en_c(juego, placa, campos["Almacenamiento"], nombres)
    out += tablas
    cuerpo = "{ %s, sets, %d, %s, %s }" % (cadena(juego), len(nombres), "comunes, ROM_N(comunes)" if comunes else "NULL, 0", campos_dips)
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
    archivos = [(ruta_de(j, todos[j]), generar(j, todos[j])) for j in juegos]
    archivos += [(os.path.join(RAIZ, "juegos", j, "juego.json"), generar_json(j, todos[j])) for j in juegos]
    for ruta, texto in archivos:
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
        print("%s: %d sets" % (ruta, texto.count("\n    GAME") or texto.count('\n      "set": ')))
    return mal


if __name__ == "__main__":
    comun.configurar_salida()
    sys.exit(main(sys.argv[1:]))
