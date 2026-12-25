/*
 * El estado guardado de la placa (placas/comun/src/estado_placa.h): el 68000, las memorias, la E/S, las IRQ, el perro guardián,
 * el Z80, el YM3812 y el audio pendiente. Todo vive en la estructura Snowbros: el estado son sus bytes anteriores a las ROM,
 * que van al final, sin los punteros. Los interruptores DIP son del gabinete: cargar un estado no los mueve.
 */
#ifndef SNOWBROS_ESTADO_H
#define SNOWBROS_ESTADO_H

#include "estado_placa.h"
#include "snowbros.h"

/* Describe el estado de g */
void snowbros_estado(Snowbros *g, EstadoPlaca *e);

#endif
