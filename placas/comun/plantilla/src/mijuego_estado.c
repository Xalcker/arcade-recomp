/*
 * El estado guardado (ver mijuego_estado.h). Un puntero nuevo en la estructura se aparta aquí; los interruptores DIP van con
 * estado_del_gabinete y las colas de audio con estado_anillo. Cuando el juego ya esté publicado, cambiar la estructura sube la
 * versión.
 */
#include <string.h>

#include "mijuego_estado.h"

void mijuego_estado(Mijuego *g, EstadoPlaca *e)
{
    memset(e, 0, sizeof *e);
    e->magia = @MAGIA@;
    e->version = 1;
    e->rom = g->rom;
    e->rom_tam = sizeof g->rom;
    estado_tramo(e, g, offsetof(Mijuego, rom));
    ESTADO_APARTE(e, g->jb);
    ESTADO_APARTE(e, g->trace);
    ESTADO_APARTE(e, g->plan.fijo);
    ESTADO_APARTE(e, g->al_leer_vector);
}
