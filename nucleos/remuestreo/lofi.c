/*
 * Remuestreador «lofi» (ver lofi.h). Port a C de audio_resampler_lofi (resampler.cpp) de MAME 0.289, a través de
 * runtime/sound.c de Xalcker/SF2Recomp (ver PROCEDENCIA.md). Las expresiones en float van escritas igual que en MAME.
 *
 * BSD-3-Clause
 * copyright-holders: Olivier Galibert
 *
 * Redistribution and use in source and binary forms, with or without modification, are permitted provided that the following
 * conditions are met:
 * 1. Redistributions of source code must retain the above copyright notice, this list of conditions and the following
 *    disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright notice, this list of conditions and the following
 *    disclaimer in the documentation and/or other materials provided with the distribution.
 * 3. Neither the name of the copyright holder nor the names of its contributors may be used to endorse or promote products
 *    derived from this software without specific prior written permission.
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES,
 * INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF
 * USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED
 * OF THE POSSIBILITY OF SUCH DAMAGE.
 */
#include "lofi.h"

/* f0(p) = (p - p^3)/6 y f1(p) = p + (p^2 - p^3)/2 en 4096 fases. MAME las calcula al compilar, sin fundir multiplicación y suma */
static float tabla[2][0x1001];
static int tabla_hecha;

#if defined(__GNUC__) && !defined(__clang__)
__attribute__((optimize("fp-contract=off")))
#endif
static void hacer_tabla(void)
{
#if defined(__clang__) || !defined(__GNUC__)
#pragma STDC FP_CONTRACT OFF
#endif
    for (uint32_t i = 1; i != 4096; i++) {
        float p = i / 4096.0;
        tabla[0][i] = (p - p*p*p) / 6;
    }
    for (uint32_t i = 1; i != 2049; i++) {
        float p = i / 4096.0;
        tabla[1][i] = p + (p*p - p*p*p) / 2;
    }
    for (uint32_t i = 2049; i != 4096; i++)
        tabla[1][i] = 1.0 + tabla[0][i] + tabla[0][4096 - i] - tabla[1][4096 - i];
    tabla[0][0] = 0.0;
    tabla[0][0x1000] = 0.0;
    tabla[1][0] = 0.0;
    tabla[1][0x1000] = 1.0;
    tabla_hecha = 1;
}

void lofi_iniciar(Lofi *r, uint32_t fs, uint32_t ft)
{
    if (!tabla_hecha) hacer_tabla();
    r->fs = fs;
    r->ft = ft;
    r->divide = fs <= ft ? 1 : 1 + fs / ft;
    r->paso = (uint32_t)((uint64_t)fs * 0x1000000 / ft / r->divide);
}

typedef struct {
    const float *anillo;
    uint32_t mascara, grupo;
    int64_t pos;
} Lector;

static float siguiente(Lector *l)
{
    float s = 0;
    for (uint32_t i = 0; i != l->grupo; i++, l->pos++)
        s += l->pos < 0 ? 0.0f : l->anillo[(uint64_t)l->pos & l->mascara];
    return l->grupo == 1 ? s : s / l->grupo;
}

void lofi_mezclar(const Lofi *r, const float *anillo, uint32_t mascara, float *d, uint64_t desde, float ganancia, uint32_t n)
{
    uint32_t segundos = (uint32_t)(desde / r->ft);
    uint32_t dentro = (uint32_t)(desde % r->ft);
    uint64_t pos = ((uint64_t)dentro * r->fs * 0x1000) / r->ft;
    uint64_t fuente = (pos >> 12) + (uint64_t)r->fs * segundos;
    uint32_t fase = pos & 0xfff;
    if (r->divide > 1) {
        uint32_t resto = (uint32_t)(fuente % r->divide);
        fase = (fase | (resto << 12)) / r->divide;
        fuente -= resto;
    }
    Lector l = { anillo, mascara, r->divide, (int64_t)fuente - 4 * (int64_t)r->divide };    /* a fase 0 sale la de tres antes */
    fase <<= 12;

    float s0 = siguiente(&l);
    float s1 = siguiente(&l);
    float s2 = siguiente(&l);
    float s3 = siguiente(&l);

    for (uint32_t i = 0; i != n; i++) {
        uint32_t f = fase >> 12;
        *d++ += ganancia * (- s0 * tabla[0][0x1000 - f] + s1 * tabla[1][0x1000 - f] + s2 * tabla[1][f] - s3 * tabla[0][f]);
        fase += r->paso;
        if (fase & 0x1000000) {
            fase &= 0xffffff;
            s0 = s1;
            s1 = s2;
            s2 = s3;
            s3 = siguiente(&l);
        }
    }
}
