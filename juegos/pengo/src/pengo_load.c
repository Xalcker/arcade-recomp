/*
 * Carga de los sets (ver pengo_load.h). Lo que la placa hace con las ROM ya cargadas (descifrar, decodificar gráficos, poner los
 * interruptores de fábrica) va aquí, después de roms_cargar; lo que un set tiene distinto, en los bits de ArcadeSet.opciones.
 */
#include "pengo_load.h"

static void regiones(Pengo *g, RomRegion r[PENGO_REGIONES])
{
    r[PENGO_REG_PROG] = (RomRegion){ g->rom, sizeof g->rom };
    r[PENGO_REG_GFX1] = (RomRegion){ g->rom_gfx1, sizeof g->rom_gfx1 };
    r[PENGO_REG_PROMS] = (RomRegion){ g->rom_proms, sizeof g->rom_proms };
    r[PENGO_REG_NAMCO] = (RomRegion){ g->rom_namco, sizeof g->rom_namco };
}

int pengo_cargar_set(Pengo *g, const char *carpeta, const char *set, char *err, size_t errn)
{
    RomRegion r[PENGO_REGIONES];
    regiones(g, r);
    return roms_cargar(&pengo_roms, carpeta, set, r, PENGO_REGIONES, err, errn);
}

int pengo_cargar_imagen(Pengo *g, const char *ruta, char *err, size_t errn)
{
    RomRegion r[PENGO_REGIONES];
    regiones(g, r);
    return roms_imagen(ruta, PENGO_ROM_TAM, r, PENGO_REGIONES, err, errn);
}
