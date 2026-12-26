/*
 * Control de la placa: el encendido, el reinicio y las entradas. El cuadro, la IRQ y el perro guardián los lleva el planificador
 * (placas/comun/src/planificador.h) con la tabla de pengo_maquina.c.
 */
#ifndef PENGO_PLACA_H
#define PENGO_PLACA_H

#include "pengo.h"

/* Enciende la placa: memorias a cero, entradas sueltas y el reset del Z80. No toca las ROM ni los interruptores */
void pengo_encender(Pengo *g);

/* El reinicio de la placa (el del perro guardián y el del menú de la ventana): la CPU y el latch vuelven a empezar; las memorias no
 * cambian */
void pengo_reiniciar(Pengo *g);

/* Los mandos, las monedas y los Start (activos altos), ver pengo.h. Una vez por cuadro: la moneda es un pulso de 2 cuadros por mucho que
 * se pida, como en MAME (medido). El juego la espera sin hacer nada más, y con una tecla mantenida se quedaría parado */
void pengo_entradas(Pengo *g, u8 p1, u8 p2, u8 monedas, u8 start);

/* Hasta `max` muestras estéreo del sonido que falta por entregar; devuelve cuántas */
size_t pengo_audio(Pengo *g, int16_t *muestras, size_t max);

#endif
