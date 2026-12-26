/*
 * Control de la placa: el encendido, el reinicio y las entradas. El cuadro, las IRQ y el perro guardián los lleva el planificador
 * (placas/comun/src/planificador.h) con la tabla de mijuego_maquina.c.
 */
#ifndef MIJUEGO_PLACA_H
#define MIJUEGO_PLACA_H

#include "mijuego.h"

/* Enciende la placa: memorias a cero, entradas sueltas y el reset del @CPU@. No toca las ROM */
void mijuego_encender(Mijuego *g);

/* El reinicio de la placa (el del perro guardián y el del menú de la ventana): la CPU y los chips vuelven a empezar; las memorias
 * no cambian */
void mijuego_reiniciar(Mijuego *g);

/* Los mandos de los 4 jugadores, las monedas y los Start (activos altos), ver mijuego.h */
void mijuego_entradas(Mijuego *g, const u8 mando[4], u8 monedas, u8 start);

/* Hasta `max` muestras estéreo del sonido que falta por entregar; devuelve cuántas */
size_t mijuego_audio(Mijuego *g, int16_t *muestras, size_t max);

#endif
