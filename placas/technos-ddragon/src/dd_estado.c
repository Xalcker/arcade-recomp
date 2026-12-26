/*
 * El estado guardado de la placa technos-ddragon (ver dd_estado.h).
 */
#include <string.h>

#include "dd_estado.h"

void dd_estado(Dd *g, EstadoPlaca *e)
{
    memset(e, 0, sizeof *e);
    e->magia = DD_ESTADO_MAGIA;
    e->version = DD_ESTADO_VERSION;
    e->rom = g->rom;
    e->rom_tam = sizeof g->rom;
    estado_tramo(e, g, offsetof(Dd, rom));
    ESTADO_APARTE(e, g->trace);
    ESTADO_APARTE(e, g->plan.fijo);
    ESTADO_APARTE(e, g->fijo);
    estado_del_gabinete(e, g->dsw, sizeof g->dsw);
    dd_sonido_estado(g, e);
}
