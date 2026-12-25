/*
 * Carga de los sets de CPS1 (ver cps1_load.h).
 */
#include <stdio.h>
#include <stdlib.h>

#include "cps1_es.h"
#include "cps1_load.h"
#include "cps1_sonido.h"
#include "cps1_video.h"

static void regiones(Cps1 *g, RomRegion r[CPS1_REGIONES])
{
    r[CPS1_REG_PROG] = (RomRegion){ g->rom, sizeof g->rom };
    r[CPS1_REG_GFX]  = (RomRegion){ g->gfx, g->gfx_tam };
    r[CPS1_REG_Z80]  = (RomRegion){ g->zrom, sizeof g->zrom };
    r[CPS1_REG_OKI]  = (RomRegion){ g->oki, sizeof g->oki };
}

int cps1_cargar_set(Cps1 *g, const Cps1Juego *j, const char *carpeta, const char *set, char *err, size_t errn)
{
    const RomSet *s = roms_set(&j->roms, set, err, errn);
    if (!s) return 1;

    cps1_liberar(g);
    g->placa = cps1_es_placa(set);
    if (!g->placa) {
        snprintf(err, errn, "%s: no tiene perfil de E/S (placas/cps1/src/cps1_es.c)", set);
        return 1;
    }
    g->video = cps1_video_cfg(set);
    if (!g->video) {
        snprintf(err, errn, "%s: no tiene perfil de vídeo (placas/cps1/src/cps1_video.c)", set);
        return 1;
    }
    g->linea = 64u * (u32)j->mhz;           /* una línea dura 64 µs */
    g->gfx = malloc(j->gfx_tam);
    if (s->opciones & CPS1_RAM_EXTRA) g->ext = calloc(CPS1_EXT_TAM + CPS1_EXT2_TAM, 1);
    if (!g->gfx || ((s->opciones & CPS1_RAM_EXTRA) && !g->ext) || cps1_sonido_crear(g)) {
        snprintf(err, errn, "sin memoria");
        cps1_liberar(g);
        return 1;
    }
    g->gfx_tam = j->gfx_tam;

    RomRegion r[CPS1_REGIONES];
    regiones(g, r);
    if (roms_cargar(&j->roms, carpeta, set, r, CPS1_REGIONES, err, errn)) {
        cps1_liberar(g);
        return 1;
    }
    return 0;
}

int cps1_cargar_imagen(Cps1 *g, const char *ruta, char *err, size_t errn)
{
    RomRegion r[CPS1_REGIONES];
    regiones(g, r);
    return roms_imagen(ruta, CPS1_PROG_TAM, r, CPS1_REGIONES, err, errn);
}

void cps1_liberar(Cps1 *g)
{
    free(g->gfx);
    free(g->ext);
    cps1_sonido_destruir(g);
    g->gfx = NULL;
    g->gfx_tam = 0;
    g->ext = NULL;
}
