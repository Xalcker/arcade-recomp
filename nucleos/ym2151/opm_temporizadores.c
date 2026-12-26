/*
 * Temporizadores y estado del YM2151 (ver opm_temporizadores.h). Lógica de ymfm_fm.ipp (engine_timer_expired,
 * engine_mode_write y update_timer).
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
#include "opm_temporizadores.h"

/* Los periodos, en ciclos del chip */
static uint64_t periodo_a(const Opm *o)
{
    unsigned na = (unsigned)o->reg[0x10] << 2 | (o->reg[0x11] & 3u);
    return (uint64_t)(1024u - na) * 64u;
}

static uint64_t periodo_b(const Opm *o)
{
    return (uint64_t)(256u - o->reg[0x12]) * 1024u;
}

void opm_temp_iniciar(OpmTemp *t)
{
    t->a = t->b = OPM_NUNCA;
    t->ocupado_fin = 0;
    t->estado = 0;
}

void opm_temp_control(OpmTemp *t, const Opm *o, uint8_t dato, uint64_t ahora, uint32_t muestras, uint64_t ciclo)
{
    if (dato & 0x10) t->estado &= (uint8_t)~0x01u;
    if (dato & 0x20) t->estado &= (uint8_t)~0x02u;
    /* cargar un temporizador que ya corre no lo reinicia; bajar el bit de carga lo para */
    if (!(dato & 0x02)) t->b = OPM_NUNCA;
    else if (t->b == OPM_NUNCA) t->b = ahora + (periodo_b(o) - (muestras & 15u) * 64u) * ciclo;
    if (!(dato & 0x01)) t->a = OPM_NUNCA;
    else if (t->a == OPM_NUNCA) t->a = ahora + periodo_a(o) * ciclo;
}

void opm_temp_ocupar(OpmTemp *t, uint64_t ahora, uint64_t ciclo) { t->ocupado_fin = ahora + 64u * ciclo; }

uint64_t opm_temp_siguiente(const OpmTemp *t) { return t->a <= t->b ? t->a : t->b; }

int opm_temp_csm(const OpmTemp *t, const Opm *o) { return t->a <= t->b && (o->reg[0x14] & 0x80); }

void opm_temp_mover(OpmTemp *t, uint64_t cuanto)
{
    if (t->a != OPM_NUNCA) t->a -= cuanto;
    if (t->b != OPM_NUNCA) t->b -= cuanto;
    t->ocupado_fin = t->ocupado_fin > cuanto ? t->ocupado_fin - cuanto : 0;
}

void opm_temp_vencer(OpmTemp *t, Opm *o, uint64_t ciclo)
{
    if (t->a <= t->b) {
        if (o->reg[0x14] & 0x04) t->estado |= 0x01u;
        if (o->reg[0x14] & 0x80) opm_csm(o);
        t->a += periodo_a(o) * ciclo;
    } else {
        if (o->reg[0x14] & 0x08) t->estado |= 0x02u;
        t->b += periodo_b(o) * ciclo;
    }
}

int opm_temp_irq(const OpmTemp *t) { return (t->estado & 3u) != 0; }
