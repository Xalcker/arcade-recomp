"""Cómo entran en sus regiones los archivos de los juegos de CPS1, para placas/comun/tools/sets_desde_ficha.py.

Lo normal se deduce de los desplazamientos; lo que algunos piratas hacen distinto está abajo, set por set. Todo se midió contra
las regiones que arma MAME 0.289 (placas/cps1/mame/volcar_regiones.lua), y las pruebas repiten la comparación.
"""
JUEGOS = ("sf2", "sf2ce", "sf2hf", "sfzch", "ffight")
CABECERA = "cps1_load.h"
# El modo de cada archivo lo decide modo(), no esta tabla
REGIONES = {"maincpu": ("CPS1_REG_PROG", None), "gfx": ("CPS1_REG_GFX", None), "audiocpu": ("CPS1_REG_Z80", None),
            "oki": ("CPS1_REG_OKI", None)}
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
    """ROM_* de un archivo, según su región y los desplazamientos de sus vecinos."""
    desp = int(rom.offset or "0", 16)
    pareja = any(o.tam == rom.tam and int(o.offset or "0", 16) == desp ^ 1 for o in de_la_region)
    if rom.region == "maincpu":
        if pareja:
            return "ROM_BYTE"
        return "ROM_LINEAL" if (set_, rom.nombre) in SIN_INTERCAMBIO else "ROM_INTERCAMBIO"
    if rom.region == "gfx":
        return "ROM_BYTE64" if pareja else "ROM_PALABRA64"
    return "ROM_LINEAL"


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
        res.append((r, "gfx", "ROM_PARES64", 0, 0, mitad, desp))
        res.append((r, "gfx", "ROM_PARES64", 0, mitad, mitad, desp + 4))
    return res


def opciones(set_):
    return "CPS1_RAM_EXTRA" if set_ in RAM_EXTRA else "0"


def definicion(juego):
    return "const Cps1Juego cps1_juego = { JUEGO, 0x%x, %d };" % (GFX_TAM[juego], MHZ[juego])
