/*
 * El estado guardado (ver pengo_estado.h). Un puntero nuevo en la estructura se aparta aquí; los interruptores DIP van con
 * estado_del_gabinete y las colas de audio con estado_anillo. Cuando el juego ya esté publicado, cambiar la estructura sube la
 * versión.
 */
#include <string.h>

#include "pengo_estado.h"

void pengo_estado(Pengo *g, EstadoPlaca *e)
{
    memset(e, 0, sizeof *e);
    e->magia = 0x314E4550u;
    e->version = 1;
    e->rom = g->rom;
    e->rom_tam = sizeof g->rom;
    estado_tramo(e, g, offsetof(Pengo, rom));
    ESTADO_APARTE(e, g->trace);
    ESTADO_APARTE(e, g->plan.fijo);
}
