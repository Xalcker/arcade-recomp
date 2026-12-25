"""Cómo entran en sus regiones los archivos de X-Men, para placas/comun/tools/sets_desde_ficha.py.

Cada set cambia dos archivos del 68000 y la imagen de su EEPROM; lo demás es común. Las regiones se arman como las arma MAME
(comprobado byte a byte con juegos/xmen/mame/volcar_programa.lua): el 68000, por parejas de bytes (ROM_LOAD16_BYTE); los tiles,
palabras de 2 bytes en grupos de 4 (ROM_LOAD32_WORD), y los sprites, en grupos de 8 (ROM_LOAD64_WORD).
"""
CABECERA = "xmen_load.h"
NOMBRE = "xmen_roms"
MAQUINA = "xmen_maquina"
COMUNES = True
REGIONES = {
    "maincpu": ("XM_REG_PROG", "ROM_BYTE"),
    "audiocpu": ("XM_REG_Z80", "ROM_LINEAL"),
    "k052109": ("XM_REG_TILES", "ROM_PALABRA32"),
    "k053246": ("XM_REG_SPRITES", "ROM_PALABRA64"),
    "k054539": ("XM_REG_PCM", "ROM_LINEAL"),
    "eeprom": ("XM_REG_EEPROM", "ROM_LINEAL"),
}
