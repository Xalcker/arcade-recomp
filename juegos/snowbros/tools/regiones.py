"""Cómo entran en sus regiones los archivos de Snow Bros, para placas/comun/tools/sets_desde_ficha.py.

Los 6 sets comparten el programa del Z80 y los gráficos; cada uno cambia los dos archivos del 68000 (ROM_LOAD16_BYTE: el primero
aporta los bytes pares y el segundo los impares).
"""
CABECERA = "snowbros_load.h"
NOMBRE = "snowbros_roms"
MAQUINA = "snowbros_maquina"
COMUNES = True
DIPS_DE_F2 = (("DSW1", 0x04),)
REGIONES = {
    "maincpu": ("SB_REG_PROG", "ROM_BYTE"),
    "soundcpu": ("SB_REG_Z80", "ROM_LINEAL"),
    "gfx1": ("SB_REG_GFX", "ROM_LINEAL"),
}


def opciones(set_):
    # En estos dos, el bit 0 de DSW1 no es la región sino «Unknown» (MAME)
    return "SB_DSW1_SIN_REGION" if set_ in ("snowbrosd", "snowbrosj") else "0"
