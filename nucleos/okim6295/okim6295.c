/*
 * OKI MSM6295 (ver okim6295.h). Port a C de okim6295.cpp y okiadpcm.cpp de MAME 0.289, a través de runtime/oki6295.c de
 * Xalcker/SF2Recomp (ver PROCEDENCIA.md).
 *
 * BSD-3-Clause
 * copyright-holders: Mirko Buffoni, Aaron Giles (okim6295.cpp); Andrew Gardner, Aaron Giles (okiadpcm.cpp)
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
#include <string.h>

#include "okim6295.h"

/* Paso de la señal: floor(16 x 1,1^n), n = 0..48 */
static const int16_t pasos[49] = {
    16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130, 143, 157, 173, 190,
    209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552,
};

static const int8_t cambio_paso[8] = { -1, -1, -1, -1, 2, 4, 6, 8 };

/* Atenuación del segundo byte: 0, -3,2, -6, -9,2, -12, -14,5, -18, -20,5 y -24 dB; el resto, silencio */
static const uint8_t volumenes[16] = { 32, 22, 16, 11, 8, 6, 4, 3, 2 };

void okim_iniciar(Okim6295 *o)
{
    memset(o, 0, sizeof *o);
    o->frase = -1;
}

static uint32_t direccion(const uint8_t *rom, uint32_t a)
{
    return ((uint32_t)rom[a] << 16 | (uint32_t)rom[a + 1] << 8 | rom[a + 2]) & (OKIM_ROM_TAM - 1u);
}

void okim_escribir(Okim6295 *o, const uint8_t *rom, uint8_t dato)
{
    if (o->frase >= 0) {
        for (int v = 0; v < 4; v++) {
            OkimVoz *voz = &o->voz[v];
            if (!(dato >> (4 + v) & 1) || voz->sonando) continue;
            uint32_t tabla = (uint32_t)o->frase * 8u;
            uint32_t inicio = direccion(rom, tabla), fin = direccion(rom, tabla + 3);
            if (inicio >= fin) continue;
            voz->sonando = 1;
            voz->base = inicio;
            voz->muestra = 0;
            voz->total = 2u * (fin - inicio + 1u);
            voz->senal = 0;
            voz->paso = 0;
            voz->volumen = volumenes[dato & 0x0F];
        }
        o->frase = -1;
    } else if (dato & 0x80) {
        o->frase = dato & 0x7F;
    } else {
        for (int v = 0; v < 4; v++)
            if (dato >> (3 + v) & 1) o->voz[v].sonando = 0;
    }
}

uint8_t okim_leer(const Okim6295 *o)
{
    uint8_t r = 0xF0;
    for (int v = 0; v < 4; v++)
        if (o->voz[v].sonando) r |= (uint8_t)(1u << v);
    return r;
}

int32_t okim_muestra(Okim6295 *o, const uint8_t *rom)
{
    int32_t suma = 0;
    for (int v = 0; v < 4; v++) {
        OkimVoz *voz = &o->voz[v];
        if (!voz->sonando) continue;
        unsigned nibble = rom[(voz->base + voz->muestra / 2u) & (OKIM_ROM_TAM - 1u)] >> ((voz->muestra & 1u) ? 0 : 4) & 15u;
        int paso = pasos[voz->paso];
        int dif = paso / 8;
        if (nibble & 4) dif += paso;
        if (nibble & 2) dif += paso / 2;
        if (nibble & 1) dif += paso / 4;
        int senal = voz->senal + ((nibble & 8) ? -dif : dif);
        voz->senal = (int16_t)(senal > 2047 ? 2047 : senal < -2048 ? -2048 : senal);
        int n = voz->paso + cambio_paso[nibble & 7];
        voz->paso = (uint8_t)(n > 48 ? 48 : n < 0 ? 0 : n);
        suma += voz->senal * voz->volumen / 32;         /* MAME trunca hacia cero el producto en coma flotante */
        if (++voz->muestra >= voz->total) voz->sonando = 0;
    }
    return suma;
}
