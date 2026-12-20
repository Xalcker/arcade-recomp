/*
 * Konami K053260: 4 voces PCM/ADPCM + latches de comunicación.
 *
 * Las voces, las teclas, el modo y la mezcla son el núcleo común de arcade-recomp (src/nucleos/k053260, port de
 * k053260.cpp de MAME 0.289, BSD-3-Clause; ver su PROCEDENCIA.md). Este archivo y k053260.c son el adaptador de Simpsons:
 * conservan la API y los nombres de siempre y añaden lo que el núcleo deja a cada juego, los cuatro latches con la CPU
 * principal (portdata) y la ROM de muestras. El rearme del NMI está en simpsons.c.
 */
#ifndef K053260_H
#define K053260_H

#include <stdint.h>

#include "../nucleos/k053260/k260.h"

typedef struct K053260 {
    uint8_t portdata[4];    /* 0 y 1: de la CPU principal al Z80; 2 y 3: del Z80 a la CPU principal */
    K260 chip;              /* voces, teclas (llaves) y modo */
    const uint8_t *rom;     /* muestras (072-d05.1f y 072-d04.1d seguidas); no se guarda en los estados */
    uint32_t rom_size;
} K053260;

extern K053260 g_k053260;

/* Borra todo (puertos, teclas y modo incluidos) y conserva la ROM, como al encender la máquina */
void k053260_reset(void);
void k053260_main_write(int off, uint8_t v);
uint8_t k053260_main_read(int off);
void k053260_write(int off, uint8_t v);
uint8_t k053260_read(int off);
/* Genera una muestra estéreo (frecuencia = reloj/64). */
void k053260_sample(int32_t *l, int32_t *r);

#endif
