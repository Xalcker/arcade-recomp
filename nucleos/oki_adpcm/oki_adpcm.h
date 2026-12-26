/*
 * El ADPCM de 4 bits de los chips de OKI: cada nibble mueve una señal de 12 bits, y el paso con que lo hace crece o mengua. Lo llevan igual el
 * MSM6295 (nucleos/okim6295) y el MSM5205 (nucleos/msm5205). Es una sola cabecera: cada uno la compila dentro del suyo.
 *
 * Port a C de okiadpcm.cpp de MAME 0.289, a través de runtime/oki6295.c de Xalcker/SF2Recomp (ver PROCEDENCIA.md).
 *
 * BSD-3-Clause
 * copyright-holders: Andrew Gardner, Aaron Giles (okiadpcm.cpp)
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
#ifndef OKI_ADPCM_H
#define OKI_ADPCM_H

#include <stdint.h>

/* La señal que sigue a `senal` con ese nibble. `paso`, de 0 a 48, es el del chip, y queda en el que toca para el siguiente */
static inline int16_t oki_adpcm(int16_t senal, uint8_t *paso, unsigned nibble)
{
    /* floor(16 x 1,1^n), n = 0..48 */
    static const int16_t pasos[49] = {
        16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130, 143, 157, 173, 190,
        209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552,
    };
    static const int8_t cambio[8] = { -1, -1, -1, -1, 2, 4, 6, 8 };
    const int p = pasos[*paso];
    int dif = p / 8;
    if (nibble & 4) dif += p;
    if (nibble & 2) dif += p / 2;
    if (nibble & 1) dif += p / 4;
    const int s = senal + ((nibble & 8) ? -dif : dif), n = *paso + cambio[nibble & 7];
    *paso = (uint8_t)(n > 48 ? 48 : n < 0 ? 0 : n);
    return (int16_t)(s > 2047 ? 2047 : s < -2048 ? -2048 : s);
}

#endif
