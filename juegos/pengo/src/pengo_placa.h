/*
 * Control de la placa: el encendido, el reinicio y las entradas. El cuadro, las IRQ y el perro guardián los lleva el planificador
 * (placas/comun/src/planificador.h) con la tabla de pengo_maquina.c.
 */
#ifndef PENGO_PLACA_H
#define PENGO_PLACA_H

#include "pengo.h"

/* Enciende la placa: memorias a cero, entradas sueltas y el reset del Z80. No toca las ROM */
void pengo_encender(Pengo *g);

/* El reinicio de la placa (el del perro guardián y el del menú de la ventana): la CPU y los chips vuelven a empezar; las memorias
 * no cambian */
void pengo_reiniciar(Pengo *g);

/* Los mandos de los 4 jugadores, las monedas y los Start (activos altos), ver pengo.h */
void pengo_entradas(Pengo *g, const u8 mando[4], u8 monedas, u8 start);

/* Hasta `max` muestras estéreo del sonido que falta por entregar; devuelve cuántas */
size_t pengo_audio(Pengo *g, int16_t *muestras, size_t max);

#endif
