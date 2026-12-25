/*
 * El estado guardado de la placa (placas/comun/src/estado_placa.h). Todo vive en la estructura Mijuego: el estado son sus bytes
 * anteriores a las ROM, que van al final, sin los punteros.
 */
#ifndef MIJUEGO_ESTADO_H
#define MIJUEGO_ESTADO_H

#include "estado_placa.h"
#include "mijuego.h"

/* Describe el estado de g */
void mijuego_estado(Mijuego *g, EstadoPlaca *e);

#endif
