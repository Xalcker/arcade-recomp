/*
 * El estado guardado de la placa technos-ddragon (placas/comun/src/estado_placa.h): las tres CPU y sus memorias, los chips, los relojes del reparto,
 * los contadores y el audio pendiente. Es la estructura Dd hasta las ROM, con los punteros a cero.
 */
#ifndef DD_ESTADO_H
#define DD_ESTADO_H

#include "dd.h"
#include "estado_placa.h"

/* Describe el estado de g */
void dd_estado(Dd *g, EstadoPlaca *e);

/* La del archivo; su magia es de cada juego (DD_ESTADO_MAGIA, en su dd_juego.h) */
#define DD_ESTADO_VERSION 2u

#endif
