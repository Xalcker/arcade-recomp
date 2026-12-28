/*
 * YM2610 (ver ym2610.h). Lógica de ymfm: ymfm_opn.cpp (ym2610), ymfm_adpcm.cpp y, para los temporizadores y el contador de envolvente,
 * ymfm_fm.ipp (clock, engine_timer_expired, engine_mode_write y update_timer), como nucleos/ym2151/opm_temporizadores.c. La síntesis FM
 * está en ym2610_fm.c y el SSG, en ym2610_ssg.c.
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

#include "ym2610.h"
#include "ym2610_fm.h"
#include "ym2610_ssg.h"

#define FIN_CANALES 0xBFu       /* los seis de ADPCM-A y, en el bit 7, el ADPCM-B */

/* Los periodos, en ciclos del chip */
static uint64_t periodo_a(const Ym2610 *y)
{
    const unsigned na = (unsigned)y->reg[0x24] << 2 | (y->reg[0x25] & 3u);
    return (uint64_t)(1024u - na) * YM2610_CICLOS_POR_MUESTRA;
}

static uint64_t periodo_b(const Ym2610 *y) { return (uint64_t)(256u - y->reg[0x26]) * 16u * YM2610_CICLOS_POR_MUESTRA; }

/* --- ADPCM-A: seis canales de 4 bits, a un tercio de las muestras --- */

static uint8_t leer_rom(const uint8_t *rom, uint32_t tam, uint32_t dir) { return dir < tam ? rom[dir] : 0; }

/* Los registros de ADPCM-A van en 0x100 a 0x12F */
#define REG_A(y, i) ((y)->reg[0x100 + (i)])

static void a_tecla(Ym2610 *y, int c, int si)
{
    Ym2610AdpcmA *a = &y->adpcm_a[c];
    a->tocando = (uint8_t)si;
    if (!si) return;
    a->dir = (uint32_t)(REG_A(y, 0x10 + c) | REG_A(y, 0x18 + c) << 8) << 8;
    a->mitad = 0;
    a->byte = 0;
    a->acumulado = 0;
    a->paso = 0;
}

/* 1 si el canal termina en este paso */
static int a_paso(Ym2610 *y, int c)
{
    static const uint16_t pasos[49] = {
          16,   17,   19,   21,   23,   25,   28,   31,   34,   37,   41,   45,   50,   55,   60,   66,   73,   80,   88,   97,  107,
         118,  130,  143,  157,  173,  190,  209,  230,  253,  279,  307,  337,  371,  408,  449,  494,  544,  598,  658,  724,  796,
         876,  963, 1060, 1166, 1282, 1411, 1552,
    };
    static const int8_t avance[8] = { -1, -1, -1, -1, 2, 5, 7, 9 };
    Ym2610AdpcmA *a = &y->adpcm_a[c];
    unsigned dato;
    if (!a->tocando) {
        a->acumulado = 0;
        return 0;
    }
    if (!a->mitad) {
        /* la dirección final es inclusiva y solo se comparan 20 bits */
        const uint32_t fin = ((uint32_t)(REG_A(y, 0x20 + c) | REG_A(y, 0x28 + c) << 8) + 1u) << 8;
        if (!((a->dir ^ fin) & 0xFFFFFu)) {
            a->tocando = 0;
            a->acumulado = 0;
            return 1;
        }
        a->byte = leer_rom(y->rom_a, y->tam_a, a->dir++ & 0xFFFFFFu);
        dato = a->byte >> 4;
        a->mitad = 1;
    } else {
        dato = a->byte & 0x0Fu;
        a->mitad = 0;
    }
    int32_t d = (int32_t)(2u * (dato & 7u) + 1u) * pasos[a->paso] / 8;
    if (dato & 8u) d = -d;
    a->acumulado = (a->acumulado + d) & 0xFFF;          /* los 12 bits dan la vuelta, como en el MSM5205 */
    a->paso += avance[dato & 7u];
    a->paso = a->paso < 0 ? 0 : a->paso > 48 ? 48 : a->paso;
    return 0;
}

static void a_salida(const Ym2610 *y, int c, int32_t salida[2])
{
    const unsigned pan = REG_A(y, 0x08 + c);
    const int volumen = (int)((pan & 0x1Fu) ^ 0x1Fu) + (int)((REG_A(y, 0x01) & 0x3Fu) ^ 0x3Fu);
    if (volumen >= 63) return;
    const int por = 15 - (volumen & 7);
    const int baja = 4 + 1 + (volumen >> 3);
    /* el acumulador es de 12 bits: subirlo a 16 le da el signo, y la bajada va dentro de `baja` */
    const int32_t valor = (((int32_t)(int16_t)(uint16_t)(y->adpcm_a[c].acumulado << 4) * por) >> baja) & ~3;
    const int16_t v = (int16_t)valor;
    if (pan & 0x80u) salida[0] += v;
    if (pan & 0x40u) salida[1] += v;
}

/* --- ADPCM-B: un canal a frecuencia variable --- */

/* Los registros de ADPCM-B van en 0x10 a 0x1B */
#define REG_B(y, i) ((y)->reg[0x10 + (i)])

#define B_FIN           0x01u       /* los tres que se ven */
#define B_LISTO         0x02u
#define B_TOCANDO       0x04u
#define B_VACIANDO      0x08u       /* y los de dentro */
#define B_SIGUE         0x10u
#define B_PASO_MIN      127
#define B_PASO_MAX      24576
#define B_SIN_FIJAR     0xFFFFFFFFu

static void b_poner(Ym2610 *y, uint32_t pone, uint32_t quita) { y->adpcm_b.estado = (y->adpcm_b.estado & ~quita) | pone; }

static uint32_t b_inicio(const Ym2610 *y) { return (uint32_t)(REG_B(y, 2) | REG_B(y, 3) << 8) << 8; }

static void b_meter(Ym2610 *y, uint8_t dato)
{
    Ym2610AdpcmB *b = &y->adpcm_b;
    b->bufer |= (uint32_t)dato << ((24 - 4 * (int)b->nibbles) & 31);
    b->nibbles += 2;
}

static uint32_t b_sacar(Ym2610 *y, unsigned n)
{
    Ym2610AdpcmB *b = &y->adpcm_b;
    const uint32_t v = b->bufer >> (32 - 4 * n);
    b->bufer <<= 4 * n;
    b->nibbles = b->nibbles > n ? b->nibbles - n : 0;
    return v;
}

/* Pide otro byte; 1 si con él se llegó al final */
static int b_pedir(Ym2610 *y)
{
    Ym2610AdpcmB *b = &y->adpcm_b;
    if (b->dir == B_SIN_FIJAR) b->dir = b_inicio(y);
    const uint8_t dato = leer_rom(y->rom_b, y->tam_b, b->dir);
    b_meter(y, dato);
    REG_B(y, 8) = dato;
    if ((b->dir & 0xFFu) == 0xFFu) {
        const uint32_t unidad = b->dir >> 8;
        if (unidad == (uint32_t)(REG_B(y, 4) | REG_B(y, 5) << 8)) return 1;
        if (unidad == 0xFFFFu) {            /* el límite, que en el YM2610 no se puede escribir */
            b->dir = 0;
            return 0;
        }
    }
    b->dir = (b->dir + 1u) & 0xFFFFFFu;
    return 0;
}

/* Una escritura del registro de datos sin estar tocando lee un byte, como una lectura */
static void b_leer_ram(Ym2610 *y)
{
    Ym2610AdpcmB *b = &y->adpcm_b;
    if (b->dir == B_SIN_FIJAR) {
        b_poner(y, 0, B_VACIANDO);
        while (b->nibbles < 4) b_meter(y, REG_B(y, 8));
    }
    b_sacar(y, 2);
    b_poner(y, B_LISTO, 0);
    if (b->estado & B_VACIANDO) {
        if (b->nibbles == 0) {
            b_poner(y, B_FIN, B_VACIANDO);
            if (REG_B(y, 0) & 0x10u) {
                b_meter(y, REG_B(y, 8));
                b->dir = b_inicio(y);
                b_pedir(y);
            } else {
                b->dir = B_SIN_FIJAR;
            }
        }
    } else if (b_pedir(y)) {
        b_poner(y, B_VACIANDO, 0);
    }
}

static void b_escribir(Ym2610 *y, unsigned i, uint8_t dato)
{
    Ym2610AdpcmB *b = &y->adpcm_b;
    REG_B(y, i) = dato;
    if (i == 0) {
        if (dato & 0x01u) {         /* el reset para y deja la salida */
            b_poner(y, B_LISTO | (b->estado & B_SIGUE ? B_FIN : 0u), B_SIGUE);
            return;
        }
        b_poner(y, B_LISTO, B_TOCANDO | B_VACIANDO | B_SIGUE);
        b->dir = B_SIN_FIJAR;       /* las direcciones se pueden escribir después de la orden */
        if (dato & 0x80u) {
            b->bufer = 0;
            b->nibbles = 0;
            b->posicion = 0;
            b->acumulado = 0;
            b->paso = B_PASO_MIN;
            b->salida = 0;
            b_poner(y, B_TOCANDO | B_SIGUE, B_FIN);
        }
    } else if (i == 8 && !(REG_B(y, 0) & 0x80u)) {
        b_leer_ram(y);
    }
}

static void b_paso(Ym2610 *y)
{
    static const uint8_t escala[8] = { 57, 57, 57, 57, 77, 102, 128, 153 };
    Ym2610AdpcmB *b = &y->adpcm_b;
    if (!(REG_B(y, 0) & 0x80u) || !(b->estado & B_SIGUE)) {
        b->anterior = b->salida;
        b->posicion = 0;
        b_poner(y, 0, B_SIGUE);
        return;
    }
    const uint32_t posicion = b->posicion + (uint32_t)(REG_B(y, 9) | REG_B(y, 10) << 8);
    b->posicion = posicion & 0xFFFFu;
    if (posicion < 0x10000u) return;
    if (b->nibbles != 0) {
        const uint32_t dato = b_sacar(y, 1);
        int32_t d = (int32_t)(2u * (dato & 7u) + 1u) * b->paso / 8;
        if (dato & 8u) d = -d;
        b->acumulado += d;
        b->acumulado = b->acumulado < -32768 ? -32768 : b->acumulado > 32767 ? 32767 : b->acumulado;
        b->paso = b->paso * escala[dato & 7u] / 64;
        b->paso = b->paso < B_PASO_MIN ? B_PASO_MIN : b->paso > B_PASO_MAX ? B_PASO_MAX : b->paso;
        b->anterior = b->salida;
        b->salida = b->acumulado;
        if (b->nibbles == 0) {      /* el final, o la vuelta al principio */
            b->acumulado = 0;
            b->paso = B_PASO_MIN;
            b_poner(y, B_FIN, 0);
            if (!(REG_B(y, 0) & 0x10u)) b_poner(y, 0, B_SIGUE);
        }
    }
    if ((b->estado & B_SIGUE) && b->nibbles < 3 && b_pedir(y)) {
        b_sacar(y, 3);              /* las tres últimas muestras no se tocan */
        if (REG_B(y, 0) & 0x10u) b->dir = b_inicio(y);
    }
}

static void b_salida(const Ym2610 *y, int32_t salida[2])
{
    const Ym2610AdpcmB *b = &y->adpcm_b;
    int32_t v = (int32_t)(((int64_t)b->anterior * (int32_t)((b->posicion ^ 0xFFFFu) + 1u) + (int64_t)b->salida * (int32_t)b->posicion) >> 16);
    v = (v * (int32_t)REG_B(y, 11)) >> 9;
    if (REG_B(y, 1) & 0x80u) salida[0] += v;
    if (REG_B(y, 1) & 0x40u) salida[1] += v;
}

void ym2610_muestra(Ym2610 *y, int32_t salida[3])
{
    ym2610_fm_muestra(y, salida);
    if (!(y->envolvente & 3u))
        for (int c = 0; c < 6; c++)
            if (a_paso(y, c)) y->fin |= (uint8_t)(1u << c);
    b_paso(y);
    /* el fin del ADPCM-B pasa por el bit 6, que no se ve: el 7 cambia cuando cambia él */
    const uint8_t vivo = y->adpcm_b.estado & B_FIN ? 0x40u : 0u;
    if ((vivo ^ y->fin) & 0x40u) y->fin = (uint8_t)((y->fin & ~0xC0u) | vivo | (unsigned)vivo << 1);
    for (int c = 0; c < 6; c++) a_salida(y, c, salida);
    b_salida(y, salida);
    for (int i = 0; i < 2; i++) salida[i] = salida[i] < -32768 ? -32768 : salida[i] > 32767 ? 32767 : salida[i];
    salida[2] = ym2610_ssg_muestra(y);
}

void ym2610_reiniciar(Ym2610 *y)
{
    /* lo que el reset del chip no borra: las cuentas de muestras, de envolvente y del LFO, y hasta cuándo está ocupado */
    const uint32_t muestras = y->muestras, envolvente = y->envolvente, lfo_cont = y->lfo_cont, tam_a = y->tam_a, tam_b = y->tam_b;
    const uint8_t *rom_a = y->rom_a, *rom_b = y->rom_b;
    const Ym2610Ssg ssg = y->ssg;
    const uint64_t ocupado_fin = y->ocupado_fin;
    memset(y, 0, sizeof *y);
    y->ocupado_fin = ocupado_fin;
    y->ssg = ssg;
    ym2610_ssg_reiniciar(y);
    y->muestras = muestras;
    y->envolvente = envolvente;
    y->lfo_cont = lfo_cont;
    y->fm_modificado = 1;
    ym2610_fm_reiniciar(y);
    y->rom_a = rom_a;
    y->rom_b = rom_b;
    y->tam_a = tam_a;
    y->tam_b = tam_b;
    y->a = y->b = YM2610_NUNCA;
    y->fin_mascara = FIN_CANALES;
    for (int c = 0; c < 6; c++) REG_A(y, 0x08 + c) = 0xDF;      /* los dos lados y el volumen al máximo */
    y->adpcm_b.estado = B_LISTO;
    y->adpcm_b.paso = B_PASO_MIN;
}

void ym2610_iniciar(Ym2610 *y, const uint8_t *rom_a, uint32_t tam_a, const uint8_t *rom_b, uint32_t tam_b)
{
    memset(y, 0, sizeof *y);
    y->rom_a = rom_a;
    y->tam_a = tam_a;
    y->rom_b = rom_b;
    y->tam_b = tam_b;
    ym2610_reiniciar(y);
}

/* El registro 0x27: borra indicadores (bits 4 y 5) y arranca o para los temporizadores (bits 0 y 1) */
static void control(Ym2610 *y, uint8_t dato, uint64_t t)
{
    y->fm_modificado = 1;       /* el modo cambia las frecuencias del canal 2 */
    if (dato & 0x10) y->estado &= (uint8_t)~0x01u;
    if (dato & 0x20) y->estado &= (uint8_t)~0x02u;
    /* cargar uno que ya corre no lo reinicia; bajar el bit de carga lo para */
    if (!(dato & 0x02)) y->b = YM2610_NUNCA;
    else if (y->b == YM2610_NUNCA) y->b = t + periodo_b(y) - (y->muestras & 15u) * (uint64_t)YM2610_CICLOS_POR_MUESTRA;
    if (!(dato & 0x01)) y->a = YM2610_NUNCA;
    else if (y->a == YM2610_NUNCA) y->a = t + periodo_a(y);
}

static void ocupar(Ym2610 *y, uint64_t t) { y->ocupado_fin = t + 32u * 6u; }

void ym2610_ocupar(Ym2610 *y, uint64_t t) { ocupar(y, t); }

void ym2610_modo(Ym2610 *y, uint8_t dato, uint64_t t)
{
    y->reg[0x27] = dato;
    control(y, dato, t);
}

static void dato_a(Ym2610 *y, uint8_t dato, uint64_t t)
{
    const unsigned d = y->dir;
    if (d & 0x100) return;              /* la dirección se puso por el otro puerto */
    if (d == 0x10) dato = (uint8_t)((dato | 0x20) & ~0x40);     /* el ADPCM-B siempre lee de la ROM y no graba */
    if (d >= 0x10 && d < 0x1C) {
        b_escribir(y, d - 0x10, dato);
    } else if (d == 0x1C) {
        y->reg[d] = dato;
        y->fin_mascara = (uint8_t)(~dato & FIN_CANALES);
        y->fin &= (uint8_t)~(dato & FIN_CANALES);
        if (dato & 0x80u) b_poner(y, 0, B_FIN);
    } else if (d == 0x27) {
        y->reg[d] = dato;
        control(y, dato, t);
    } else if (d < 0x10) {
        ym2610_ssg_escribir(y, d, dato);
    } else {
        ym2610_fm_escribir(y, d, dato);
    }
    ocupar(y, t);
}

static void dato_b(Ym2610 *y, uint8_t dato, uint64_t t)
{
    if (!(y->dir & 0x100)) return;
    const unsigned d = y->dir;
    if (d < 0x130) {
        const unsigned i = d & 0x3Fu;
        REG_A(y, i) = dato;
        if (i == 0)
            for (int c = 0; c < 6; c++)
                if (dato & (1u << c)) a_tecla(y, c, !(dato & 0x80u));
    } else {
        ym2610_fm_escribir(y, d, dato);
    }
    ocupar(y, t);
}

void ym2610_escribir(Ym2610 *y, unsigned puerto, uint8_t dato, uint64_t t)
{
    switch (puerto & 3u) {
    case 0: y->dir = dato; break;
    case 1: dato_a(y, dato, t); break;
    case 2: y->dir = (uint16_t)(0x100u | dato); break;
    default: dato_b(y, dato, t); break;
    }
}

uint8_t ym2610_leer(const Ym2610 *y, unsigned puerto, uint64_t t)
{
    switch (puerto & 3u) {
    case 0: return (uint8_t)(y->estado | (t < y->ocupado_fin ? 0x80u : 0u));
    case 1:
        if (y->dir < 0x0E) return y->reg[y->dir];
        if (y->dir < 0x10) return 0xFF;
        return y->dir == 0xFF ? 1 : 0;
    case 2: return y->fin & y->fin_mascara;
    default: return 0;
    }
}

uint64_t ym2610_siguiente(const Ym2610 *y) { return y->a <= y->b ? y->a : y->b; }

void ym2610_vencer(Ym2610 *y)
{
    if (y->a <= y->b) {
        if (y->reg[0x27] & 0x04) y->estado |= 0x01u;
        if ((y->reg[0x27] >> 6) == 2) ym2610_fm_csm(y);
        y->a += periodo_a(y);
    } else {
        if (y->reg[0x27] & 0x08) y->estado |= 0x02u;
        y->b += periodo_b(y);
    }
}
