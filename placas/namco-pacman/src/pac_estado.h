/*
 * El estado guardado de la placa (placas/comun/src/estado_placa.h). Todo vive en la estructura Pac: el estado son sus bytes
 * anteriores a las ROM, que van al final, sin los punteros.
 */
#ifndef PAC_ESTADO_H
#define PAC_ESTADO_H

#include "estado_placa.h"
#include "pac.h"

/* Describe el estado de g */
void pac_estado(Pac *g, EstadoPlaca *e);

#endif
