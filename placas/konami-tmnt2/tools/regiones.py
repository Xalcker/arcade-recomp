"""Cómo entran en sus regiones los archivos de la placa konami-tmnt2, para placas/comun/tools/sets_desde_ficha.py.

Los cuatro archivos del 68000 van por parejas (ROM_LOAD16_BYTE: el primero aporta los bytes pares y el segundo los impares) y los
de gráficos también (ROM_LOAD32_WORD). ssriderseaa es el único set con otro programa del Z80.
"""
JUEGOS = ("tmnt2", "ssriders")
CABECERA = "kt2_load.h"
NOMBRE = "kt2_roms"
ARCHIVO = "kt2_sets.c"
COMUNES = True
REGIONES = {
    "maincpu": ("KT2_REG_PROG", "ROM_BYTE"),
    "audiocpu": ("KT2_REG_Z80", "ROM_LINEAL"),
    "k052109": ("KT2_REG_TILES", "ROM_PALABRA32"),
    "k053245": ("KT2_REG_SPRITES", "ROM_PALABRA32"),
    "k053260": ("KT2_REG_MUESTRAS", "ROM_LINEAL"),
    "eeprom": ("KT2_REG_EEPROM", "ROM_LINEAL"),
}

# Lo que cada set tiene cableado, medido en MAME 0.289 (los campos de los puertos P1-P4). Lo normal son 4 jugadores sin Start:
# la partida se arranca con el botón 1
DOS_JUGADORES = ("tmht22pe", "tmnt22pu", "ssridersebd", "ssridersebc", "ssridersubc", "ssridersabd", "ssridersjbd")
CON_START = DOS_JUGADORES + ("tmnt24pu", "tmnt2a", "tmnt2o", "ssridersuda", "ssridersadd")


def opciones(set_):
    bits = [b for b, sets in (("KT2_2_JUGADORES", DOS_JUGADORES), ("KT2_CON_START", CON_START)) if set_ in sets]
    return " | ".join(bits) or "0"
