/*
 * Kabuki (ver kabuki.h). Port a C de src/mame/capcom/kabuki.cpp de MAME 0.289 (ver PROCEDENCIA.md).
 *
 * BSD-3-Clause
 * copyright-holders: Nicola Salmoria (kabuki.cpp)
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
#include "kabuki.h"

/* Cambia entre sí los bits de cada pareja (0 y 1, 2 y 3, 4 y 5, 6 y 7) si está puesto el bit de `elige` que dice su cifra de la clave. La pareja p va con la
 * cifra p, o con la 3 - p si va al revés */
static unsigned cambiar(unsigned v, uint32_t clave, int al_reves, unsigned elige)
{
    unsigned r = 0;
    for (int p = 0; p < 4; p++) {
        const unsigned dos = v >> (2 * p) & 3u, bit = clave >> (4 * (al_reves ? 3 - p : p)) & 7u;
        r |= (elige >> bit & 1u ? (dos << 1 | dos >> 1) & 3u : dos) << (2 * p);
    }
    return r;
}

static unsigned girar(unsigned v) { return (v << 1 | v >> 7) & 0xFFu; }

static uint8_t descifrar(const KabukiClave *k, unsigned v, uint32_t elige)
{
    const unsigned baja = elige & 0xFFu, alta = elige >> 8 & 0xFFu;
    v = girar(cambiar(v, k->cambio_1, 0, baja));
    v = girar(cambiar(v, k->cambio_1 >> 16, 1, baja) ^ k->xor_);
    v = girar(cambiar(v, k->cambio_2, 1, alta));
    return (uint8_t)cambiar(v, k->cambio_2 >> 16, 0, alta);
}

void kabuki_descifrar(const KabukiClave *k, const uint8_t *cifrado, uint8_t *codigo, uint8_t *datos, uint32_t dir, uint32_t n)
{
    for (uint32_t i = 0; i < n; i++) {
        const uint8_t v = cifrado[i];
        codigo[i] = descifrar(k, v, dir + i + k->suma);
        datos[i] = descifrar(k, v, ((dir + i) ^ 0x1FC0u) + k->suma + 1u);
    }
}
