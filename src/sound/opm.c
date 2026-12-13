/*
 * YM2151 (OPM): port a C de ymfm (ymfm_opm.cpp y ymfm_fm.ipp, Aaron Giles, BSD-3-Clause), el núcleo de MAME 0.289.
 * Se conservan los nombres de los pasos (preparar, reloj, salida) y el orden de las operaciones, porque el resultado
 * depende de los redondeos de cada una. Sin SSG-EG, ritmo ni reverberación: el OPM no los tiene.
 *
 * BSD 3-Clause License. Copyright (c) 2021, Aaron Giles. All rights reserved.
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
#include <string.h>
#if defined(_MSC_VER)
#include <intrin.h>
#endif

#include "opm.h"
#include "opm_tablas.h"

#define ATAQUE 1
#define CAIDA 2
#define SOSTENIDO 3
#define RELAJACION 4

#define TECLA_NORMAL 0
#define TECLA_CSM 2

#define EG_SILENCIO 0x380u         /* EG_QUIET */
#define LONG_ONDA 0x400u

static uint16_t onda_seno[LONG_ONDA];
static int onda_lista;

static uint32_t campo(uint32_t v, int ini, int n) { return (v >> ini) & ((1u << n) - 1u); }

static uint32_t seno_abs(uint32_t entrada)
{
    if (campo(entrada, 8, 1)) entrada = ~entrada;
    return OPM_SENO[entrada & 0xff];
}

static uint32_t atenuacion_a_volumen(uint32_t entrada)
{
    return (uint32_t)OPM_POTENCIA[entrada & 0xff] >> (entrada >> 8);
}

static uint32_t incremento(uint32_t tasa, uint32_t indice)
{
    return campo(OPM_INCREMENTO[tasa], (int)(4 * indice), 4);
}

static int32_t ajuste_detune(uint32_t detune, uint32_t codigo)
{
    int32_t r = OPM_DETUNE[codigo][detune & 3];
    return campo(detune, 2, 1) ? -r : r;
}

static uint32_t opm_paso_de_fase(uint32_t bloque_freq, int32_t delta)
{
    uint32_t bloque = campo(bloque_freq, 10, 3);
    uint32_t codigo = campo(bloque_freq, 6, 4) - campo(bloque_freq, 8, 2);
    int32_t f = (int32_t)((codigo << 6) | campo(bloque_freq, 0, 6));
    f += delta;
    if ((uint32_t)f >= 768u) {
        if (f < 0) {
            f += 768;
            if (bloque-- == 0) return OPM_PASO_FASE[0] >> 7;
        } else {
            f -= 768;
            if (f >= 768) { bloque++; f -= 768; }
            if (bloque++ >= 7) return OPM_PASO_FASE[767];
        }
    }
    return OPM_PASO_FASE[f] >> (bloque ^ 7u);
}

/* --- registros --- */

static uint32_t rb(const Opm *o, uint32_t desp, int ini, int n, uint32_t extra)
{
    return campo(o->reg[desp + extra], ini, n);
}

static uint32_t ch_salida_alguna(const Opm *o, uint32_t c) { return rb(o, 0x20, 6, 2, c); }
static uint32_t ch_salida_0(const Opm *o, uint32_t c) { return rb(o, 0x20, 6, 1, c); }
static uint32_t ch_salida_1(const Opm *o, uint32_t c) { return rb(o, 0x20, 7, 1, c); }
static uint32_t ch_realim(const Opm *o, uint32_t c) { return rb(o, 0x20, 3, 3, c); }
static uint32_t ch_algoritmo(const Opm *o, uint32_t c) { return rb(o, 0x20, 0, 3, c); }
static uint32_t ch_bloque_freq(const Opm *o, uint32_t c) { return (rb(o, 0x28, 0, 7, c) << 6) | rb(o, 0x30, 2, 6, c); }
static uint32_t ch_pm_sens(const Opm *o, uint32_t c) { return rb(o, 0x38, 4, 3, c); }
static uint32_t ch_am_sens(const Opm *o, uint32_t c) { return rb(o, 0x38, 0, 2, c); }
static uint32_t op_detune(const Opm *o, uint32_t p) { return rb(o, 0x40, 4, 3, p); }
static uint32_t op_multiple(const Opm *o, uint32_t p) { return rb(o, 0x40, 0, 4, p); }
static uint32_t op_nivel(const Opm *o, uint32_t p) { return rb(o, 0x60, 0, 7, p); }
static uint32_t op_ksr(const Opm *o, uint32_t p) { return rb(o, 0x80, 6, 2, p); }
static uint32_t op_ataque(const Opm *o, uint32_t p) { return rb(o, 0x80, 0, 5, p); }
static uint32_t op_am_activo(const Opm *o, uint32_t p) { return rb(o, 0xa0, 7, 1, p); }
static uint32_t op_caida(const Opm *o, uint32_t p) { return rb(o, 0xa0, 0, 5, p); }
static uint32_t op_detune2(const Opm *o, uint32_t p) { return rb(o, 0xc0, 6, 2, p); }
static uint32_t op_sostenido_tasa(const Opm *o, uint32_t p) { return rb(o, 0xc0, 0, 5, p); }
static uint32_t op_nivel_sost(const Opm *o, uint32_t p) { return rb(o, 0xe0, 4, 4, p); }
static uint32_t op_relajacion(const Opm *o, uint32_t p) { return rb(o, 0xe0, 0, 4, p); }

static uint32_t ruido_frecuencia(const Opm *o) { return campo(o->reg[0x0f], 0, 5) ^ 0x1f; }
static uint32_t ruido_activo(const Opm *o) { return campo(o->reg[0x0f], 7, 1); }
static uint32_t lfo_reinicio(const Opm *o) { return campo(o->reg[0x01], 1, 1); }
static uint32_t lfo_tasa(const Opm *o) { return o->reg[0x18]; }
static uint32_t lfo_am_prof(const Opm *o) { return campo(o->reg[0x19], 0, 7); }
static uint32_t lfo_pm_prof(const Opm *o) { return campo(o->reg[0x1a], 0, 7); }
static uint32_t lfo_forma(const Opm *o) { return campo(o->reg[0x1b], 0, 2); }

/* Operadores de cada canal en el orden de ymfm: { c, c + 16, c + 8, c + 24 } */
static const uint8_t MAPA_OP[4] = { 0, 16, 8, 24 };

static uint32_t tasa_efectiva(uint32_t cruda, uint32_t ksr)
{
    if (cruda == 0) return 0;
    uint32_t t = cruda + ksr;
    return t < 63u ? t : 63u;
}

static uint32_t paso_fase_calc(const Opm *o, uint32_t canal, uint32_t p, const OpmOp *c, int32_t pm_crudo)
{
    static const int16_t delta2[4] = { 0, (600 * 64 + 50) / 100, (781 * 64 + 50) / 100, (950 * 64 + 50) / 100 };
    int32_t delta = delta2[op_detune2(o, p)];
    uint32_t sens = ch_pm_sens(o, canal);
    if (sens != 0) {
        if (sens < 6) delta += pm_crudo >> (6 - sens);
        else delta += (int32_t)((uint32_t)pm_crudo << (sens - 5));
    }
    uint32_t paso = opm_paso_de_fase(c->bloque_freq, delta);
    paso += (uint32_t)c->detune;
    return (paso * c->multiplo) >> 1;
}

static void cachear(Opm *o, OpmOp *x, uint32_t p)
{
    uint32_t canal = x->canal;
    uint32_t bf = x->bloque_freq = ch_bloque_freq(o, canal);
    uint32_t codigo = campo(bf, 8, 5);
    x->detune = ajuste_detune(op_detune(o, p), codigo);
    x->multiplo = op_multiple(o, p) * 2;
    if (x->multiplo == 0) x->multiplo = 1;
    if (lfo_pm_prof(o) == 0 || ch_pm_sens(o, canal) == 0) x->paso_fase = paso_fase_calc(o, canal, p, x, 0);
    else x->paso_fase = 1;
    x->nivel_total = op_nivel(o, p) << 3;
    x->sostenido = op_nivel_sost(o, p);
    x->sostenido |= (x->sostenido + 1) & 0x10;
    x->sostenido <<= 5;
    uint32_t ksr = codigo >> (op_ksr(o, p) ^ 3);
    x->tasa[ATAQUE] = (uint8_t)tasa_efectiva(op_ataque(o, p) * 2, ksr);
    x->tasa[CAIDA] = (uint8_t)tasa_efectiva(op_caida(o, p) * 2, ksr);
    x->tasa[SOSTENIDO] = (uint8_t)tasa_efectiva(op_sostenido_tasa(o, p) * 2, ksr);
    x->tasa[RELAJACION] = (uint8_t)tasa_efectiva(op_relajacion(o, p) * 4 + 2, ksr);
}

/* --- operador --- */

static void op_inicio_ataque(OpmOp *x, int reinicio)
{
    if (x->estado == ATAQUE) return;
    x->estado = ATAQUE;
    if (!reinicio) x->fase = 0;
    if (x->tasa[ATAQUE] >= 62) x->att = 0;
}

static void op_inicio_relajacion(OpmOp *x)
{
    if (x->estado >= RELAJACION) return;
    x->estado = RELAJACION;
}

static void op_tecla(OpmOp *x, uint32_t estado)
{
    if ((estado ^ x->llave) != 0) {
        x->llave = (uint8_t)estado;
        if (estado != 0) op_inicio_ataque(x, 0);
        else op_inicio_relajacion(x);
    }
}

static int op_preparar(Opm *o, OpmOp *x, uint32_t p)
{
    cachear(o, x, p);
    op_tecla(x, x->llave_viva != 0);
    x->llave_viva &= (uint8_t)~(1u << TECLA_CSM);
    return x->estado != RELAJACION || x->att < EG_SILENCIO;
}

static void op_envolvente(OpmOp *x, uint32_t cont)
{
    if (x->estado == ATAQUE && x->att == 0) x->estado = CAIDA;
    if (x->estado == CAIDA && x->att >= x->sostenido) x->estado = SOSTENIDO;

    uint32_t tasa = x->tasa[x->estado];
    uint32_t desplaza = tasa >> 2;
    cont <<= desplaza;
    if (campo(cont, 0, 11) != 0) return;

    uint32_t bits = campo(cont, desplaza <= 11 ? 11 : (int)desplaza, 3);
    uint32_t inc = incremento(tasa, bits);

    if (x->estado == ATAQUE) {
        if (tasa < 62) x->att = (uint16_t)(x->att + (((uint32_t)~(uint32_t)x->att * inc) >> 4));
    } else {
        x->att = (uint16_t)(x->att + inc);
        if (x->att >= 0x400) x->att = 0x3ff;
    }
}

static void op_reloj(const Opm *o, OpmOp *x, uint32_t cont_env, int32_t pm_crudo, uint32_t p)
{
    if (campo(cont_env, 0, 2) == 0) op_envolvente(x, cont_env >> 2);
    uint32_t paso = x->paso_fase;
    if (paso == 1) paso = paso_fase_calc(o, x->canal, p, x, pm_crudo);
    x->fase += paso;
}

static uint32_t op_atenuacion_env(const Opm *o, const OpmOp *x, uint32_t p, uint32_t am)
{
    uint32_t r = x->att;
    if (op_am_activo(o, p)) r += am;
    r += x->nivel_total;
    return r < 0x3ffu ? r : 0x3ffu;
}

static int32_t op_volumen(const Opm *o, const OpmOp *x, uint32_t p, uint32_t fase, uint32_t am)
{
    if (x->att > EG_SILENCIO) return 0;
    uint32_t seno = onda_seno[fase & (LONG_ONDA - 1)];
    uint32_t env = op_atenuacion_env(o, x, p, am) << 2;
    int32_t r = (int32_t)atenuacion_a_volumen((seno & 0x7fff) + env);
    return campo(seno, 15, 1) ? -r : r;
}

static int32_t op_volumen_ruido(const Opm *o, const OpmOp *x, uint32_t p, uint32_t am)
{
    int32_t r = (int32_t)((op_atenuacion_env(o, x, p, am) ^ 0x3ffu) << 1);
    return campo(o->ruido_est, 0, 1) ? -r : r;
}

/* --- LFO y ruido --- */

static int32_t lfo_y_ruido(Opm *o)
{
    uint32_t frec = ruido_frecuencia(o);
    for (int rep = 0; rep < 2; rep++) {
        o->ruido_lfsr <<= 1;
        o->ruido_lfsr |= campo(o->ruido_lfsr, 17, 1) ^ campo(o->ruido_lfsr, 14, 1) ^ 1u;
        if (o->ruido_cont++ >= frec) {
            o->ruido_cont = 0;
            o->ruido_est = (uint8_t)campo(o->ruido_lfsr, 17, 1);
        }
    }

    uint32_t tasa = lfo_tasa(o);
    o->lfo_cont += (0x10u | campo(tasa, 0, 4)) << campo(tasa, 4, 4);
    if (lfo_reinicio(o)) o->lfo_cont = 0;

    uint32_t lfo = campo(o->lfo_cont, 22, 8);
    uint32_t ruido = campo(o->ruido_lfsr, 17, 8);
    o->lfo_onda[3][(lfo + 1) & 0xff] = (int16_t)(ruido | (ruido << 8));

    int32_t ampm = o->lfo_onda[lfo_forma(o)][lfo];
    o->lfo_am = (uint8_t)(((ampm & 0xff) * (int32_t)lfo_am_prof(o)) >> 7);
    return ((ampm >> 8) * (int32_t)lfo_pm_prof(o)) >> 7;
}

static uint32_t lfo_am_desplazado(const Opm *o, uint32_t canal)
{
    uint32_t sens = ch_am_sens(o, canal);
    if (sens == 0) return 0;
    return (uint32_t)o->lfo_am << (sens - 1);
}

/* --- canal --- */

static OpmOp *op_de(Opm *o, uint32_t canal, int k) { return &o->op[canal + MAPA_OP[k]]; }

static void salida_canal(Opm *o, uint32_t c, int32_t salida[2])
{
    uint32_t am = lfo_am_desplazado(o, c);
    OpmOp *op1 = op_de(o, c, 0), *op2 = op_de(o, c, 1), *op3 = op_de(o, c, 2), *op4 = op_de(o, c, 3);

    int32_t opmod = 0;
    uint32_t realim = ch_realim(o, c);
    if (realim != 0) opmod = (o->fb[c][0] + o->fb[c][1]) >> (10 - realim);

    int32_t op1v = o->fb_entrada[c] = op_volumen(o, op1, c + MAPA_OP[0], (op1->fase >> 10) + (uint32_t)opmod, am);
    if (ch_salida_alguna(o, c) == 0) return;

    /* qué entrada usa cada operador en cada algoritmo: ver ymfm (s_algorithm_ops) */
#define ALG(op2in, op3in, op4in, op1out, op2out, op3out) \
    ((op2in) | ((op3in) << 1) | ((op4in) << 4) | ((op1out) << 7) | ((op2out) << 8) | ((op3out) << 9))
    static const uint16_t algoritmos[8] = {
        ALG(1, 2, 3, 0, 0, 0), ALG(0, 5, 3, 0, 0, 0), ALG(0, 2, 6, 0, 0, 0), ALG(1, 0, 7, 0, 0, 0),
        ALG(1, 0, 3, 0, 1, 0), ALG(1, 1, 1, 0, 1, 1), ALG(1, 0, 0, 0, 1, 1), ALG(0, 0, 0, 1, 1, 1)
    };
#undef ALG
    uint32_t alg = algoritmos[ch_algoritmo(o, c)];

    int16_t opout[8];
    opout[0] = 0;
    opout[1] = (int16_t)op1v;

    opmod = opout[campo(alg, 0, 1)] >> 1;
    opout[2] = (int16_t)op_volumen(o, op2, c + MAPA_OP[1], (op2->fase >> 10) + (uint32_t)opmod, am);
    opout[5] = (int16_t)(opout[1] + opout[2]);

    opmod = opout[campo(alg, 1, 3)] >> 1;
    opout[3] = (int16_t)op_volumen(o, op3, c + MAPA_OP[2], (op3->fase >> 10) + (uint32_t)opmod, am);
    opout[6] = (int16_t)(opout[1] + opout[3]);
    opout[7] = (int16_t)(opout[2] + opout[3]);

    int32_t r;
    if (ruido_activo(o) && c == 7) {
        r = op_volumen_ruido(o, op4, c + MAPA_OP[3], am);
    } else {
        opmod = opout[campo(alg, 4, 3)] >> 1;
        r = op_volumen(o, op4, c + MAPA_OP[3], (op4->fase >> 10) + (uint32_t)opmod, am);
    }

    const int32_t maximo = 32767, minimo = -32768;
    if (campo(alg, 7, 1)) { r += opout[1]; r = r < minimo ? minimo : r > maximo ? maximo : r; }
    if (campo(alg, 8, 1)) { r += opout[2]; r = r < minimo ? minimo : r > maximo ? maximo : r; }
    if (campo(alg, 9, 1)) { r += opout[3]; r = r < minimo ? minimo : r > maximo ? maximo : r; }

    if (ch_salida_0(o, c)) salida[0] += r;
    if (ch_salida_1(o, c)) salida[1] += r;
}

/* --- API --- */

static void tablas(void)
{
    if (onda_lista) return;
    for (uint32_t i = 0; i < LONG_ONDA; i++) onda_seno[i] = (uint16_t)(seno_abs(i) | (campo(i, 9, 1) << 15));
    onda_lista = 1;
}

static void formas_lfo(Opm *o)
{
    for (uint32_t i = 0; i < 256; i++) {
        uint8_t am = (uint8_t)(i ^ 0xff);
        uint8_t pm = (uint8_t)i;
        o->lfo_onda[0][i] = (int16_t)(uint16_t)(am | (pm << 8));
        am = campo(i, 7, 1) ? 0 : 0xff;
        pm = (uint8_t)(am ^ 0x80);
        o->lfo_onda[1][i] = (int16_t)(uint16_t)(am | (pm << 8));
        am = (uint8_t)(campo(i, 7, 1) ? (i << 1) : ((i ^ 0xff) << 1));
        pm = campo(i, 6, 1) ? am : (uint8_t)~am;
        o->lfo_onda[2][i] = (int16_t)(uint16_t)(am | (pm << 8));
        o->lfo_onda[3][i] = 0;
    }
}

void opm_reiniciar(Opm *o)
{
    memset(o->reg, 0, sizeof o->reg);
    for (int i = 0x20; i < 0x28; i++) o->reg[i] = 0xc0;
    opm_modo(o, 0);
    memset(o->fb, 0, sizeof o->fb);
    memset(o->fb_entrada, 0, sizeof o->fb_entrada);
    for (int i = 0; i < 32; i++) {
        OpmOp *x = &o->op[i];
        x->fase = 0;
        x->att = 0x3ff;
        x->estado = RELAJACION;
        x->llave = 0;
        x->llave_viva = 0;
    }
}

void opm_iniciar(Opm *o)
{
    tablas();
    memset(o, 0, sizeof *o);
    o->ruido_lfsr = 1;
    formas_lfo(o);
    for (int c = 0; c < 8; c++)
        for (int k = 0; k < 4; k++) o->op[c + MAPA_OP[k]].canal = (uint8_t)c;
    o->modificado = 1;
    opm_reiniciar(o);
}

void opm_modo(Opm *o, uint8_t dato)
{
    o->reg[0x14] = dato;
    o->modificado = 1;
}

void opm_escribir(Opm *o, uint8_t reg, uint8_t dato)
{
    o->modificado = 1;
    if (reg == 0x19) o->reg[reg + (dato >> 7)] = dato;
    else if (reg != 0x1a) o->reg[reg] = dato;
    if (reg == 0x08) {
        uint32_t canal = campo(dato, 0, 3), mascara = campo(dato, 3, 4);
        for (int k = 0; k < 4; k++) {
            OpmOp *x = op_de(o, canal, k);
            x->llave_viva = (uint8_t)((x->llave_viva & ~(1u << TECLA_NORMAL)) | (campo(mascara, k, 1) << TECLA_NORMAL));
        }
    }
}

void opm_csm(Opm *o)
{
    for (uint32_t c = 0; c < 8; c++)
        for (int k = 0; k < 4; k++) {
            OpmOp *x = op_de(o, c, k);
            x->llave_viva = (uint8_t)((x->llave_viva & ~(1u << TECLA_CSM)) | (1u << TECLA_CSM));
        }
    o->modificado = 1;
}

/* Ceros por la izquierda de un valor de 32 bits (32 si es cero). __builtin_clz no existe en MSVC. */
static int ceros_izq(uint32_t v)
{
    if (v == 0) return 32;
#if defined(_MSC_VER)
    unsigned long i;
    _BitScanReverse(&i, v);
    return 31 - (int)i;
#else
    return __builtin_clz(v);
#endif
}

/* Redondeo del DAC YM3012: ymfm::roundtrip_fp */
static int32_t redondeo_fp(int32_t v)
{
    if (v < -32768) return -32768;
    if (v > 32767) return 32767;
    int32_t explorar = v ^ (v >> 31);
    uint32_t arriba = (uint32_t)explorar << 17;
    int ceros = ceros_izq(arriba);
    int exponente = 7 - ceros;
    if (exponente < 1) exponente = 1;
    exponente -= 1;
    int32_t mascara = (1 << exponente) - 1;
    return v & ~mascara;
}

void opm_muestra(Opm *o, int32_t salida[2])
{
    o->relojes++;

    if (o->modificado || o->cuenta_prep++ >= 4096) {
        o->activos = 0;
        for (uint32_t c = 0; c < 8; c++) {
            int activo = 0;
            for (int k = 0; k < 4; k++)
                if (op_preparar(o, op_de(o, c, k), c + MAPA_OP[k])) activo = 1;
            if (activo) o->activos |= (uint8_t)(1u << c);
        }
        o->modificado = 0;
        o->cuenta_prep = 0;
    }

    /* el divisor del reloj de envolvente es 3: la cuenta sube de 1 en 1 y salta la posición 3 */
    if (campo(++o->env_cont, 0, 2) == 3) o->env_cont += 1;

    int32_t pm = lfo_y_ruido(o);

    for (uint32_t c = 0; c < 8; c++) {
        o->fb[c][0] = o->fb[c][1];
        o->fb[c][1] = o->fb_entrada[c];
        for (int k = 0; k < 4; k++) op_reloj(o, op_de(o, c, k), o->env_cont, pm, c + MAPA_OP[k]);
    }

    salida[0] = salida[1] = 0;
    for (uint32_t c = 0; c < 8; c++)
        if ((o->activos >> c) & 1u) salida_canal(o, c, salida);
    salida[0] = redondeo_fp(salida[0]);
    salida[1] = redondeo_fp(salida[1]);
}
