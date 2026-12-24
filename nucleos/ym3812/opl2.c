/*
 * YM3812 (OPL2): port a C de ymfm (ymfm_opl.cpp y ymfm_fm.ipp, Aaron Giles, BSD-3-Clause), el núcleo de MAME 0.289.
 * Se conservan el orden de las operaciones y los tipos de ymfm, porque el resultado depende de los redondeos de cada una.
 * Las tablas del seno, del volumen y de los incrementos del envolvente son las del port del YM2151 (nucleos/ym2151).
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

#include "opl2.h"
#include "../ym2151/opm_tablas.h"

#define ATAQUE 1
#define CAIDA 2
#define SOSTENIDO 3
#define RELAJACION 4

#define TECLA_NORMAL 0
#define TECLA_RITMO 1
#define TECLA_CSM 2

#define EG_SILENCIO 0x380u         /* EG_QUIET */
#define LONG_ONDA 0x400u

static uint16_t ondas[4][LONG_ONDA];
static int ondas_listas;

static uint32_t campo(uint32_t v, int ini, int n) { return (v >> ini) & ((1u << n) - 1u); }

static void tablas(void)
{
    if (ondas_listas) return;
    for (uint32_t i = 0; i < LONG_ONDA; i++) {
        uint32_t e = campo(i, 8, 1) ? ~i : i;
        ondas[0][i] = (uint16_t)(OPM_SENO[e & 0xff] | (campo(i, 9, 1) << 15));
    }
    uint16_t cero = ondas[0][0];
    for (uint32_t i = 0; i < LONG_ONDA; i++) {
        ondas[1][i] = campo(i, 9, 1) ? cero : ondas[0][i];
        ondas[2][i] = (uint16_t)(ondas[0][i] & 0x7fff);
        ondas[3][i] = campo(i, 8, 1) ? cero : (uint16_t)(ondas[0][i] & 0x7fff);
    }
    ondas_listas = 1;
}

/* --- registros --- */

/* Registro del operador p: se saltan dos direcciones cada seis operadores */
static uint32_t desp(uint32_t p) { return p + 2 * (p / 6); }
/* Canal del operador p y sus dos operadores (modulador y portadora) */
static uint32_t canal_de(uint32_t p) { return (p / 6) * 3 + (p % 3); }
static uint32_t modulador(uint32_t c) { return (c / 3) * 6 + (c % 3); }

static uint32_t ritmo(const Opl2 *o) { return campo(o->reg[0xbd], 5, 1); }

static uint32_t paso_de_fase(uint32_t bloque_freq, uint32_t multiplo, int32_t pm)
{
    uint32_t fnum = campo(bloque_freq, 0, 10) << 2;
    fnum += ((uint32_t)pm * campo(bloque_freq, 7, 3)) >> 1;
    fnum &= 0xfff;
    uint32_t paso = (fnum << campo(bloque_freq, 10, 3)) >> 2;
    return (paso * multiplo) >> 1;
}

static uint32_t tasa_efectiva(uint32_t cruda, uint32_t ksr)
{
    if (cruda == 0) return 0;
    uint32_t t = cruda + ksr;
    return t < 63u ? t : 63u;
}

/* Atenuación por tecla (KSL), en unidades de 0,75 dB para 6 dB por octava */
static uint32_t atenuacion_ksl(uint32_t bloque, uint32_t fnum_4msb)
{
    static const uint8_t tabla[16] = { 0, 24, 32, 37, 40, 43, 45, 47, 48, 50, 51, 52, 53, 54, 55, 56 };
    int32_t r = (int32_t)tabla[fnum_4msb] - 8 * (int32_t)(bloque ^ 7);
    return r > 0 ? (uint32_t)r : 0;
}

static void cachear(Opl2 *o, uint32_t p)
{
    Opl2Op *x = &o->op[p];
    uint32_t d = desp(p), c = canal_de(p);
    uint32_t r20 = o->reg[0x20 + d], r40 = o->reg[0x40 + d], r60 = o->reg[0x60 + d], r80 = o->reg[0x80 + d];

    x->forma = campo(o->reg[0x01], 5, 1) ? (uint8_t)(o->reg[0xe0 + d] & 3) : 0;

    uint32_t bf = x->bloque_freq = (uint32_t)((o->reg[0xb0 + c] & 0x1f) << 8) | o->reg[0xa0 + c];
    uint32_t codigo = campo(bf, 10, 3) << 1;
    codigo |= campo(bf, 9 - (int)campo(o->reg[0x08], 6, 1), 1);

    uint32_t multiple = r20 & 0x0f;
    x->multiplo = ((multiple & 0xe) | campo(0xc2aa, (int)multiple, 1)) * 2;
    if (x->multiplo == 0) x->multiplo = 1;
    x->paso_fase = campo(r20, 6, 1) ? 1 : paso_de_fase(bf, x->multiplo, 0);

    x->nivel_total = (r40 & 0x3f) << 3;
    uint32_t ksl = campo(r40, 7, 1) | (campo(r40, 6, 1) << 1);
    if (ksl != 0) x->nivel_total += atenuacion_ksl(campo(bf, 10, 3), campo(bf, 6, 4)) << ksl;

    x->sostenido = r80 >> 4;
    x->sostenido |= (x->sostenido + 1) & 0x10;
    x->sostenido <<= 5;

    uint32_t ksr = codigo >> (2 * (campo(r20, 4, 1) ^ 1));
    x->tasa[ATAQUE] = (uint8_t)tasa_efectiva((r60 >> 4) * 4, ksr);
    x->tasa[CAIDA] = (uint8_t)tasa_efectiva((r60 & 0x0f) * 4, ksr);
    x->tasa[SOSTENIDO] = campo(r20, 5, 1) ? 0 : (uint8_t)tasa_efectiva((r80 & 0x0f) * 4, ksr);
    x->tasa[RELAJACION] = (uint8_t)tasa_efectiva((r80 & 0x0f) * 4, ksr);
}

/* --- operador --- */

static void tecla(Opl2Op *x, uint32_t estado)
{
    if ((estado ^ x->llave) == 0) return;
    x->llave = (uint8_t)estado;
    if (estado != 0) {
        if (x->estado != ATAQUE) {
            x->estado = ATAQUE;
            x->fase = 0;
            if (x->tasa[ATAQUE] >= 62) x->att = 0;
        }
    } else if (x->estado < RELAJACION) {
        x->estado = RELAJACION;
    }
}

static int preparar(Opl2 *o, uint32_t p)
{
    Opl2Op *x = &o->op[p];
    cachear(o, p);
    tecla(x, x->llave_viva != 0);
    x->llave_viva &= (uint8_t)~(1u << TECLA_CSM);
    return x->estado != RELAJACION || x->att < EG_SILENCIO;
}

static void envolvente(Opl2Op *x, uint32_t cont)
{
    if (x->estado == ATAQUE && x->att == 0) x->estado = CAIDA;
    if (x->estado == CAIDA && x->att >= x->sostenido) x->estado = SOSTENIDO;

    uint32_t tasa = x->tasa[x->estado];
    uint32_t desplaza = tasa >> 2;
    cont <<= desplaza;
    if (campo(cont, 0, 11) != 0) return;

    uint32_t bits = campo(cont, desplaza <= 11 ? 11 : (int)desplaza, 3);
    uint32_t inc = campo(OPM_INCREMENTO[tasa], (int)(4 * bits), 4);

    if (x->estado == ATAQUE) {
        if (tasa < 62) x->att = (uint16_t)(x->att + (((uint32_t)~(uint32_t)x->att * inc) >> 4));
    } else {
        x->att = (uint16_t)(x->att + inc);
        if (x->att >= 0x400) x->att = 0x3ff;
    }
}

static uint32_t fase_de(const Opl2 *o, uint32_t p) { return o->op[p].fase >> 10; }

static int32_t volumen(const Opl2 *o, uint32_t p, uint32_t fase)
{
    const Opl2Op *x = &o->op[p];
    if (x->att > EG_SILENCIO) return 0;
    uint32_t seno = ondas[x->forma][fase & (LONG_ONDA - 1)];

    uint32_t env = x->att;
    if (campo(o->reg[0x20 + desp(p)], 7, 1)) env += o->lfo_am;
    env += x->nivel_total;
    if (env > 0x3ff) env = 0x3ff;

    uint32_t at = (seno & 0x7fff) + (env << 2);
    int32_t r = (int32_t)((uint32_t)OPM_POTENCIA[at & 0xff] >> campo(at, 8, 5));
    return campo(seno, 15, 1) ? -r : r;
}

/* --- LFO y ruido --- */

static int32_t lfo_y_ruido(Opl2 *o)
{
    o->ruido_lfsr <<= 1;
    o->ruido_lfsr |= campo(o->ruido_lfsr, 23, 1) ^ campo(o->ruido_lfsr, 9, 1)
                     ^ campo(o->ruido_lfsr, 8, 1) ^ campo(o->ruido_lfsr, 1, 1);

    uint32_t am = o->lfo_am_cont++;
    if (am >= 210 * 64 - 1) o->lfo_am_cont = 0;
    int desplaza = 9 - 2 * (int)campo(o->reg[0xbd], 7, 1);
    o->lfo_am = (uint8_t)((am < 105 * 64 ? am : (210 * 64 + 63 - am)) >> desplaza);

    uint32_t pm = o->lfo_pm_cont++;
    static const int8_t escala[8] = { 8, 4, 0, -4, -8, -4, 0, 4 };
    return escala[campo(pm, 10, 3)] >> (campo(o->reg[0xbd], 6, 1) ^ 1);
}

/* --- canales --- */

static int32_t recortar(int32_t v) { return v < -32768 ? -32768 : v > 32767 ? 32767 : v; }

/* El modulador con su realimentación; devuelve su muestra y la deja para la realimentación siguiente */
static int32_t primer_operador(Opl2 *o, uint32_t c)
{
    uint32_t p = modulador(c);
    int32_t opmod = 0;
    uint32_t realim = campo(o->reg[0xc0 + c], 1, 3);
    if (realim != 0) opmod = (o->fb[c][0] + o->fb[c][1]) >> (10 - realim);
    return o->fb_entrada[c] = volumen(o, p, fase_de(o, p) + (uint32_t)opmod);
}

static int32_t salida_2op(Opl2 *o, uint32_t c)
{
    uint32_t portadora = modulador(c) + 3;
    primer_operador(o, c);

    /* el OPL2 usa la muestra anterior del modulador, no la de ahora */
    int32_t r;
    if (campo(o->reg[0xc0 + c], 0, 1) == 0) {
        int32_t opmod = o->fb[c][1] >> 1;
        r = volumen(o, portadora, fase_de(o, portadora) + (uint32_t)opmod) >> 1;
    } else {
        r = o->fb[c][1] >> 1;
        r += volumen(o, portadora, fase_de(o, portadora)) >> 1;
        r = recortar(r);
    }
    return r;
}

/* Bombo: como un canal normal, salvo que en el algoritmo 1 se ignora el modulador */
static int32_t salida_bombo(Opl2 *o)
{
    int32_t uno = primer_operador(o, 6);
    int32_t opmod = campo(o->reg[0xc6], 0, 1) ? 0 : (uno >> 1);
    return (volumen(o, 15, fase_de(o, 15) + (uint32_t)opmod) >> 1) * 2;
}

/* Charles y caja (canal 7) */
static int32_t salida_charles_caja(Opl2 *o, uint32_t fase_ritmo)
{
    uint32_t ruido = campo(o->ruido_lfsr >> 23, 0, 1);
    uint32_t fase = (fase_ritmo << 9) | (0xd0u >> (2 * (ruido ^ fase_ritmo)));
    int32_t r = volumen(o, 13, fase) >> 1;
    fase = (0x100u << campo(fase_de(o, 13), 8, 1)) ^ (ruido << 8);
    r += volumen(o, 16, fase) >> 1;
    return recortar(r) * 2;
}

/* Tom y platillo (canal 8) */
static int32_t salida_tom_platillo(Opl2 *o, uint32_t fase_ritmo)
{
    int32_t r = volumen(o, 14, fase_de(o, 14)) >> 1;
    r += volumen(o, 17, 0x100u | (fase_ritmo << 9)) >> 1;
    return recortar(r) * 2;
}

/* --- API --- */

static void modo(Opl2 *o, uint8_t dato)
{
    if (dato & 0x80) o->reg[0x04] |= 0x80;
    else o->reg[0x04] = dato;
}

void opl2_reiniciar(Opl2 *o)
{
    memset(o->reg, 0, sizeof o->reg);
    o->modificado = 1;
    memset(o->fb, 0, sizeof o->fb);
    memset(o->fb_entrada, 0, sizeof o->fb_entrada);
    for (int p = 0; p < 18; p++) {
        Opl2Op *x = &o->op[p];
        x->fase = 0;
        x->att = 0x3ff;
        x->estado = RELAJACION;
        x->llave = 0;
        x->llave_viva = 0;
    }
}

void opl2_iniciar(Opl2 *o)
{
    tablas();
    memset(o, 0, sizeof *o);
    o->ruido_lfsr = 1;
    opl2_reiniciar(o);
}

/* Pone o quita un bit de tecla pedida en un operador */
static void pedir(Opl2 *o, uint32_t p, int bit, uint32_t pulsada)
{
    Opl2Op *x = &o->op[p];
    x->llave_viva = (uint8_t)((x->llave_viva & ~(1u << bit)) | ((pulsada & 1u) << bit));
}

void opl2_escribir(Opl2 *o, uint8_t reg, uint8_t dato)
{
    o->modificado = 1;
    if (reg == 0x04) {
        modo(o, dato);
        return;
    }
    o->reg[reg] = dato;
    if (reg == 0xbd) {
        uint32_t teclas = campo(dato, 5, 1) ? (dato & 0x1fu) : 0;
        pedir(o, 12, TECLA_RITMO, campo(teclas, 4, 1));
        pedir(o, 15, TECLA_RITMO, campo(teclas, 4, 1));
        pedir(o, 13, TECLA_RITMO, campo(teclas, 0, 1));
        pedir(o, 16, TECLA_RITMO, campo(teclas, 3, 1));
        pedir(o, 14, TECLA_RITMO, campo(teclas, 2, 1));
        pedir(o, 17, TECLA_RITMO, campo(teclas, 1, 1));
    } else if ((reg & 0xf0) == 0xb0 && (reg & 0x0f) < 9) {
        uint32_t c = reg & 0x0f;
        pedir(o, modulador(c), TECLA_NORMAL, campo(dato, 5, 1));
        pedir(o, modulador(c) + 3, TECLA_NORMAL, campo(dato, 5, 1));
    }
}

void opl2_csm(Opl2 *o)
{
    if (!campo(o->reg[0x08], 7, 1)) return;
    for (uint32_t p = 0; p < 18; p++) pedir(o, p, TECLA_CSM, 1);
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

/* Redondeo del DAC YM3014: ymfm::roundtrip_fp */
static int32_t redondeo_fp(int32_t v)
{
    if (v < -32768) return -32768;
    if (v > 32767) return 32767;
    int32_t explorar = v ^ (v >> 31);
    int exponente = 7 - ceros_izq((uint32_t)explorar << 17);
    if (exponente < 1) exponente = 1;
    exponente -= 1;
    int32_t mascara = (1 << exponente) - 1;
    return v & ~mascara;
}

int32_t opl2_muestra(Opl2 *o)
{
    o->relojes++;

    if (o->modificado || o->cuenta_prep++ >= 4096) {
        o->activos = 0;
        for (uint32_t c = 0; c < 9; c++) {
            int a = preparar(o, modulador(c));
            int b = preparar(o, modulador(c) + 3);
            if (a || b) o->activos |= (uint16_t)(1u << c);
        }
        o->modificado = 0;
        o->cuenta_prep = 0;
    }

    /* el divisor del reloj de envolvente es 1: el envolvente avanza en cada muestra */
    o->env_cont += 4;

    int32_t pm = lfo_y_ruido(o);

    for (uint32_t c = 0; c < 9; c++) {
        o->fb[c][0] = o->fb[c][1];
        o->fb[c][1] = o->fb_entrada[c];
        for (int k = 0; k < 2; k++) {
            uint32_t p = modulador(c) + 3 * (uint32_t)k;
            Opl2Op *x = &o->op[p];
            envolvente(x, o->env_cont >> 2);
            /* un paso de 1 es la marca de «recalcular»: sin vibrato en el operador, el LFO no cuenta */
            uint32_t paso = x->paso_fase;
            if (paso == 1) paso = paso_de_fase(x->bloque_freq, x->multiplo, campo(o->reg[0x20 + desp(p)], 6, 1) ? pm : 0);
            x->fase += paso;
        }
    }

    uint32_t fase_ritmo = 0;
    if (ritmo(o)) {
        uint32_t a = fase_de(o, 13), b = fase_de(o, 17);
        fase_ritmo = (campo(a, 2, 1) ^ campo(a, 7, 1)) | campo(a, 3, 1) | (campo(b, 5, 1) ^ campo(b, 3, 1));
    }

    int32_t s = 0;
    for (uint32_t c = 0; c < 9; c++) {
        if (!((o->activos >> c) & 1u)) continue;
        if (ritmo(o) && c == 6) s += salida_bombo(o);
        else if (ritmo(o) && c == 7) s += salida_charles_caja(o, fase_ritmo);
        else if (ritmo(o) && c == 8) s += salida_tom_platillo(o, fase_ritmo);
        else s += salida_2op(o, c);
    }
    return redondeo_fp(s);
}
