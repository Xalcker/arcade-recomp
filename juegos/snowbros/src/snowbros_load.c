/*
 * Carga de los sets de Snow Bros (ver snowbros_load.h).
 */
#include "snowbros_load.h"

static void regiones(Snowbros *g, RomRegion r[SB_REGIONES])
{
    r[SB_REG_PROG] = (RomRegion){ g->rom, sizeof g->rom };
    r[SB_REG_Z80]  = (RomRegion){ g->zrom, sizeof g->zrom };
    r[SB_REG_GFX]  = (RomRegion){ g->gfx, sizeof g->gfx };
}

/* Los DIP de fábrica (MAME): el bit 0 de DSW1 es la región, Europa = 0, salvo en los sets donde es «Unknown» y vale 1 */
static void dips_de_fabrica(Snowbros *g, unsigned opciones)
{
    g->dip_a = opciones & SB_DSW1_SIN_REGION ? 0xFF : 0xFE;
    g->dip_b = 0xFF;
}

int snowbros_cargar_set(Snowbros *g, const char *carpeta, const char *set, char *err, size_t errn)
{
    RomRegion r[SB_REGIONES];
    regiones(g, r);
    if (roms_cargar(&snowbros_roms, carpeta, set, r, SB_REGIONES, err, errn)) return 1;
    dips_de_fabrica(g, arcade_set(&snowbros_roms, set, NULL, 0)->opciones);
    return 0;
}

int snowbros_cargar_imagen(Snowbros *g, const char *ruta, char *err, size_t errn)
{
    RomRegion r[SB_REGIONES];
    regiones(g, r);
    if (roms_imagen(ruta, SB_ROM_TAM, r, SB_REGIONES, err, errn)) return 1;
    dips_de_fabrica(g, 0);
    return 0;
}

u8 *snowbros_interruptor(Snowbros *g, int banco) { return banco ? &g->dip_b : &g->dip_a; }
