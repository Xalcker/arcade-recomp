"""Cómo entran en sus regiones los archivos de The Simpsons, para placas/comun/tools/sets_desde_ficha.py.

Cada set cambia su programa, el del Z80 o la imagen de su EEPROM; lo demás es común. Las regiones se arman como las arma MAME: el Z80, los
primeros 32 KB en su sitio y el resto desde 0x10000, donde están los bancos; los tiles, palabras de 2 bytes en grupos de 4
(ROM_LOAD32_WORD), y los sprites, en grupos de 8 (ROM_LOAD64_WORD).
"""
CABECERA = "simpsons_load.h"
NOMBRE = "simpsons_roms"
MAQUINA = "simpsons_maquina"
COMUNES = True
REGIONES = {
    "maincpu": ("SI_REG_PROG", "ROM_LINEAL"),
    "audiocpu": ("SI_REG_Z80", "ROM_LINEAL"),
    "k052109": ("SI_REG_TILES", "ROM_PALABRA32"),
    "k053246": ("SI_REG_SPRITES", "ROM_PALABRA64"),
    "k053260": ("SI_REG_PCM", "ROM_LINEAL"),
    "eeprom": ("SI_REG_EEPROM", "ROM_LINEAL"),
}


def filas(roms, _):
    """Cada archivo entero, salvo el del Z80, que va en dos trozos."""
    res = []
    for r in roms:
        modo, desp = REGIONES[r.region][1], int(r.offset or "0", 16)
        if r.region == "audiocpu":
            res += [(r, r.region, modo, 0, 0, 0x8000, 0), (r, r.region, modo, 0, 0x8000, r.tam - 0x8000, 0x10000)]
        else:
            res.append((r, r.region, modo, 0, 0, r.tam, desp))
    return res


# MAME le da a este set los controles de cuatro jugadores, aunque su título dice dos. La placa le pone dos: los puertos 3 y 4 se
# leen como sin usar
JUGADORES = {"simpsons2p2": 2}
