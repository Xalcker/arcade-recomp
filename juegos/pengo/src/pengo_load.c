/*
 * Carga de los sets (ver pengo_load.h). Las ROM entran tal cual: ni el programa ni los gráficos van cifrados en estos dos sets.
 */
#include "pengo_load.h"

static void regiones(Pengo *g, RomRegion r[PENGO_REGIONES])
{
    r[PENGO_REG_PROG]  = (RomRegion){ g->rom, sizeof g->rom };
    r[PENGO_REG_GFX]   = (RomRegion){ g->gfx, sizeof g->gfx };
    r[PENGO_REG_PROMS] = (RomRegion){ g->proms, sizeof g->proms };
    r[PENGO_REG_ONDAS] = (RomRegion){ g->ondas, sizeof g->ondas };
}

static void interruptores(Pengo *g)
{
    g->dsw1 = PENGO_DSW1;
    g->dsw2 = PENGO_DSW2;
}

int pengo_cargar_set(Pengo *g, const char *carpeta, const char *set, char *err, size_t errn)
{
    RomRegion r[PENGO_REGIONES];
    regiones(g, r);
    if (roms_cargar(&pengo_roms, carpeta, set, r, PENGO_REGIONES, err, errn)) return 1;
    interruptores(g);
    return 0;
}

int pengo_cargar_imagen(Pengo *g, const char *ruta, char *err, size_t errn)
{
    RomRegion r[PENGO_REGIONES];
    regiones(g, r);
    if (roms_imagen(ruta, PENGO_ROM_TAM, r, PENGO_REGIONES, err, errn)) return 1;
    interruptores(g);
    return 0;
}

u8 *pengo_interruptor(Pengo *g, int banco) { return banco ? &g->dsw2 : &g->dsw1; }
