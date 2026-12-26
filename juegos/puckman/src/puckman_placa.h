/*
 * Control de la placa: el encendido, el reinicio y las entradas. El cuadro, la IRQ y el perro guardián los lleva el planificador
 * (placas/comun/src/planificador.h) con la tabla de puckman_maquina.c.
 */
#ifndef PUCKMAN_PLACA_H
#define PUCKMAN_PLACA_H

#include "puckman.h"

/* Enciende la placa: memorias a cero, entradas sueltas y el reset del Z80. No toca las ROM ni los interruptores */
void puckman_encender(Puckman *g);

/* El reinicio de la placa (el del perro guardián y el del menú de la ventana): la CPU y el latch vuelven a empezar; las memorias no
 * cambian */
void puckman_reiniciar(Puckman *g);

/* Las palancas, las monedas y los Start (activos altos), ver puckman.h */
void puckman_entradas(Puckman *g, u8 p1, u8 p2, u8 monedas, u8 start);

/* Hasta `max` muestras estéreo del sonido que falta por entregar; devuelve cuántas */
size_t puckman_audio(Puckman *g, int16_t *muestras, size_t max);

#endif
