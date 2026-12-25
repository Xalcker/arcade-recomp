/*
 * Control de la placa de Snow Bros: el encendido, el reinicio, las entradas y lo que pasa en el vblank. El cuadro, las IRQ y el
 * perro guardián los lleva el planificador (placas/comun/src/planificador.h) con la tabla de snowbros_maquina.c. Los números se
 * midieron en MAME 0.289 (ver juegos/snowbros/ficha.md).
 */
#ifndef SNOWBROS_PLACA_H
#define SNOWBROS_PLACA_H

#include "snowbros.h"

/* Enciende la placa: memorias a cero, entradas sueltas y el reset del 68000. No toca las ROM ni los DIP (los pone el cargador) */
void snowbros_encender(Snowbros *g);

/* El reinicio de la placa (el del perro guardián y el del menú de la ventana): la CPU y los chips vuelven a empezar; las
 * memorias y los latches no cambian */
void snowbros_reiniciar(Snowbros *g);

/* Los mandos, las monedas y los start (activos altos), ver snowbros.h */
void snowbros_entradas(Snowbros *g, u8 p1, u8 p2, u8 monedas, u8 start);

#endif
