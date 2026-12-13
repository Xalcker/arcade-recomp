/*
 * Yamaha YM2151 (OPM): registros que escribe el Z80, temporizadores A y B y el bit de estado.
 * La síntesis (8 canales FM de 4 operadores) está en opm.c, un port de ymfm (BSD-3-Clause), el núcleo que usa MAME.
 * Una muestra son 64 ciclos del reloj del chip; los temporizadores cuentan muestras.
 */
#include <string.h>

#include "ym2151.h"

YM2151 g_ym2151;

void ym2151_init(double clock)
{
    (void)clock;   /* la frecuencia de muestreo la fija simpsons.c; aquí no hace falta el reloj del chip */
    memset(&g_ym2151, 0, sizeof g_ym2151);
    opm_iniciar(&g_ym2151.opm);
}

/* Escritura del registro 0x14: flags de reset (bits 4 y 5) y carga de los temporizadores (bits 0 y 1).
 * Cargar un temporizador que ya corre no lo reinicia; al bajar el bit de carga, se para. */
static void escribir_modo(YM2151 *y, uint8_t v)
{
    opm_modo(&y->opm, v);
    if (v & 0x10) y->status &= (uint8_t)~1;
    if (v & 0x20) y->status &= (uint8_t)~2;
    if ((v & 1) && y->timer_a <= 0)
        y->timer_a = 1024 - ((y->opm.reg[0x10] << 2) | (y->opm.reg[0x11] & 3));
    if (!(v & 1))
        y->timer_a = 0;
    if ((v & 2) && y->timer_b <= 0)
        y->timer_b = (256 - y->opm.reg[0x12]) * 16;
    if (!(v & 2))
        y->timer_b = 0;
}

void ym2151_write(int port, uint8_t v)
{
    YM2151 *y = &g_ym2151;
    if (!(port & 1)) {
        y->addr = v;
        return;
    }
    if (y->addr == 0x14)
        escribir_modo(y, v);
    else
        opm_escribir(&y->opm, y->addr, v);
}

uint8_t ym2151_read(void)
{
    return g_ym2151.status;
}

/* Temporizadores, contados en muestras. Al desbordar, ponen su flag si está activo; el modo CSM del timer A
 * toca todos los canales. */
static void timers_tick(YM2151 *y)
{
    uint8_t ctl = y->opm.reg[0x14];
    if (y->timer_a > 0 && --y->timer_a == 0) {
        if (ctl & 4) y->status |= 1;
        y->timer_a = 1024 - ((y->opm.reg[0x10] << 2) | (y->opm.reg[0x11] & 3));
        if (ctl & 0x80) opm_csm(&y->opm);
    }
    if (y->timer_b > 0 && --y->timer_b == 0) {
        if (ctl & 8) y->status |= 2;
        y->timer_b = (256 - y->opm.reg[0x12]) * 16;
    }
}

void ym2151_sample(int32_t *outl, int32_t *outr)
{
    YM2151 *y = &g_ym2151;
    int32_t s[2];
    timers_tick(y);
    opm_muestra(&y->opm, s);
    *outl = s[0];
    *outr = s[1];
}
