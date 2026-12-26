/*
 * El estado guardado de la placa (placas/comun/src/estado_placa.h). Todo vive en la estructura Puckman: el estado son sus bytes
 * anteriores a las ROM, que van al final, sin los punteros.
 */
#ifndef PUCKMAN_ESTADO_H
#define PUCKMAN_ESTADO_H

#include "estado_placa.h"
#include "puckman.h"

/* Describe el estado de g */
void puckman_estado(Puckman *g, EstadoPlaca *e);

#endif
