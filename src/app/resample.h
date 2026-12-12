/* Remuestreo lineal 55.93 kHz -> frecuencia de salida, con volumen. */
#ifndef RESAMPLE_H
#define RESAMPLE_H

#include <stdint.h>

typedef struct Resampler {
    double pos;        /* posición fraccionaria en la entrada */
    int16_t last[2];   /* última muestra del bloque anterior */
} Resampler;

static inline int resample(Resampler *r, const int16_t *in, int n, int16_t *out, int max_out, double step, int vol)
{
    int o = 0;
    while (o < max_out) {
        int i = (int)r->pos;
        if (i >= n)
            break;
        double f = r->pos - i;
        int32_t a0, a1, b0, b1;
        if (i == 0) {
            a0 = r->last[0];
            a1 = r->last[1];
        } else {
            a0 = in[(i - 1) * 2];
            a1 = in[(i - 1) * 2 + 1];
        }
        b0 = in[i * 2];
        b1 = in[i * 2 + 1];
        int32_t l = (int32_t)((a0 + (b0 - a0) * f) * vol / 100);
        int32_t rr = (int32_t)((a1 + (b1 - a1) * f) * vol / 100);
        out[o * 2] = (int16_t)(l < -32768 ? -32768 : l > 32767 ? 32767 : l);
        out[o * 2 + 1] = (int16_t)(rr < -32768 ? -32768 : rr > 32767 ? 32767 : rr);
        o++;
        r->pos += step;
    }
    r->pos -= n;
    if (n > 0) {
        r->last[0] = in[(n - 1) * 2];
        r->last[1] = in[(n - 1) * 2 + 1];
    }
    return o;
}

#endif
