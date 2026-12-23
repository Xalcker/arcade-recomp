/*
 * Temporizadores y estado del YM3812 (ver opl2_temporizadores.h). Los periodos, la recarga y el primer periodo corto del
 * temporizador 2 siguen la lógica de ymfm_fm.ipp (engine_timer_expired, engine_mode_write y update_timer), la misma que ya
 * está en nucleos/ym2151/opm_temporizadores.c; el significado de los registros 2, 3 y 4 y del estado, la hoja de datos.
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
#include "opl2_temporizadores.h"

#define MUESTRA 72u             /* ciclos del reloj del chip por muestra: 18 operadores por un preescalado de 4 */

static uint64_t periodo_1(const Opl2Temp *t) { return (uint64_t)(256u - t->reg2) * 4u * MUESTRA * t->unidades; }

static uint64_t periodo_2(const Opl2Temp *t) { return (uint64_t)(256u - t->reg3) * 16u * MUESTRA * t->unidades; }

void opl2_temp_iniciar(Opl2Temp *t, uint32_t unidades)
{
    t->t1 = t->t2 = OPL2_NUNCA;
    t->unidades = unidades;
    t->reg2 = t->reg3 = t->reg4 = 0;
    t->estado = 0;
}

void opl2_temp_escribir(Opl2Temp *t, uint8_t registro, uint8_t dato, uint64_t ahora)
{
    if (registro == 2) t->reg2 = dato;
    else if (registro == 3) t->reg3 = dato;
    else if (registro == 4) {
        if (dato & 0x80) { t->estado = 0; return; }     /* reconocer la IRQ: el resto de bits no cuenta */
        t->reg4 = dato;
        if (dato & 0x40) t->estado &= (uint8_t)~0x40u;  /* enmascarado: se borra su indicador */
        if (dato & 0x20) t->estado &= (uint8_t)~0x20u;
        /* cargar un temporizador que ya corre no lo reinicia; bajar su bit lo para */
        if (!(dato & 0x02)) t->t2 = OPL2_NUNCA;
        else if (t->t2 == OPL2_NUNCA) {
            /* el multiplicador de 16 corre libre: el primer periodo es más corto en (muestras generadas & 15) muestras, y
             * las generadas en el instante `ahora` cuentan la del instante 0 */
            uint64_t muestras = ahora / (MUESTRA * t->unidades) + 1u;
            t->t2 = ahora + periodo_2(t) - (muestras & 15u) * MUESTRA * t->unidades;
        }
        if (!(dato & 0x01)) t->t1 = OPL2_NUNCA;
        else if (t->t1 == OPL2_NUNCA) t->t1 = ahora + periodo_1(t);
    }
}

uint64_t opl2_temp_siguiente(const Opl2Temp *t) { return t->t1 <= t->t2 ? t->t1 : t->t2; }

void opl2_temp_vencer(Opl2Temp *t)
{
    if (t->t1 <= t->t2) {
        if (!(t->reg4 & 0x40)) t->estado |= 0x40u;
        t->t1 += periodo_1(t);
    } else {
        if (!(t->reg4 & 0x20)) t->estado |= 0x20u;
        t->t2 += periodo_2(t);
    }
}

/* Los bits 1 y 2 del puerto se leen en 1 (medido en MAME: el estado con la IRQ del temporizador 1 es 0xC6) */
uint8_t opl2_temp_estado(const Opl2Temp *t) { return (uint8_t)(t->estado | (t->estado ? 0x80u : 0u) | 0x06u); }

int opl2_temp_irq(const Opl2Temp *t) { return t->estado != 0; }
