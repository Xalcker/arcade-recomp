"""Cómo entran en sus regiones los archivos de la placa de Pac-Man, para placas/comun/tools/sets_desde_ficha.py.

Los archivos entran seguidos. Hay piratas con chips más grandes que el original y la placa solo ve una parte: la que cabe en la
región o, en el programa, la que cae en uno de los dos bloques que lee el Z80 (0x0000-0x3FFF y 0x8000-0xBFFF). Los cables cruzados los
endereza el cargador (pac_load.c), con lo que diga el perfil del set (pac_juego.h).

Lo que un set carga distinto lo dice cada juego en juegos/<id>/tools/rarezas.py: RAREZAS = {set: {"trozos": {archivo: ((desde, largo,
desplazamiento), ...)}}}, si un archivo no entra seguido.
"""
CABECERA = "pac_load.h"
NOMBRE = "pac_roms"
COMUNES = True
REGIONES = {
    "maincpu": ("PAC_REG_PROG", "ROM_LINEAL"),
    "gfx1": ("PAC_REG_GFX", "ROM_LINEAL"),
    "proms": ("PAC_REG_PROMS", "ROM_LINEAL"),
    "namco": ("PAC_REG_ONDAS", "ROM_LINEAL"),
}
TAMANOS = {"gfx1": 0x2000, "proms": 0x120, "namco": 0x200}
BLOQUES = ((0x0000, 0x4000), (0x8000, 0xC000))


def maquina(hz, giro, chips):
    """Todas son la misma placa; solo cambia cómo va el monitor (src/pac_maquina.c)."""
    return "pac_maquina" + ("" if giro == 90 else "_%d" % giro)


def filas(roms, raro):
    res = []
    for r in roms:
        if r.region not in REGIONES or r.estado == "nodump":
            continue
        modo = REGIONES[r.region][1]
        if r.nombre in raro.get("trozos", {}):
            res += [(r, r.region, modo, 0, desde, largo, desp) for desde, largo, desp in raro["trozos"][r.nombre]]
            continue
        desp = int(r.offset or "0", 16)
        if r.region == "maincpu":
            fin = next((b for a, b in BLOQUES if a <= desp < b), 0)
        else:
            fin = TAMANOS[r.region]
        if desp >= fin:
            raise SystemExit("%s va en 0x%X de %s, y ahí la placa de Pac-Man no tiene ROM" % (r.nombre, desp, r.region))
        res.append((r, r.region, modo, 0, 0, min(r.tam, fin - desp), desp))
    return res
