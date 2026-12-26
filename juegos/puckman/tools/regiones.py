"""Cómo entran en sus regiones los archivos de Pac-Man, para placas/comun/tools/sets_desde_ficha.py.

Los archivos entran seguidos. Dos piratas llevan chips más grandes que el original y la placa solo ve una parte: la que cabe en la
región o, en el programa, la que cae en uno de los dos bloques que lee el Z80 (0x0000-0x3FFF y 0x8000-0xBFFF). Las líneas cruzadas de
la placa pirata las deshace el cargador (puckman_load.c).
"""
CABECERA = "puckman_load.h"
NOMBRE = "puckman_roms"
MAQUINA = "puckman_maquina"
COMUNES = True
REGIONES = {
    "maincpu": ("PM_REG_PROG", "ROM_LINEAL"),
    "gfx1": ("PM_REG_GFX", "ROM_LINEAL"),
    "proms": ("PM_REG_PROMS", "ROM_LINEAL"),
    "namco": ("PM_REG_ONDAS", "ROM_LINEAL"),
}
TAMANOS = {"gfx1": 0x2000, "proms": 0x120, "namco": 0x200}
BLOQUES = ((0x0000, 0x4000), (0x8000, 0xC000))

# Medidos en MAME: los interruptores de fábrica que no son 0xC9, los sets de la placa pirata y, en `pacmansp`, el chip de los gráficos,
# con los dos bloques de en medio al revés: (desde, desplazamiento), de 2 KB
DSW1 = {"pacuman": 0xC8, "pacmanpe": 0xCC}
AL_REVES = {"7a75b696": ((0x0000, 0x0000), (0x1000, 0x0800), (0x0800, 0x1000), (0x1800, 0x1800))}
PIRATA = {"abscam", "mspacmab3", "mspacmab5", "piranha", "piranhao", "titanpac"}


def filas(roms, _raro):
    res = []
    for r in roms:
        if r.region not in REGIONES or r.estado == "nodump":
            continue
        modo = REGIONES[r.region][1]
        if r.crc in AL_REVES:
            res += [(r, r.region, modo, 0, desde, 0x800, desp) for desde, desp in AL_REVES[r.crc]]
            continue
        desp = int(r.offset or "0", 16)
        if r.region == "maincpu":
            fin = next(b for a, b in BLOQUES if a <= desp < b)
        else:
            fin = TAMANOS[r.region]
        res.append((r, r.region, modo, 0, 0, min(r.tam, fin - desp), desp))
    return res


def opciones(set_):
    return "0x%x" % (DSW1.get(set_, 0xC9) | (0x100 if set_ in PIRATA else 0))
