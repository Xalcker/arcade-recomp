/*
 * Control de la placa de X-Men: el encendido y el reinicio. El cuadro, las IRQ y el perro guardián los lleva el planificador
 * (placas/comun/src/planificador.h) con la tabla de xmen_maquina.c. Los números se midieron en MAME 0.289 (ver
 * juegos/xmen/ficha.md).
 */
#ifndef XMEN_PLACA_H
#define XMEN_PLACA_H

#include "xmen.h"

/* Enciende la placa: memorias a cero, entradas sueltas, la EEPROM con `nv` (128 bytes) o la de fábrica del set (NULL) y el
 * reset del 68000. No toca las ROM */
void xmen_encender(Xmen *g, const u8 *nv);

/* El reinicio de la placa (el del perro guardián): la CPU y los chips vuelven a empezar; las memorias no cambian */
void xmen_reiniciar(Xmen *g);

#endif
