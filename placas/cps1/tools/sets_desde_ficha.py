#!/usr/bin/env python3
"""Genera juegos/<id>/src/<id>_sets.c, la tabla del cargador de CPS1, desde juegos/<id>/ficha.md.

    python placas/cps1/tools/sets_desde_ficha.py sf2 sf2ce sf2hf sfzch ffight
    python placas/cps1/tools/sets_desde_ficha.py --comprobar sf2 sf2ce sf2hf sfzch ffight

La ficha es la fuente única de nombres, tamaños, CRC-32, SHA-1 y desplazamientos. Aquí va solo lo que la ficha no trae: cómo
entra cada archivo en su región. Lo normal se deduce de los desplazamientos; lo que algunos piratas hacen distinto está
abajo, set por set. Todo se midió contra las regiones que arma MAME 0.289, y las pruebas repiten la comparación. Con
--comprobar no escribe: sale con 1 si algún archivo no está al día.
"""
import os
import sys

AQUI = os.path.dirname(os.path.abspath(__file__))
RAIZ = os.path.dirname(os.path.dirname(os.path.dirname(AQUI)))
sys.path.insert(0, os.path.join(RAIZ, "tools", "alta"))
import comun  # noqa: E402

REGIONES = {"maincpu": "CPS1_REG_PROG", "gfx": "CPS1_REG_GFX", "audiocpu": "CPS1_REG_Z80", "oki": "CPS1_REG_OKI"}
GFX_TAM = {"sf2": 0x600000, "sf2ce": 0x600000, "sf2hf": 0x600000, "sfzch": 0x800000, "ffight": 0x200000}
# reloj del 68000 de todos los sets del juego (MAME). En ffight, ffightae iría a 12 MHz, pero es un hackeo y no está en la ficha
MHZ = {"sf2": 10, "sf2ce": 12, "sf2hf": 12, "sfzch": 12, "ffight": 10}
# Archivos de maincpu que MAME carga sin intercambiar los bytes (ROM_LOAD16_WORD)
SIN_INTERCAMBIO = {("sf2rb", "sf2d__23.rom"), ("sf2rb", "sf2d__22.rom")}

# --- Lo que hacen distinto algunos hackeos y copias piratas ---

TODOS = None    # todos los archivos de gráficos del set
# Gráficos cuya segunda mitad va a desp ^ 4 (la otra mitad de la línea de 8 bytes)
HERMANA = {
    "sf2amf": TODOS, "sf2amf2": TODOS, "sf2m6": TODOS, "sf2re": TODOS, "sf2rk": TODOS, "sf2rules": TODOS,
    "sf2ebbl": ("05.bin", "06.bin", "07.bin", "08.bin"),
    "sf2ebbl2": ("a-se235.bin", "b-se194.bin", "c-se005.bin", "d-se064.bin", "e-sf004.bin", "f-sf001.bin"),
    "sf2ebbl3": ("27010.06", "27010.09hi", "27010.09lo", "27010.11"),
    "sf2m8": ("yyc-6.1", "yyc-7.10", "yyc-8.9", "yyc-9.8"),
    "sf2stt": ("5.stt", "6.stt", "7.stt", "8.stt"),
}
# Gráficos cuya segunda mitad va dos bytes más allá
MAS_DOS = {"sf2stt": ("stt-a", "stt-b", "stt-c", "stt-d", "stt-e", "stt-f")}
# Gráficos en cuartos: desp, desp + 4, desp + 0x200000 y desp + 0x200004
CUARTOS = {"sf2m8": ("yyc-a", "yyc-b", "yyc-c", "yyc-d")}
# Programa en mitades: a qué dirección va la segunda
SEGUNDA_MITAD = {
    "sf2bhh": {"23": 0xC0000, "22": 0x40000},
    "sf2qp1": {"stfii-qkn-cps-17.33": 0xC0000, "stfii-qkn-cps-17.34": 0x40000},
    "sf2qp2": {"qkn.33": 0xC0000, "qkn.34": 0x40000},
    "sf2reda": {"stf champ wave rom 21.6f": 0xC0000, "stf champ wave rom 23.8f": 0x140000,
                "stf champ wave rom 22.7f": 0x40000},
}
# Archivos que quedan además en otra dirección
COPIAS = {
    "sf2dkot2": (("turboii.22", 0x200000), ("turboii.23", 0x280000)),
    "sf2yyc": (("b11.rom", 0x140000), ("b13.rom", 0x140001)),
}
# Archivos de otra región con los que el driver arma parte de los gráficos: (archivo, desp de su primera mitad; la segunda
# va 4 bytes después)
DE_OTRA_REGION = {"sf2m8": (("yyc-e", 0x400000), ("yyc-f", 0x400001))}
# Gráficos con los bits 0 y 7 de cada byte cambiados
BITS07 = {"sf2rk": ("01 rk098", "02 rk037", "03 rk097", "04 rk033", "05 rk116", "06 rk077")}
# Placas con RAM además de la normal (0xE00000 y 0xFEFF00)
RAM_EXTRA = ("sf2ceupl", "sf2m10")


def modo(set_, rom, de_la_region):
    """CPS1_* de un archivo, según su región y los desplazamientos de sus vecinos."""
    desp = int(rom.offset or "0", 16)
    pareja = any(o.tam == rom.tam and int(o.offset or "0", 16) == desp ^ 1 for o in de_la_region)
    if rom.region == "maincpu":
        if pareja:
            return "CPS1_BYTE"
        return "CPS1_LINEAL" if (set_, rom.nombre) in SIN_INTERCAMBIO else "CPS1_INTERCAMBIO"
    if rom.region == "gfx":
        return "CPS1_BYTE64" if pareja else "CPS1_PALABRA64"
    return "CPS1_LINEAL"


def trozos(set_, rom):
    """[(desde, largo, desp)] de un archivo en su región."""
    desp = int(rom.offset or "0", 16)
    mitad = rom.tam // 2
    if rom.region == "audiocpu":
        # los primeros 32 KiB en su sitio y el resto 64 KiB más allá (ROM_CONTINUE)
        return [(0, 0x8000, desp), (0x8000, rom.tam - 0x8000, desp + 0x10000)]
    if rom.region == "gfx":
        if set_ in HERMANA and (HERMANA[set_] is TODOS or rom.nombre in HERMANA[set_]):
            return [(0, mitad, desp), (mitad, mitad, desp ^ 4)]
        if rom.nombre in MAS_DOS.get(set_, ()):
            return [(0, mitad, desp), (mitad, mitad, desp + 2)]
        if rom.nombre in CUARTOS.get(set_, ()):
            cuarto = rom.tam // 4
            return [(k * cuarto, cuarto, desp + d) for k, d in enumerate((0, 4, 0x200000, 0x200004))]
    if rom.region == "maincpu" and rom.nombre in SEGUNDA_MITAD.get(set_, {}):
        return [(0, mitad, desp), (mitad, mitad, SEGUNDA_MITAD[set_][rom.nombre])]
    return [(0, rom.tam, desp)]


def filas(set_, roms):
    """[(rom, región, modo, bits07, desde, largo, desp)] de un set, en el orden en que se aplican."""
    usadas = [r for r in roms if r.region in REGIONES and r.estado != "nodump"]
    res = []
    for r in usadas:
        vecinas = [o for o in usadas if o.region == r.region]
        cambia = 1 if r.nombre in BITS07.get(set_, ()) else 0
        for desde, largo, desp in trozos(set_, r):
            res.append((r, r.region, modo(set_, r, vecinas), cambia, desde, largo, desp))
    por_nombre = {r.nombre: r for r in roms}
    for nombre, desp in COPIAS.get(set_, ()):
        r = por_nombre[nombre]
        vecinas = [o for o in usadas if o.region == r.region]
        res.append((r, r.region, modo(set_, r, vecinas), 0, 0, r.tam, desp))
    for nombre, desp in DE_OTRA_REGION.get(set_, ()):
        r = por_nombre[nombre]
        mitad = r.tam // 2
        res.append((r, "gfx", "CPS1_PARES64", 0, 0, mitad, desp))
        res.append((r, "gfx", "CPS1_PARES64", 0, mitad, mitad, desp + 4))
    return res


def cadena(texto):
    return '"%s"' % texto.replace("\\", "\\\\").replace('"', '\\"')


def ident(set_):
    return "t_" + set_


def generar(juego):
    with open(os.path.join(RAIZ, "juegos", juego, "ficha.md"), encoding="utf-8") as f:
        _, _, sets, errores = comun.parsear_ficha(f.read())
    if errores:
        raise SystemExit("\n".join(errores))
    nombres = sorted(sets, key=lambda s: (s != juego, s))  # el padre primero

    out = [
        "/*",
        " * Tabla de sets de %s. GENERADA por placas/cps1/tools/sets_desde_ficha.py desde juegos/%s/ficha.md: no la edites." % (juego, juego),
        " * Nombres, tamaños, CRC-32 y SHA-1 de MAME 0.289; no lleva ningún dato de las ROM.",
        " */",
        '#include "cps1_load.h"',
        "",
    ]
    for s in nombres:
        out.append("static const Cps1Trozo %s[] = {" % ident(s))
        for r, region, m, cambia, desde, largo, desp in filas(s, sets[s][1]):
            merge = cadena(r.merge) if r.merge and r.merge != r.nombre else "0"
            out.append("    { %s, %s, 0x%x, 0x%su, %s,\n      %s, %s, %d, 0x%x, 0x%x, 0x%x }," % (
                cadena(r.nombre), merge, r.tam, r.crc, cadena(r.sha1), REGIONES[region], m, cambia, desde, largo, desp))
        out.append("};")
        out.append("")
    out.append("static const Cps1Set sets[] = {")
    for s in nombres:
        sin_volcado = sum(1 for r in sets[s][1] if r.region in REGIONES and r.estado == "nodump")
        out.append("    { %s, %s, (int)(sizeof %s / sizeof %s[0]), 0x%x, %d, %d }," % (
            cadena(s), ident(s), ident(s), ident(s), GFX_TAM[juego], sin_volcado, s in RAM_EXTRA))
    out.append("};")
    out.append("")
    out.append("const Cps1Juego cps1_juego = { %s, sets, (int)(sizeof sets / sizeof sets[0]), %d };" % (cadena(juego), MHZ[juego]))
    out.append("")
    return "\n".join(out)


def main(argv):
    comprobar = "--comprobar" in argv
    juegos = [a for a in argv if not a.startswith("--")]
    if not juegos or any(j not in GFX_TAM for j in juegos):
        print(__doc__)
        return 2
    mal = 0
    for juego in juegos:
        ruta = os.path.join(RAIZ, "juegos", juego, "src", juego + "_sets.c")
        texto = generar(juego)
        if comprobar:
            actual = None
            if os.path.isfile(ruta):
                with open(ruta, encoding="utf-8", newline="") as f:
                    actual = f.read()
            if actual != texto:
                print("no está al día: %s" % ruta)
                mal = 1
            continue
        os.makedirs(os.path.dirname(ruta), exist_ok=True)
        with open(ruta, "w", encoding="utf-8", newline="\n") as f:
            f.write(texto)
        print("%s: %d sets" % (ruta, texto.count("static const Cps1Trozo")))
    return mal


if __name__ == "__main__":
    comun.configurar_salida()
    sys.exit(main(sys.argv[1:]))
