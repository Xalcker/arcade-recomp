/* Yamaha YM2151 (OPM): 8 canales FM de 4 operadores. */
#ifndef YM2151_H
#define YM2151_H

#include <stdint.h>

typedef struct OpmOp {
    uint32_t phase;
    int32_t env;      /* atenuación 0..1023 */
    int state;        /* 0 ataque, 1 decaimiento, 2 sostenido, 3 liberación */
    int keyon;
    int32_t out;
} OpmOp;

typedef struct OpmCh {
    OpmOp op[4];      /* orden interno O1..O4 (M1, C1, M2, C2) */
    int32_t fb[2];
} OpmCh;

typedef struct YM2151 {
    uint8_t regs[256];
    uint8_t addr;
    OpmCh ch[8];
    uint32_t eg_counter;
    int eg_sub;
    uint32_t lfo_counter;
    uint8_t pmd, amd;
    uint32_t noise_lfsr;
    uint32_t noise_counter;
    int noise_out;
    int timer_a, timer_b;
    uint8_t status;
    double rate;      /* muestras por segundo */
} YM2151;

extern YM2151 g_ym2151;

void ym2151_init(double clock);
void ym2151_write(int port, uint8_t v);
uint8_t ym2151_read(void);
void ym2151_sample(int32_t *l, int32_t *r);

#endif
