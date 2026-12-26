/*
 * Control de la placa de The Simpsons: el encendido y el reinicio. El cuadro, las IRQ y el perro guardián los lleva el planificador
 * (placas/comun/src/planificador.h) con la tabla de simpsons_maquina.c.
 */
#ifndef SIMPSONS_PLACA_H
#define SIMPSONS_PLACA_H

#include "simpsons.h"

/* Enciende la placa: memorias a cero, mandos sueltos, la EEPROM con `nv` (128 bytes) o la de fábrica del set (NULL) y el reset de la
 * CPU. No toca las ROM ni lo que hay en g->fijo */
void simpsons_encender(Simpsons *g, const u8 *nv);

/* El reinicio de la placa (el del perro guardián): la CPU y los chips vuelven a empezar; las memorias no cambian */
void simpsons_reiniciar(Simpsons *g);

/* Los chips de vídeo leen las ROM de esta placa. Hay que llamarla después de cargar un estado, que no lleva punteros */
void simpsons_conectar(Simpsons *g);

#endif
