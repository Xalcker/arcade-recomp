/*
 * Control de la placa CPS1: encendido, reset, cuadro e IRQ de vblank.
 *
 * La pantalla va a 8 MHz de píxel con 512 x 262 por cuadro (59,64 Hz): una línea dura 64 µs y un cuadro son 167 680 ciclos a
 * 10 MHz (sf2) y 201 216 a 12 MHz. Aquí un cuadro va de un vblank al siguiente: el vblank está al principio (el primero cae
 * a un periodo del reset, como en MAME, así que el cuadro 0 no lo tiene) y pide la IRQ de nivel 2, que sigue pedida hasta que
 * el 68000 la atiende. Las entradas que se pongan antes de cps1_cuadro son las que el juego ve desde ese vblank.
 */
#ifndef CPS1_PLACA_H
#define CPS1_PLACA_H

#include "cps1.h"

#define CPS1_LINEAS         262u
#define CPS1_CICLOS_CUADRO(g)   ((u64)CPS1_LINEAS * (g)->linea)

/* Memorias y registros a cero, lecturas de protección del set en su sitio y reset del 68000. El set ya está cargado */
void cps1_encender(Cps1 *g, const char *set);

/* Corre un cuadro: de su vblank al siguiente */
void cps1_cuadro(Cps1 *g);

/* Las dos partes de cps1_cuadro, para quien ejecute las instrucciones de otra forma (el código recompilado) */
void cps1_cuadro_inicio(Cps1 *g);
int cps1_despues(Cps1 *g);      /* tras cada instrucción; 1 al terminar el cuadro */

#endif
