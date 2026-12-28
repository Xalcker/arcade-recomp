/*
 * Sonido de Neo Geo: el Z80 a 4 MHz con su programa por bancos, sus 2 KB de RAM, el YM2610 (nucleos/ym2610) y los dos latches con el
 * 68000. La salida es estéreo, a 48000 Hz. Por ahora es silencio: falta generar el sonido del YM2610.
 *
 * El Z80 corre por tramos junto al 68000, como en MAME (placas/comun/src/reparto.h): el reparto de neogeo_placa.c llama a lo que hay aquí.
 */
#ifndef NEOGEO_SONIDO_H
#define NEOGEO_SONIDO_H

#include "neogeo.h"

void neogeo_sonido_encender(Neogeo *g);
/* Reinicio de la placa: el Z80 y el YM2610 vuelven a empezar, con la NMI cerrada y el latch leído; la RAM no cambia */
void neogeo_sonido_reiniciar(Neogeo *g);
/* Entrega hasta `max` muestras estéreo que no se habían leído; devuelve cuántas */
size_t neogeo_sonido_audio(Neogeo *g, int16_t *dst, size_t max);
/* Una de las 50 mezclas por segundo */
void neogeo_sonido_mezclar(Neogeo *g);

/* Lo que pide el reparto: correr el Z80 (dice cuántos ciclos corrió), el desbordamiento de un temporizador del YM2610, su registro de modo,
 * una línea del Z80 (NG_L_*) y la NMI tras cambiar el latch o su permiso */
u32  neogeo_sonido_correr(Neogeo *g, u32 ciclos);
void neogeo_sonido_reloj(Neogeo *g);
void neogeo_sonido_modo(Neogeo *g, u8 v);
void neogeo_sonido_linea(Neogeo *g, int linea, int estado);
void neogeo_sonido_nmi(Neogeo *g);

#endif
