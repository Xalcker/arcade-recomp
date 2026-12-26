/*
 * Carga de los sets de The Simpsons (ver simpsons_load.h).
 */
#include <string.h>

#include "simpsons_load.h"

static void regiones(Simpsons *g, RomRegion r[SI_REGIONES])
{
    r[SI_REG_PROG]    = (RomRegion){ g->rom, sizeof g->rom };
    r[SI_REG_Z80]     = (RomRegion){ g->zrom, sizeof g->zrom };
    r[SI_REG_TILES]   = (RomRegion){ g->tiles, sizeof g->tiles };
    r[SI_REG_SPRITES] = (RomRegion){ g->sprites, sizeof g->sprites };
    r[SI_REG_PCM]     = (RomRegion){ g->pcm, sizeof g->pcm };
    r[SI_REG_EEPROM]  = (RomRegion){ g->nv_fabrica, sizeof g->nv_fabrica };
}

int simpsons_cargar_set(Simpsons *g, const char *carpeta, const char *set, char *err, size_t errn)
{
    RomRegion r[SI_REGIONES];
    regiones(g, r);
    if (roms_cargar(&simpsons_roms, carpeta, set, r, SI_REGIONES, err, errn)) return 1;
    g->fijo.jugadores = (u8)arcade_set(&simpsons_roms, set, NULL, 0)->jugadores;
    return 0;
}

int simpsons_cargar_imagen(Simpsons *g, const char *ruta, char *err, size_t errn)
{
    RomRegion r[SI_REGIONES];
    regiones(g, r);
    if (roms_imagen(ruta, SI_ROM_TAM, r, SI_REGIONES, err, errn)) return 1;
    memset(g->nv_fabrica, 0xFF, sizeof g->nv_fabrica);
    g->fijo.jugadores = 4;
    return 0;
}
