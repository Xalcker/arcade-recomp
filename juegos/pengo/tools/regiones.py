"""Cómo entran en sus regiones los archivos de Pengo, para placas/comun/tools/sets_desde_ficha.py.

Los archivos entran seguidos, menos los dos de los gráficos. Cada uno es un banco, la mitad losetas y la mitad sprites, y MAME los parte:
antes las losetas de los dos y después los sprites.
"""
CABECERA = "pengo_load.h"
NOMBRE = "pengo_roms"
MAQUINA = "pengo_maquina"
COMUNES = True
REGIONES = {
    "maincpu": ("PENGO_REG_PROG", "ROM_LINEAL"),
    "gfx1": ("PENGO_REG_GFX", "ROM_LINEAL"),
    "proms": ("PENGO_REG_PROMS", "ROM_LINEAL"),
    "namco": ("PENGO_REG_ONDAS", "ROM_LINEAL"),
}
MITAD, SPRITES = 0x1000, 0x2000


def filas(roms, _raro):
    res = []
    for r in roms:
        modo, desp = REGIONES[r.region][1], int(r.offset or "0", 16)
        if r.region == "gfx1":
            res += [(r, r.region, modo, 0, m * MITAD, MITAD, desp + m * SPRITES) for m in range(2)]
        else:
            res.append((r, r.region, modo, 0, 0, r.tam, desp))
    return res
