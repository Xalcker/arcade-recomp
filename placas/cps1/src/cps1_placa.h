/*
 * Control de la placa CPS1: el encendido y lo que pasa en el vblank. El cuadro lo corre el planificador
 * (placas/comun/src/planificador.h) con la tabla de cps1_maquina.c.
 *
 * La pantalla va a 8 MHz de píxel con 512 x 262 por cuadro (59,64 Hz): una línea dura 64 µs y un cuadro son 167 680 ciclos a
 * 10 MHz (sf2) y 201 216 a 12 MHz. Un cuadro va de un vblank al siguiente, y el vblank pide la IRQ de nivel 2, que sigue pedida
 * hasta que el 68000 la atiende. Las entradas que se pongan antes de plan_cuadro son las que el juego ve desde ese vblank.
 */
#ifndef CPS1_PLACA_H
#define CPS1_PLACA_H

#include "cps1.h"

/* Memorias y registros a cero, lecturas de protección de la placa en su sitio y reset del 68000. El set ya está cargado */
void cps1_encender(Cps1 *g);

#endif
