"""Cómo entran en sus regiones los archivos de la placa konami-tmnt2, para placas/comun/tools/sets_desde_ficha.py.

Los cuatro archivos del 68000 van por parejas (ROM_LOAD16_BYTE: el primero aporta los bytes pares y el segundo los impares) y los
de gráficos también (ROM_LOAD32_WORD). ssriderseaa es el único set con otro programa del Z80.
"""
CABECERA = "kt2_load.h"
NOMBRE = "kt2_roms"
MAQUINA = "kt2_maquina"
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

# Los sets con un botón Start por jugador, medido en MAME 0.289 (los campos de los puertos P1-P4): todos los de dos jugadores y
# algunos de cuatro. En los demás, la partida se arranca con el botón 1
CON_START = ("tmht22pe", "tmnt22pu", "ssridersebd", "ssridersebc", "ssridersubc", "ssridersabd", "ssridersjbd",
             "tmnt24pu", "tmnt2a", "tmnt2o", "ssridersuda", "ssridersadd")


def opciones(set_):
    return "KT2_CON_START" if set_ in CON_START else "0"
