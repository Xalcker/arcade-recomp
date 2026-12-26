/*
 * El estado guardado de The Simpsons (ver simpsons_estado.h).
 */
#include <string.h>

#include "simpsons_estado.h"

void simpsons_estado(Simpsons *g, EstadoPlaca *e)
{
    memset(e, 0, sizeof *e);
    e->magia = 0x31504D53u;         /* «SMP1» */
    e->version = 1;
    e->rom = g->rom;
    e->rom_tam = sizeof g->rom;
    estado_tramo(e, g, offsetof(Simpsons, rom));
    ESTADO_APARTE(e, g->trace);
    ESTADO_APARTE(e, g->plan.fijo);
    ESTADO_APARTE(e, g->fijo);
    ESTADO_APARTE(e, g->k052109.rom);
    ESTADO_APARTE(e, g->k053247.rom);
}
