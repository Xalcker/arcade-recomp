/*
 * El sonido: el generador de Namco (nucleos/namco_wsg), que el Z80 maneja directamente. La salida es mono, a 48000 Hz, mezclada como
 * en MAME: las muestras del chip se hacen hasta el instante de cada escritura y se pasan a la frecuencia de la salida en bloques, 50
 * veces por segundo, con su remuestreador (nucleos/remuestreo).
 */
#ifndef PUCKMAN_SONIDO_H
#define PUCKMAN_SONIDO_H

#include "puckman.h"

void puckman_sonido_iniciar(Puckman *g);
/* El Z80 escribe un registro del chip o cambia el bit del latch que lo enciende; `ciclo`, el de la escritura */
void puckman_sonido_escribir(Puckman *g, unsigned reg, u8 dato, u64 ciclo);
void puckman_sonido_encender(Puckman *g, int encendido, u64 ciclo);
/* Mezcla lo que falte hasta ese ciclo */
void puckman_sonido_hasta(Puckman *g, u64 ciclo);
/* Lo que suena se saca con puckman_audio (puckman_placa.h) */

#endif
