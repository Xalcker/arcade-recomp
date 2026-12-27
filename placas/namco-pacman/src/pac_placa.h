/*
 * Control de la placa: el encendido, el reinicio y las entradas. El cuadro, la IRQ y el perro guardián los lleva el planificador
 * (placas/comun/src/planificador.h) con la tabla de pac_maquina.c.
 */
#ifndef PAC_PLACA_H
#define PAC_PLACA_H

#include "pac.h"

/* Enciende la placa: memorias a cero, entradas sueltas y el reset del Z80. No toca las ROM ni los interruptores */
void pac_encender(Pac *g);

/* El reinicio de la placa (el del perro guardián y el del menú de la ventana): la CPU y el latch vuelven a empezar; las memorias no
 * cambian */
void pac_reiniciar(Pac *g);

/* Los mandos de cada jugador, las monedas y los Start (activos altos), ver pac.h */
void pac_entradas(Pac *g, u8 p1, u8 p2, u8 monedas, u8 start);

/* Hasta `max` muestras estéreo del sonido que falta por entregar; devuelve cuántas */
size_t pac_audio(Pac *g, int16_t *muestras, size_t max);

#endif
