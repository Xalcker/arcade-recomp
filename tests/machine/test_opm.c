/*
 * Prueba del YM2151 (ss_opm.c): las mismas escrituras pseudoaleatorias que tools/ymfm_cmp/cmp_opm.cpp, que compara con
 * ymfm (el núcleo de MAME) muestra a muestra y no encontró ninguna diferencia. El hash FNV-1a de las muestras es el
 * que imprime esa herramienta para ymfm, así que esta prueba fija la salida sin necesitar las fuentes de ymfm.
 */
#include <stdint.h>
#include <stdio.h>

#include "ss_opm.h"

static uint32_t rs;
static uint32_t rnd(void) { rs = rs * 1664525u + 1013904223u; return rs >> 8; }

static Opm o;

int main(void)
{
    const long total = 300000;
    rs = 1u * 2654435761u;
    opm_iniciar(&o);
    long con_sonido = 0;
    uint32_t hash = 2166136261u;
    for (long s = 0; s < total; s++) {
        if (s % 2000 == 0) {
            int nw = 1 + (int)(rnd() % 12);
            for (int w = 0; w < nw; w++) {
                uint8_t reg, dat;
                int tipo = (int)(rnd() % 8);
                if (tipo == 0) { reg = 0x08; dat = (uint8_t)((rnd() % 16 << 3) | (rnd() % 8)); if (rnd() % 3 == 0) dat &= 7; }
                else if (tipo == 1) { reg = 0x0f; dat = (uint8_t)rnd(); }
                else if (tipo == 2) { reg = (uint8_t)(0x18 + rnd() % 4); dat = (uint8_t)rnd(); }
                else if (tipo == 3) { reg = (uint8_t)(0x20 + rnd() % 0x20); dat = (uint8_t)rnd(); if ((reg & 0xf8) == 0x20) dat |= 0xc0; }
                else { reg = (uint8_t)(0x40 + rnd() % 0xc0); dat = (uint8_t)rnd(); }
                if (tipo == 4 && (reg & 0xe0) == 0x60) dat &= 0x30;
                opm_escribir(&o, reg, dat);
            }
        }
        int32_t m[2];
        opm_muestra(&o, m);
        if (m[0] || m[1]) con_sonido++;
        for (int c = 0; c < 2; c++) { hash ^= (uint32_t)m[c]; hash *= 16777619u; }
    }
    printf("opm: %ld muestras, %ld con sonido, hash %08x\n", total, con_sonido, hash);
    if (hash != 0xbaf8c3c1u || con_sonido != 214283) {
        fprintf(stderr, "FALLA: se esperaba hash baf8c3c1 y 214283 muestras con sonido (ymfm)\n");
        return 1;
    }
    puts("opm: ok");
    return 0;
}
