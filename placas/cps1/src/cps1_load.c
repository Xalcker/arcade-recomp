/*
 * Carga de los sets de CPS1 (ver cps1_load.h).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cps1_load.h"
#include "cps1_qsound.h"
#include "cps1_sonido.h"

const Cps1Perfil *cps1_perfil(const Cps1Juego *j, const char *set)
{
    const size_t n = strlen(set);
    for (int i = 0; i < j->n_perfiles; i++)
        for (const char *p = j->perfiles[i].sets; *p; p += strspn(p, " ")) {
            const size_t k = strcspn(p, " ");
            if (k == n && memcmp(p, set, n) == 0) return &j->perfiles[i];
            p += k;
        }
    return NULL;
}

static void regiones(Cps1 *g, RomRegion r[CPS1_REGIONES])
{
    r[CPS1_REG_PROG] = (RomRegion){ g->rom, sizeof g->rom };
    r[CPS1_REG_GFX]  = (RomRegion){ g->gfx, g->gfx_tam };
    r[CPS1_REG_Z80]  = (RomRegion){ g->zrom, sizeof g->zrom };
    r[CPS1_REG_OKI]  = (RomRegion){ g->oki, sizeof g->oki };
    r[CPS1_REG_VOCES] = g->qs ? (RomRegion){ g->qs->voces, g->qs->voces_tam } : (RomRegion){ NULL, 0 };
    r[CPS1_REG_DSP]   = g->qs ? (RomRegion){ g->qs->dsp, sizeof g->qs->dsp } : (RomRegion){ NULL, 0 };
}

int cps1_cargar_set(Cps1 *g, const Cps1Juego *j, const char *carpeta, const char *set, char *err, size_t errn)
{
    const ArcadeSet *s = arcade_set(j->roms, set, err, errn);
    if (!s) return 1;

    cps1_liberar(g);
    const Cps1Perfil *p = cps1_perfil(j, set);
    if (!p) {
        snprintf(err, errn, "%s: no tiene perfil (juegos/%s/src/%s_juego.c)", set, j->roms->id, j->roms->id);
        return 1;
    }
    g->placa = &p->es;
    memcpy(g->dip, p->es.dip, sizeof g->dip);
    g->video = &p->video;
    g->maquina = s->maquina;
    g->gfx = malloc(j->gfx_tam);
    if (p->ram_extra) g->ext = calloc(CPS1_EXT_TAM + CPS1_EXT2_TAM, 1);
    const u32 voces = roms_fin(j->roms, s, CPS1_REG_VOCES);
    if (!g->gfx || (p->ram_extra && !g->ext) || (voces ? cps1_qsound_crear(g, voces) : cps1_sonido_crear(g))) {
        snprintf(err, errn, "sin memoria");
        cps1_liberar(g);
        return 1;
    }
    g->gfx_tam = j->gfx_tam;

    RomRegion r[CPS1_REGIONES];
    regiones(g, r);
    if (roms_cargar(j->roms, carpeta, set, r, CPS1_REGIONES, err, errn)) {
        cps1_liberar(g);
        return 1;
    }
    if (voces) {
        g->qs->abierta = p->z80_abierto;
        cps1_qsound_descifrar(g, p->kabuki);
    }
    /* sin ROM de voces, MAME deja la región en FF */
    if (!roms_fin(j->roms, s, CPS1_REG_OKI)) memset(g->oki, 0xFF, sizeof g->oki);
    return 0;
}

u8 *cps1_interruptor(Cps1 *g, int banco) { return &g->dip[banco]; }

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
