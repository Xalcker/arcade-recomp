/*
 * El SSG del YM2610: tres tonos, un ruido y una envolvente. Port a C de ymfm (ymfm_ssg.cpp y el promedio de ymfm_opn.cpp,
 * ssg_resampler; Aaron Giles, BSD-3-Clause). MAME 0.289 usa este, no su AY8910.
 *
 * El SSG corre 4,5 veces por cada muestra del chip: cada muestra es el promedio de nueve medios pasos suyos, y el paso del medio se
 * reparte entre dos muestras seguidas.
 *
 * BSD-3-Clause
 * Copyright (c) 2021, Aaron Giles. All rights reserved.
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
#include "ym2610_ssg.h"

static const int16_t AMPLITUDES[32] = {
       0,    32,    78,   141,   178,   222,   262,   306,   369,   441,   509,   585,   701,   836,   965,  1112,
    1334,  1595,  1853,  2146,  2576,  3081,  3576,  4135,  5000,  6006,  7023,  8155,  9963, 11976, 14132, 16382,
};

/* Un paso del chip: las cuentas y lo que sacan los tres canales */
static void paso(Ym2610 *y)
{
    Ym2610Ssg *s = &y->ssg;
    const uint8_t *r = y->reg;
    for (int c = 0; c < 3; c++)
        if (++s->tono_cont[c] >= (uint32_t)(r[2 * c] | (r[2 * c + 1] & 0x0F) << 8)) {
            s->tono[c] ^= 1u;
            s->tono_cont[c] = 0;
        }
    /* el ruido avanza cada dos pasos de su periodo */
    s->ruido_cont++;
    if ((s->ruido_cont >> 1) >= (r[0x06] & 0x1Fu) && s->ruido_cont != 1) {
        s->ruido ^= ((s->ruido ^ s->ruido >> 3) & 1u) << 17;
        s->ruido >>= 1;
        s->ruido_cont = 0;
    }
    if (++s->env_cont >= (uint32_t)(r[0x0B] | r[0x0C] << 8)) {
        s->env_estado++;
        s->env_cont = 0;
    }

    /* la forma de la envolvente: bit 3 sigue, 2 sube, 1 alterna y 0 se queda */
    const uint32_t sigue = r[0x0D] >> 3 & 1u, sube = r[0x0D] >> 2 & 1u, alterna = r[0x0D] >> 1 & 1u, queda = r[0x0D] & 1u;
    uint32_t envolvente;
    if ((queda | (sigue ^ 1u)) && s->env_estado >= 32) {
        s->env_estado = 32;
        envolvente = ((sube ^ alterna) & sigue) ? 31 : 0;
    } else {
        const uint32_t hacia = alterna ? sube ^ (s->env_estado >> 5 & 1u) : sube;
        envolvente = (s->env_estado & 31u) ^ (hacia ? 0u : 31u);
    }
    for (int c = 0; c < 3; c++) {
        const uint32_t con_ruido = (r[0x07] >> (3 + c) & 1u) | s->ruido;
        const uint32_t con_tono = (r[0x07] >> c & 1u) | s->tono[c];
        uint32_t volumen = 0;
        if (con_ruido & con_tono & 1u) {
            if (r[0x08 + c] & 0x10) {
                volumen = envolvente;
            } else {
                volumen = (r[0x08 + c] & 0x0Fu) * 2;
                if (volumen != 0) volumen |= 1;
            }
        }
        s->ultima[c] = AMPLITUDES[volumen];
    }
}

static int32_t suma(const Ym2610 *y) { return y->ssg.ultima[0] + y->ssg.ultima[1] + y->ssg.ultima[2]; }

int32_t ym2610_ssg_muestra(Ym2610 *y)
{
    /* la paridad de la muestra, contada desde 0 */
    const int impar = (int)((y->muestras - 1u) & 1u);
    int32_t total = impar ? suma(y) : 0;        /* la otra mitad del paso partido */
    for (int i = 0; i < 4; i++) {
        paso(y);
        total += 2 * suma(y);
    }
    if (!impar) {
        paso(y);
        total += suma(y);
    }
    return total * 2 / (3 * 9);                 /* los tres canales, juntos */
}

void ym2610_ssg_reiniciar(Ym2610 *y)
{
    for (int c = 0; c < 3; c++) y->ssg.tono_cont[c] = y->ssg.tono[c] = 0;
    y->ssg.env_cont = y->ssg.env_estado = 0;
    y->ssg.ruido_cont = 0;
    y->ssg.ruido = 1;
}

void ym2610_ssg_escribir(Ym2610 *y, unsigned registro, uint8_t dato)
{
    y->reg[registro] = dato;
    if (registro == 0x0D) y->ssg.env_estado = 0;        /* la forma empieza de nuevo */
}
