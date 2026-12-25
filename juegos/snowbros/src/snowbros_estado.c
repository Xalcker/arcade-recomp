/*
 * El estado guardado de Snow Bros (ver snowbros_estado.h).
 */
#include <string.h>

#include "snowbros_estado.h"

void snowbros_estado(Snowbros *g, EstadoPlaca *e)
{
    memset(e, 0, sizeof *e);
    e->magia = 0x31424E53u;         /* «SNB1» */
    e->version = 1;
    e->rom = g->rom;
    e->rom_tam = sizeof g->rom;
    estado_tramo(e, g, offsetof(Snowbros, rom));
    ESTADO_APARTE(e, g->jb);
    ESTADO_APARTE(e, g->trace);
    ESTADO_APARTE(e, g->al_tocar_wd);
    ESTADO_APARTE(e, g->al_leer_vector);
    estado_del_gabinete(e, &g->dip_a, sizeof g->dip_a);
    estado_del_gabinete(e, &g->dip_b, sizeof g->dip_b);
    estado_anillo(e, g->ym_f, sizeof g->ym_f[0], SB_FLUJO_ANILLO, estado_flujo_desde(g->aud_n, g->rs_ym.fs, g->rs_ym.ft), g->ym_n);
    estado_anillo(e, g->salida, sizeof g->salida[0], SB_AUD_ANILLO, g->aud_leidas, g->aud_n);
}
