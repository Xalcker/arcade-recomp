"""Cómo entran en sus regiones los archivos de la placa technos-ddragon, para placas/comun/tools/sets_desde_ficha.py.

Todos van seguidos. En MAME, el programa de la principal tiene su parte fija en 0x8000 y los bancos desde 0x10000; aquí van primero los bancos y al
final la parte fija, que es lo que quiere el recompilador. Los dos PROM (la prioridad de las capas y los tiempos de los sprites) no los lee MAME.
"""
CABECERA = "dd_load.h"
NOMBRE = "dd_roms"
MAQUINA = "dd_maquina"
ARCHIVO = "dd_sets.c"
COMUNES = True
REGIONES = {
    "maincpu": ("DD_REG_PROG", "ROM_LINEAL"),
    "sub": ("DD_REG_SEGUNDA", "ROM_LINEAL"),
    "soundcpu": ("DD_REG_SONIDO", "ROM_LINEAL"),
    "chars": ("DD_REG_CHARS", "ROM_LINEAL"),
    "sprites": ("DD_REG_SPRITES", "ROM_LINEAL"),
    "tiles": ("DD_REG_TILES", "ROM_LINEAL"),
    "adpcm1": ("DD_REG_MUESTRAS_1", "ROM_LINEAL"),
    "adpcm2": ("DD_REG_MUESTRAS_2", "ROM_LINEAL"),
    "oki": ("DD_REG_MUESTRAS_1", "ROM_LINEAL"),
}


def filas(roms, _):
    """Cada archivo entero, con los del programa en el orden de aquí."""
    res = []
    for r in (r for r in roms if r.region in REGIONES):
        desp = int(r.offset or "0", 16)
        if r.region == "maincpu":
            desp = desp - 0x10000 if desp >= 0x10000 else 0x20000 + desp - 0x8000
        res.append((r, r.region, REGIONES[r.region][1], 0, 0, r.tam, desp))
    return res
