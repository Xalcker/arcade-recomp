/* Yamaha YM2151 (OPM) para Simpsons: registros, temporizadores y bit de estado. La síntesis FM está en opm.c. */
#ifndef YM2151_H
#define YM2151_H

#include <stdint.h>

#include "opm.h"

typedef struct YM2151 {
    Opm opm;                /* registros, operadores y canales (opm.c) */
    uint8_t addr;           /* registro elegido con el puerto par */
    int timer_a, timer_b;   /* muestras que faltan para cada desbordamiento; 0 = parado */
    uint8_t status;         /* bit 0: timer A, bit 1: timer B */
} YM2151;

extern YM2151 g_ym2151;

void ym2151_init(double clock);
void ym2151_write(int port, uint8_t v);
uint8_t ym2151_read(void);
void ym2151_sample(int32_t *l, int32_t *r);

#endif
