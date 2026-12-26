/*
 * El estado guardado de la placa (placas/comun/src/estado_placa.h). Todo vive en la estructura Pengo: el estado son sus bytes
 * anteriores a las ROM, que van al final, sin los punteros.
 */
#ifndef PENGO_ESTADO_H
#define PENGO_ESTADO_H

#include "estado_placa.h"
#include "pengo.h"

/* Describe el estado de g */
void pengo_estado(Pengo *g, EstadoPlaca *e);

#endif
