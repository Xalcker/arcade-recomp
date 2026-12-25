/*
 * Control de la placa konami-tmnt2: el encendido, el reset y lo que pasa en el vblank. El cuadro, la IRQ de nivel 4 y el watchdog
 * los lleva el planificador (placas/comun/src/planificador.h) con la tabla de kt2_maquina.c.
 *
 * El cuadro de esta placa empieza en la línea 0, no en el vblank como en las demás: así se midió. Las entradas que se pongan
 * antes de plan_cuadro valen desde esa línea.
 */
#ifndef KT2_PLACA_H
#define KT2_PLACA_H

#include "kt2.h"

/* Encendido: deja la placa como al darle corriente (la ROM, el sonido y las muestras ya cargados no se tocan), carga la
 * EEPROM (eeprom: 128 bytes, o NULL para una borrada) y hace el reset del 68000. Con KT2_ENCENDIDO_BORRA a 1 limpia además
 * la RAM y el estado de los dispositivos; con 0 la estructura tiene que venir en cero */
void kt2_encender(Kt2 *g, const u8 *eeprom);

/* Reset de la placa (el del watchdog también): el 68000, el sonido y las líneas de la EEPROM; los datos de la EEPROM se
 * conservan */
void kt2_reset(Kt2 *g);

#endif
