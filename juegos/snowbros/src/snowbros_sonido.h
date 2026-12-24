/*
 * Sonido de Snow Bros: el Z80 a 6 MHz (sbros-4.29) con sus 2 KB de RAM, el YM3812 a 3 MHz (nucleos/ym3812) y los dos latches
 * con el 68000. La salida es mono, a 48000 Hz, mezclada como MAME.
 *
 * El Z80 va detrás del 68000 y lo alcanza cuando hace falta: antes de cada acceso del 68000 a los latches, al terminar el
 * fotograma y al tomar la muestra del oráculo. Entre esos puntos no le cambia nada de fuera, así que da igual cuándo corra.
 * La instrucción que cruza el instante pedido termina, como en MAME.
 */
#ifndef SNOWBROS_SONIDO_H
#define SNOWBROS_SONIDO_H

#include "snowbros.h"

void snowbros_sonido_encender(Snowbros *g);
/* Reinicio de la placa (perro guardián): el Z80 vuelve a empezar y el YM3812 se reinicia; los latches y la RAM no cambian */
void snowbros_sonido_reiniciar(Snowbros *g);
/* Corre el Z80 hasta el ciclo del 68000 dado */
void snowbros_sonido_hasta(Snowbros *g, u64 ciclo);
/* Para el volcado del oráculo: corre el Z80 hasta su ciclo `corte` y copia en `zram` (SB_ZRAM_TAM bytes) su RAM como está en
 * ese instante, aunque caiga a media instrucción: MAME para ahí a su Z80 */
void snowbros_sonido_foto(Snowbros *g, u64 corte, u8 *zram);
/* El 68000 escribe el latch (pide la NMI del Z80 si el anterior ya se leyó) y lee lo que dejó el Z80 */
void snowbros_latch_escribir(Snowbros *g, u8 v);
u8 snowbros_latch_leer(Snowbros *g);
/* Entrega hasta `max` muestras estéreo (izquierda y derecha iguales) que no se habían leído; devuelve cuántas */
size_t snowbros_sonido_audio(Snowbros *g, int16_t *dst, size_t max);

#endif
