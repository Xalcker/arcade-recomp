/*
 * El estado guardado de la placa (placas/comun/src/estado_placa.h): el 68000, las memorias, la E/S, la EEPROM, las IRQ, el
 * perro guardián, el Z80, el YM2151, el K054539, el K054321, los chips de vídeo y el audio pendiente. Todo vive en la
 * estructura Xmen: el estado son sus bytes anteriores a las ROM, que van al final, sin los punteros. El interruptor de prueba
 * es del gabinete y no está aquí sino en el driver: cargar un estado no lo mueve.
 */
#ifndef XMEN_ESTADO_H
#define XMEN_ESTADO_H

#include "estado_placa.h"
#include "xmen.h"

/* Describe el estado de g */
void xmen_estado(Xmen *g, EstadoPlaca *e);

#endif
