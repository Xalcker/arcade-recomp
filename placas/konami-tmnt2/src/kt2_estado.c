/*
 * El estado guardado de la placa konami-tmnt2 (ver kt2_estado.h).
 */
#include <string.h>

#include "kt2_estado.h"

void kt2_estado(Kt2 *g, EstadoPlaca *e)
{
    memset(e, 0, sizeof *e);
    e->magia = KT2_ESTADO_MAGIA;
    e->version = KT2_ESTADO_VERSION;
    e->rom = g->rom;
    e->rom_tam = sizeof g->rom;
    estado_tramo(e, g, sizeof *g);
    /* Lo que el estado no lleva: las ROM (del set) y los punteros (de quien usa la placa) */
    ESTADO_APARTE(e, g->rom);
    ESTADO_APARTE(e, g->zrom);
    ESTADO_APARTE(e, g->kmuestras);
    ESTADO_APARTE(e, g->jb);
    ESTADO_APARTE(e, g->al_leer_vector);
    ESTADO_APARTE(e, g->trace);
    ESTADO_APARTE(e, g->video);
    ESTADO_APARTE(e, g->plan.fijo);
}
