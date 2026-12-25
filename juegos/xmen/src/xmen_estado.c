/*
 * El estado guardado de X-Men (ver xmen_estado.h).
 */
#include <string.h>

#include "xmen_estado.h"

void xmen_estado(Xmen *g, EstadoPlaca *e)
{
    XmenSonido *s = &g->son;
    const u64 ym = estado_flujo_desde(s->aud_n, s->rs_ym.fs, s->rs_ym.ft);
    memset(e, 0, sizeof *e);
    e->magia = 0x314E4D58u;         /* «XMN1» */
    e->version = 1;
    e->rom = g->rom;
    e->rom_tam = sizeof g->rom;
    estado_tramo(e, g, offsetof(Xmen, rom));
    ESTADO_APARTE(e, g->jb);
    ESTADO_APARTE(e, g->trace);
    ESTADO_APARTE(e, g->al_tocar_wd);
    ESTADO_APARTE(e, g->al_leer_vector);
    ESTADO_APARTE(e, g->k052109.rom);
    ESTADO_APARTE(e, g->k053247.rom);
    estado_anillo(e, s->ym_0, sizeof s->ym_0[0], XM_FLUJO_ANILLO, ym, s->ym_n);
    estado_anillo(e, s->ym_1, sizeof s->ym_1[0], XM_FLUJO_ANILLO, ym, s->ym_n);
    estado_anillo(e, s->pcm_0, sizeof s->pcm_0[0], XM_FLUJO_ANILLO, s->aud_n, s->pcm_n);
    estado_anillo(e, s->pcm_1, sizeof s->pcm_1[0], XM_FLUJO_ANILLO, s->aud_n, s->pcm_n);
    estado_anillo(e, s->salida, sizeof s->salida[0], XM_AUD_ANILLO, s->aud_leidas, s->aud_n);
}
