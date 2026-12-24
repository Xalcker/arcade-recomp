/*
 * K054321. Port a C de k054321.cpp de MAME 0.289 (Olivier Galibert, BSD-3-Clause; el aviso completo está en k321.h y en
 * PROCEDENCIA.md).
 *
 * BSD 3-Clause License. Copyright (c) Olivier Galibert. All rights reserved.
 * Redistribution and use in source and binary forms, with or without modification, are permitted provided that the
 * following conditions are met: (1) redistributions of source code must retain the above copyright notice, this list of
 * conditions and the following disclaimer; (2) redistributions in binary form must reproduce the above copyright
 * notice, this list of conditions and the following disclaimer in the documentation and/or other materials provided
 * with the distribution; (3) neither the name of the copyright holder nor the names of its contributors may be used
 * to endorse or promote products derived from this software without specific prior written permission.
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES ARE
 * DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE.
 */
#include <math.h>

#include "k321.h"

void k321_reiniciar(K321 *k)
{
    k->activo = 0;
    k->volumen = 0;
}

void k321_principal_escribir(K321 *k, unsigned reg, uint8_t v)
{
    switch (reg) {
    case 0: k->activo = v; return;
    case 2: k->volumen = 0; return;
    case 3:
        if (v && k->volumen < 64) k->volumen++;
        return;
    case 6: k->latch[0] = v; return;
    case 7: k->latch[1] = v; return;
    default: return;                /* 1 y 4: sin efecto conocido */
    }
}

uint8_t k321_principal_leer(const K321 *k, unsigned reg) { return reg == 10 ? k->latch[2] : 0; }

void k321_sonido_escribir(K321 *k, unsigned reg, uint8_t v)
{
    if (reg == 0) k->latch[2] = v;
}

uint8_t k321_sonido_leer(const K321 *k, unsigned reg) { return reg == 2 || reg == 3 ? k->latch[reg - 2] : 0; }

void k321_ganancia(const K321 *k, float *izquierdo, float *derecho)
{
    const float vol = powf(2.0f, (float)(k->volumen - 40) / 10.0f);
    *izquierdo = k->activo & 2 ? vol : 0.0f;
    *derecho = k->activo & 1 ? vol : 0.0f;
}
