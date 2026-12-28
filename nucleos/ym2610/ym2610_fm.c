/*
 * La síntesis FM del YM2610: cuatro canales (1, 2, 4 y 5 de los seis de un OPN) de cuatro operadores. Port a C de ymfm (ymfm_opn.cpp,
 * opn_registers_base<true>, y ymfm_fm.ipp; Aaron Giles, BSD-3-Clause), con las mismas tablas y la misma
 * aritmética entera. Las tablas genéricas de ymfm (seno, potencia, incrementos y detune) son las del YM2151 común.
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
#include <string.h>

#include "../ym2151/opm_tablas.h"
#include "ym2610_fm.h"

#define ATAQUE 1
#define CAIDA 2
#define SOSTENIDO 3
#define RELAJACION 4

#define TECLA_NORMAL 0
#define TECLA_CSM 2

#define EG_SILENCIO 0x380u
#define PASO_VARIABLE 1u        /* el paso de fase se calcula en cada muestra: hay vibrato */

#define CANALES_FM 0x36u        /* los que tiene el chip */

static uint32_t campo(uint32_t v, int ini, int n) { return (v >> ini) & ((1u << n) - 1u); }

/* La onda: la atenuación del seno (abs_sin_attenuation), con el signo en el bit 15 */
static uint32_t onda(uint32_t fase)
{
    const uint32_t i = fase & 0x3FFu;
    return (uint32_t)OPM_SENO[(campo(i, 8, 1) ? ~i : i) & 0xFF] | campo(i, 9, 1) << 15;
}

/* --- los registros de un canal (`base`: 0 a 2, o 0x100 a 0x102) y de sus operadores (la base más 0, 8, 4 o 12) --- */

static const uint8_t MAPA_OP[4] = { 0, 8, 4, 12 };

static unsigned base_de(int c) { return (unsigned)(c % 3) + 0x100u * (unsigned)(c / 3); }

static uint32_t lfo_activo(const Ym2610 *y) { return campo(y->reg[0x22], 3, 1); }

static uint32_t frecuencia(const Ym2610 *y, unsigned alta, unsigned baja) { return campo(y->reg[alta], 0, 6) << 8 | y->reg[baja]; }

static uint32_t paso_de_fase(const Ym2610 *y, unsigned base, const Ym2610Op *x, int32_t pm_crudo)
{
    static const uint8_t cuanto[8][8] = {
        { 0x77, 0x77, 0x77, 0x77, 0x77, 0x77, 0x77, 0x77 }, { 0x77, 0x77, 0x77, 0x77, 0x72, 0x72, 0x72, 0x72 },
        { 0x77, 0x77, 0x77, 0x72, 0x72, 0x72, 0x17, 0x17 }, { 0x77, 0x77, 0x72, 0x72, 0x17, 0x17, 0x12, 0x12 },
        { 0x77, 0x77, 0x72, 0x17, 0x17, 0x17, 0x12, 0x07 }, { 0x77, 0x77, 0x17, 0x12, 0x07, 0x07, 0x02, 0x01 },
        { 0x77, 0x77, 0x17, 0x12, 0x07, 0x07, 0x02, 0x01 }, { 0x77, 0x77, 0x17, 0x12, 0x07, 0x07, 0x02, 0x01 },
    };
    uint32_t fnum = campo(x->bloque_freq, 0, 11) << 1;
    const uint32_t sens = campo(y->reg[0xB4 + base], 0, 3);
    if (sens != 0) {
        const uint32_t alto = campo(x->bloque_freq, 4, 7);
        const uint32_t abs_pm = (uint32_t)(pm_crudo < 0 ? -pm_crudo : pm_crudo);
        const uint32_t s = cuanto[sens][abs_pm & 7];
        int32_t ajuste = (int32_t)((alto >> campo(s, 0, 4)) + (alto >> campo(s, 4, 4)));
        if (sens > 5) ajuste <<= sens - 5;
        ajuste >>= 2;
        fnum += (uint32_t)(pm_crudo < 0 ? -ajuste : ajuste);
        fnum &= 0xFFF;
    }
    uint32_t paso = (fnum << campo(x->bloque_freq, 11, 3)) >> 2;
    paso += (uint32_t)x->detune;
    paso &= 0x1FFFF;
    return (paso * x->multiplo) >> 1;
}

static uint8_t tasa_efectiva(uint32_t cruda, uint32_t ksr)
{
    if (cruda == 0) return 0;
    const uint32_t t = cruda + ksr;
    return (uint8_t)(t < 63u ? t : 63u);
}

/* Lo que el operador k del canal c saca de los registros (cache_operator_data) */
static void cachear(Ym2610 *y, int c, int k, Ym2610Op *x)
{
    const unsigned base = base_de(c), op = base + MAPA_OP[k];
    uint32_t bf = frecuencia(y, 0xA4 + base, 0xA0 + base);
    /* en el modo de varias frecuencias, tres operadores del canal 2 llevan la suya */
    if (campo(y->reg[0x27], 6, 2) != 0 && base == 2 && k < 3) {
        const unsigned cual = k == 0 ? 1u : k == 1 ? 2u : 0u;
        bf = frecuencia(y, 0xAC + cual, 0xA8 + cual);
    }
    x->bloque_freq = bf;
    const uint32_t codigo = campo(bf, 10, 4) << 1 | campo(0xfe80u, (int)campo(bf, 7, 4), 1);
    const uint32_t detune = campo(y->reg[0x30 + op], 4, 3);
    const int32_t ajuste = OPM_DETUNE[codigo][detune & 3];
    x->detune = detune & 4 ? -ajuste : ajuste;
    x->multiplo = campo(y->reg[0x30 + op], 0, 4) * 2;
    if (x->multiplo == 0) x->multiplo = 1;
    if (!lfo_activo(y) || campo(y->reg[0xB4 + base], 0, 3) == 0) x->paso_fase = paso_de_fase(y, base, x, 0);
    else x->paso_fase = PASO_VARIABLE;
    x->nivel_total = campo(y->reg[0x40 + op], 0, 7) << 3;
    x->sostenido = campo(y->reg[0x80 + op], 4, 4);
    x->sostenido |= (x->sostenido + 1) & 0x10;
    x->sostenido <<= 5;
    const uint32_t ksr = codigo >> (campo(y->reg[0x50 + op], 6, 2) ^ 3);
    x->tasa[ATAQUE] = tasa_efectiva(campo(y->reg[0x50 + op], 0, 5) * 2, ksr);
    x->tasa[CAIDA] = tasa_efectiva(campo(y->reg[0x60 + op], 0, 5) * 2, ksr);
    x->tasa[SOSTENIDO] = tasa_efectiva(campo(y->reg[0x70 + op], 0, 5) * 2, ksr);
    x->tasa[RELAJACION] = tasa_efectiva(campo(y->reg[0x80 + op], 0, 4) * 4 + 2, ksr);
}

/* --- operador --- */

static void inicio_ataque(const Ym2610 *y, unsigned op, Ym2610Op *x, int reinicio)
{
    if (x->estado == ATAQUE) return;
    x->estado = ATAQUE;
    if (!reinicio) {
        x->invertida = (uint8_t)(campo(y->reg[0x90 + op], 3, 1) & campo(y->reg[0x90 + op], 2, 1));
        x->fase = 0;
    }
    if (x->tasa[ATAQUE] >= 62) x->att = 0;
}

static void inicio_relajacion(Ym2610Op *x)
{
    if (x->estado >= RELAJACION) return;
    x->estado = RELAJACION;
    if (x->invertida) {
        x->att = (uint16_t)((0x200 - x->att) & 0x3FF);
        x->invertida = 0;
    }
}

/* 1 si el operador puede sonar */
static int preparar(Ym2610 *y, int c, int k)
{
    Ym2610Op *x = &y->canal[c].op[k];
    cachear(y, c, k, x);
    const uint8_t tecla = x->llave_viva != 0;
    if (tecla != x->llave) {
        x->llave = tecla;
        if (tecla) inicio_ataque(y, base_de(c) + MAPA_OP[k], x, 0);
        else inicio_relajacion(x);
    }
    x->llave_viva &= (uint8_t)~(1u << TECLA_CSM);
    return x->estado != RELAJACION || x->att < EG_SILENCIO;
}

/* La envolvente en zigzag del SSG (registro 0x90) */
static void paso_ssg(const Ym2610 *y, unsigned op, Ym2610Op *x)
{
    if (!campo(x->att, 9, 1)) return;
    const uint32_t modo = campo(y->reg[0x90 + op], 0, 3);
    if (modo & 1) {
        x->invertida = (uint8_t)(campo(modo, 2, 1) ^ campo(modo, 1, 1));
        if (x->estado != ATAQUE) x->att = x->invertida ? 0x200 : 0x3FF;
    } else {
        x->invertida ^= (uint8_t)campo(modo, 1, 1);
        if (x->estado == CAIDA || x->estado == SOSTENIDO) inicio_ataque(y, op, x, 1);
        if (!campo(modo, 1, 1)) x->fase = 0;
    }
    if (x->estado == RELAJACION) x->att = 0x3FF;
}

static void paso_envolvente(const Ym2610 *y, unsigned op, Ym2610Op *x, uint32_t cont)
{
    if (x->estado == ATAQUE && x->att == 0) x->estado = CAIDA;
    if (x->estado == CAIDA && x->att >= x->sostenido) x->estado = SOSTENIDO;
    const uint32_t tasa = x->tasa[x->estado], desplaza = tasa >> 2;
    cont <<= desplaza;
    if (campo(cont, 0, 11) != 0) return;
    const uint32_t bits = campo(cont, desplaza <= 11 ? 11 : (int)desplaza, 3);
    const uint32_t inc = campo(OPM_INCREMENTO[tasa], (int)(4 * bits), 4);
    if (x->estado == ATAQUE) {
        if (tasa < 62) x->att = (uint16_t)(x->att + (((uint32_t)~(uint32_t)x->att * inc) >> 4));
        return;
    }
    if (!campo(y->reg[0x90 + op], 3, 1)) x->att = (uint16_t)(x->att + inc);
    else if (x->att < 0x200) x->att = (uint16_t)(x->att + 4 * inc);
    if (x->att >= 0x400) x->att = 0x3FF;
}

static void paso_operador(const Ym2610 *y, int c, int k, Ym2610Op *x, int32_t pm_crudo)
{
    const unsigned op = base_de(c) + MAPA_OP[k];
    if (campo(y->reg[0x90 + op], 3, 1)) paso_ssg(y, op, x);
    else x->invertida = 0;
    if (campo(y->envolvente, 0, 2) == 0) paso_envolvente(y, op, x, y->envolvente >> 2);
    x->fase += x->paso_fase == PASO_VARIABLE ? paso_de_fase(y, base_de(c), x, pm_crudo) : x->paso_fase;
}

static int32_t volumen(const Ym2610 *y, unsigned op, const Ym2610Op *x, uint32_t fase, uint32_t am)
{
    if (x->att > EG_SILENCIO) return 0;
    const uint32_t seno = onda(fase);
    uint32_t env = x->att;
    if (x->invertida) env = (0x200 - env) & 0x3FF;
    if (campo(y->reg[0x60 + op], 7, 1)) env += am;
    env += x->nivel_total;
    if (env > 0x3FF) env = 0x3FF;
    const uint32_t total = (seno & 0x7FFF) + (env << 2);
    const int32_t v = (int32_t)((uint32_t)OPM_POTENCIA[total & 0xFF] >> (total >> 8));
    return seno & 0x8000 ? -v : v;
}

/* --- el LFO --- */

static int32_t paso_lfo(Ym2610 *y)
{
    if (!lfo_activo(y)) {
        y->lfo_cont = 0;
        y->lfo_am = 0x3F;
        return 0;
    }
    static const uint8_t maximo[8] = { 109, 78, 72, 68, 63, 45, 9, 6 };
    const uint32_t sub = y->lfo_cont++ & 0xFF;
    if (sub >= maximo[campo(y->reg[0x22], 0, 3)]) y->lfo_cont += 0x101 - sub;
    y->lfo_am = (uint8_t)campo(y->lfo_cont, 8, 6);
    if (!campo(y->lfo_cont, 14, 1)) y->lfo_am ^= 0x3F;
    int32_t pm = (int32_t)campo(y->lfo_cont, 10, 3);
    if (campo(y->lfo_cont, 13, 1)) pm ^= 7;
    return campo(y->lfo_cont, 14, 1) ? -pm : pm;
}

/* --- canal --- */

static void salida_canal(Ym2610 *y, int c, int32_t salida[2])
{
    Ym2610Canal *can = &y->canal[c];
    const unsigned base = base_de(c);
    const uint32_t am = ((uint32_t)y->lfo_am << 1) >> ((1u << (campo(y->reg[0xB4 + base], 4, 2) ^ 3)) - 1u);
    const Ym2610Op *x = can->op;

    int32_t opmod = 0;
    const uint32_t realim = campo(y->reg[0xB0 + base], 3, 3);
    if (realim != 0) opmod = (can->fb[0] + can->fb[1]) >> (10 - realim);
    const int32_t op1 = can->fb_entrada = volumen(y, base + MAPA_OP[0], &x[0], (x[0].fase >> 10) + (uint32_t)opmod, am);
    if (campo(y->reg[0xB4 + base], 6, 2) == 0) return;

    /* qué entrada usa cada operador en cada algoritmo: ver ymfm (s_algorithm_ops) */
#define ALG(op2in, op3in, op4in, op1out, op2out, op3out) \
    ((op2in) | ((op3in) << 1) | ((op4in) << 4) | ((op1out) << 7) | ((op2out) << 8) | ((op3out) << 9))
    static const uint16_t algoritmos[8] = {
        ALG(1, 2, 3, 0, 0, 0), ALG(0, 5, 3, 0, 0, 0), ALG(0, 2, 6, 0, 0, 0), ALG(1, 0, 7, 0, 0, 0),
        ALG(1, 0, 3, 0, 1, 0), ALG(1, 1, 1, 0, 1, 1), ALG(1, 0, 0, 0, 1, 1), ALG(0, 0, 0, 1, 1, 1)
    };
#undef ALG
    const uint32_t alg = algoritmos[campo(y->reg[0xB0 + base], 0, 3)];

    int16_t opout[8];
    opout[0] = 0;
    opout[1] = (int16_t)op1;

    opmod = opout[campo(alg, 0, 1)] >> 1;
    opout[2] = (int16_t)volumen(y, base + MAPA_OP[1], &x[1], (x[1].fase >> 10) + (uint32_t)opmod, am);
    opout[5] = (int16_t)(opout[1] + opout[2]);

    opmod = opout[campo(alg, 1, 3)] >> 1;
    opout[3] = (int16_t)volumen(y, base + MAPA_OP[2], &x[2], (x[2].fase >> 10) + (uint32_t)opmod, am);
    opout[6] = (int16_t)(opout[1] + opout[3]);
    opout[7] = (int16_t)(opout[2] + opout[3]);

    /* el YM2610 saca un bit menos (rshift 1) y recorta cada suma */
    opmod = opout[campo(alg, 4, 3)] >> 1;
    int32_t r = volumen(y, base + MAPA_OP[3], &x[3], (x[3].fase >> 10) + (uint32_t)opmod, am) >> 1;
    for (int i = 0; i < 3; i++)
        if (campo(alg, 7 + i, 1)) {
            r += opout[1 + i] >> 1;
            r = r < -32768 ? -32768 : r > 32767 ? 32767 : r;
        }
    if (campo(y->reg[0xB4 + base], 7, 1)) salida[0] += r;
    if (campo(y->reg[0xB4 + base], 6, 1)) salida[1] += r;
}

/* --- hacia el chip --- */

void ym2610_fm_reiniciar(Ym2610 *y)
{
    memset(y->canal, 0, sizeof y->canal);
    for (int c = 0; c < 6; c++)
        for (int k = 0; k < 4; k++) {
            y->canal[c].op[k].att = 0x3FF;
            y->canal[c].op[k].estado = RELAJACION;
        }
    y->reg[0xB4] = y->reg[0xB5] = y->reg[0xB6] = 0xC0;
    y->reg[0x1B4] = y->reg[0x1B5] = y->reg[0x1B6] = 0xC0;
    y->lfo_am = 0;
    y->fm_activos = CANALES_FM;
}

static void tecla(Ym2610 *y, int c, uint32_t mascara, int tipo)
{
    for (int k = 0; k < 4; k++) {
        Ym2610Op *x = &y->canal[c].op[k];
        x->llave_viva = (uint8_t)((x->llave_viva & ~(1u << tipo)) | campo(mascara, k, 1) << tipo);
    }
}

void ym2610_fm_csm(Ym2610 *y)
{
    tecla(y, 2, 0xF, TECLA_CSM);
    y->fm_modificado = 1;
}

void ym2610_fm_escribir(Ym2610 *y, unsigned r, uint8_t dato)
{
    y->fm_modificado = 1;
    if ((r & 0xF0) == 0xA0) {
        /* la parte alta de la frecuencia espera en un registro aparte, común a los dos puertos, hasta que se escribe la baja */
        if ((r & 3) == 3) return;
        const unsigned espera = 0xB8 | (r >> 3 & 1);
        if (r & 4) {
            y->reg[espera] = dato & 0x3F;
        } else {
            y->reg[r] = dato;
            y->reg[r | 4] = y->reg[espera];
        }
        return;
    }
    if ((r & 0xF8) == 0xB8) return;
    y->reg[r] = dato;
    if (r == 0x28 && (dato & 3) != 3) tecla(y, (dato & 3) + (dato & 4 ? 3 : 0), campo(dato, 4, 4), TECLA_NORMAL);
}

void ym2610_fm_muestra(Ym2610 *y, int32_t salida[2])
{
    y->muestras++;
    /* los operadores releen los registros tras una escritura y, si no la hay, cada 4096 muestras */
    if (y->fm_modificado || y->fm_cuenta++ >= 4096) {
        y->fm_activos = 0;
        for (int c = 0; c < 6; c++) {
            if (!(CANALES_FM >> c & 1)) continue;
            int activo = 0;
            for (int k = 0; k < 4; k++) activo |= preparar(y, c, k);
            if (activo) y->fm_activos |= (uint8_t)(1u << c);
        }
        y->fm_modificado = 0;
        y->fm_cuenta = 0;
    }
    /* el divisor del reloj de envolvente es 3: la cuenta sube de 1 en 1 y salta la posición 3 */
    if (campo(++y->envolvente, 0, 2) == 3) y->envolvente += 1;
    const int32_t pm = paso_lfo(y);
    for (int c = 0; c < 6; c++) {
        if (!(CANALES_FM >> c & 1)) continue;
        Ym2610Canal *can = &y->canal[c];
        can->fb[0] = can->fb[1];
        can->fb[1] = can->fb_entrada;
        for (int k = 0; k < 4; k++) paso_operador(y, c, k, &can->op[k], pm);
    }
    salida[0] = salida[1] = 0;
    for (int c = 0; c < 6; c++)
        if (y->fm_activos >> c & 1) salida_canal(y, c, salida);
}
