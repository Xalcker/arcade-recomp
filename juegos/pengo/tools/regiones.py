"""Cómo entran en sus regiones los archivos de Pengo, para placas/comun/tools/sets_desde_ficha.py.

Los modos salen de los desplazamientos de la ficha. ROM_LOAD16_WORD_SWAP no se distingue ahí de ROM_LOAD: si la prueba contra MAME
(test_g1_las_rom_y_las_lecturas_son_las_de_mame) dice que una región no es la suya, es ROM_INTERCAMBIO.

POR COMPLETAR (G1): los modos, comprobados con esa prueba; y hace falta filas(), como en placas/cps1/tools/regiones.py, para
gfx1: sus archivos no entran todos de un mismo modo.
"""
CABECERA = "pengo_load.h"
NOMBRE = "pengo_roms"
MAQUINA = "pengo_maquina"
COMUNES = True
REGIONES = {
    "maincpu": ("PENGO_REG_PROG", "ROM_LINEAL"),
    "gfx1": ("PENGO_REG_GFX1", "ROM_LINEAL"),
    "proms": ("PENGO_REG_PROMS", "ROM_LINEAL"),
    "namco": ("PENGO_REG_NAMCO", "ROM_LINEAL"),
}
