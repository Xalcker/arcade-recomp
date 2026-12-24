/* Konami K053251 (ver k053251.h). Sale de juegos/simpsons/src/video/k053247.c y placas/konami-tmnt2/src/kt2_video.c. */
#include "k053251.h"

#include <string.h>

int k053251_base_de_color(const uint8_t *regs, int ci)
{
    int r9 = regs[9] & 0x3F, r10 = regs[10] & 0x3F;
    switch (ci) {
    case K053251_CI0: return 32 * (r9 & 3);
    case K053251_CI1: return 32 * ((r9 >> 2) & 3);
    case K053251_CI2: return 32 * ((r9 >> 4) & 3);
    case K053251_CI3: return 16 * (r10 & 7);
    default:          return 16 * ((r10 >> 3) & 7);
    }
}

int k053251_prioridad(const uint8_t *regs, int ci)
{
    return regs[ci & 15] & 0x3F;
}

static void recalcular(K053251 *k)
{
    for (int ci = K053251_CI0; ci <= K053251_CI4; ci++)
        k->palidx[ci] = k053251_base_de_color(k->regs, ci);
}

void k053251_reset(K053251 *k)
{
    memset(k, 0, sizeof(*k));
    recalcular(k);
}

void k053251_write(K053251 *k, int off, uint8_t v)
{
    off &= 15;
    k->regs[off] = v & 0x3F;
    if (off == 9 || off == 10)
        recalcular(k);
}

void k053251_ordenar3(int capa[3], int pri[3])
{
    /* el orden de las comparaciones es (0,1), (0,2), (1,2); intercambia si pri[a] < pri[b] */
    static const int par[3][2] = { { 0, 1 }, { 0, 2 }, { 1, 2 } };
    for (int n = 0; n < 3; n++) {
        int a = par[n][0], b = par[n][1];
        if (pri[a] < pri[b]) {
            int t = pri[a];
            pri[a] = pri[b];
            pri[b] = t;
            t = capa[a];
            capa[a] = capa[b];
            capa[b] = t;
        }
    }
}
