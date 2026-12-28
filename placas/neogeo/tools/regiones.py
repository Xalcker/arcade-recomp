"""Cómo entran en sus regiones los archivos de la placa Neo Geo, para placas/comun/tools/sets_desde_ficha.py.

Los programas del 68000 y la BIOS van con los bytes de cada palabra intercambiados (ROM_LOAD16_WORD_SWAP). El programa de sonido entra
como lo arma MAME: sus primeros 64 KB y, desde 0x10000, el archivo entero. Los gráficos de los sprites van de dos en dos, un byte de
cada archivo (los impares llevan los bytes pares).
"""
CABECERA = "neogeo_load.h"
NOMBRE = "neogeo_roms"
MAQUINA = "neogeo_maquina"
COMUNES = True
REGIONES = {
    "cslot1:maincpu": ("NG_REG_PROG", "ROM_INTERCAMBIO"),
    "mainbios": ("NG_REG_BIOS", "ROM_INTERCAMBIO"),
    "fixedbios": ("NG_REG_FIJA_BIOS", "ROM_LINEAL"),
    "cslot1:fixed": ("NG_REG_FIJA", "ROM_LINEAL"),
    "spritegen:zoomy": ("NG_REG_ZOOM", "ROM_LINEAL"),
    "audiobios": ("NG_REG_SM1", "ROM_LINEAL"),
    "cslot1:audiocpu": ("NG_REG_M1", "ROM_LINEAL"),
    "cslot1:ymsnd:adpcma": ("NG_REG_ADPCM_A", "ROM_LINEAL"),
    "cslot1:ymsnd:adpcmb": ("NG_REG_ADPCM_B", "ROM_LINEAL"),
    "cslot1:sprites": ("NG_REG_SPRITES", "ROM_BYTE"),
}


def filas(roms, _):
    """Cada archivo entero en su sitio; el del sonido, además, con sus primeros 64 KB al principio."""
    res = []
    for r in (r for r in roms if r.region in REGIONES and r.estado != "nodump"):
        region, modo = r.region, REGIONES[r.region][1]
        desp = int(r.offset or "0", 16)
        if region == "cslot1:audiocpu":
            res.append((r, region, modo, 0, 0, min(r.tam, 0x10000), 0))
            desp = 0x10000
        res.append((r, region, modo, 0, 0, r.tam, desp))
    return res
