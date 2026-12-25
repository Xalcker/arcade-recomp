/*
 * Carga de los sets de X-Men (ver xmen_load.h).
 */
#include <string.h>

#include "xmen_load.h"

static void regiones(Xmen *g, RomRegion r[XM_REGIONES])
{
    r[XM_REG_PROG]    = (RomRegion){ g->rom, sizeof g->rom };
    r[XM_REG_Z80]     = (RomRegion){ g->zrom, sizeof g->zrom };
    r[XM_REG_TILES]   = (RomRegion){ g->tiles, sizeof g->tiles };
    r[XM_REG_SPRITES] = (RomRegion){ g->sprites, sizeof g->sprites };
    r[XM_REG_PCM]     = (RomRegion){ g->pcm, sizeof g->pcm };
    r[XM_REG_EEPROM]  = (RomRegion){ g->nv_fabrica, sizeof g->nv_fabrica };
}

int xmen_cargar_set(Xmen *g, const char *carpeta, const char *set, char *err, size_t errn)
{
    RomRegion r[XM_REGIONES];
    regiones(g, r);
    return roms_cargar(&xmen_roms, carpeta, set, r, XM_REGIONES, err, errn);
}

int xmen_cargar_imagen(Xmen *g, const char *ruta, char *err, size_t errn)
{
    RomRegion r[XM_REGIONES];
    regiones(g, r);
    if (roms_imagen(ruta, XM_ROM_TAM, r, XM_REGIONES, err, errn)) return 1;
    memset(g->nv_fabrica, 0xFF, sizeof g->nv_fabrica);
    return 0;
}
