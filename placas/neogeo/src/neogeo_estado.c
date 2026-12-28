/*
 * El estado guardado de Neo Geo (ver neogeo_estado.h).
 */
#include <string.h>

#include "neogeo_estado.h"

void neogeo_estado(Neogeo *g, EstadoPlaca *e)
{
    memset(e, 0, sizeof *e);
    e->magia = 0x314F454Eu;         /* «NEO1» */
    e->version = 1;
    e->rom = g->rom;
    e->rom_tam = sizeof g->rom;
    estado_tramo(e, g, offsetof(Neogeo, rom));
    ESTADO_APARTE(e, g->jb);
    ESTADO_APARTE(e, g->trace);
    ESTADO_APARTE(e, g->ym.rom_a);      /* las muestras, que pone el encendido */
    ESTADO_APARTE(e, g->ym.rom_b);
    ESTADO_APARTE(e, g->plan.fijo);
    ESTADO_APARTE(e, g->al_leer_vector);
    estado_del_gabinete(e, &g->dip, sizeof g->dip);
}
