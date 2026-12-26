/*
 * El estado guardado de la placa (placas/comun/src/estado_placa.h): todo lo que hay en la estructura Simpsons antes de las ROM, sin los
 * punteros ni lo que es del gabinete o del jugador (g->fijo). El interruptor de prueba también lo pone el driver en cada cuadro.
 */
#ifndef SIMPSONS_ESTADO_H
#define SIMPSONS_ESTADO_H

#include "estado_placa.h"
#include "simpsons.h"

/* Describe el estado de g */
void simpsons_estado(Simpsons *g, EstadoPlaca *e);

#endif
