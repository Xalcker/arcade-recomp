/*
 * Carga de los sets de la placa technos-ddragon (ver dd_load.h).
 */
#include "dd_load.h"

static void regiones(Dd *g, RomRegion r[DD_REGIONES])
{
    r[DD_REG_PROG]    = (RomRegion){ g->rom, sizeof g->rom };
    r[DD_REG_CHARS]   = (RomRegion){ g->chars, sizeof g->chars };
    r[DD_REG_SPRITES] = (RomRegion){ g->sprites, sizeof g->sprites };
    r[DD_REG_TILES]   = (RomRegion){ g->tiles, sizeof g->tiles };
    DD_REGIONES_PROPIAS(g, r);
}

int dd_cargar_set(Dd *g, const char *carpeta, const char *set, char *err, size_t errn)
{
    RomRegion r[DD_REGIONES] = { { 0, 0 } };
    regiones(g, r);
    return roms_cargar(&dd_roms, carpeta, set, r, DD_REGIONES, err, errn);
}

int dd_cargar_imagen(Dd *g, const char *ruta, char *err, size_t errn)
{
    RomRegion r[DD_REGIONES] = { { 0, 0 } };
    regiones(g, r);
    return roms_imagen(ruta, DD_ROM_TAM, r, DD_REGIONES, err, errn);
}

uint8_t *dd_interruptor(Dd *g, int banco) { return &g->dsw[banco]; }
