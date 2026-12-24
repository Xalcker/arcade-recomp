/*
 * K054539 (TOP). Port a C de k054539.cpp de MAME 0.289 (Olivier Galibert, BSD-3-Clause; el aviso completo está en k539.h y en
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
#include <string.h>

#include "k539.h"

/* MAME no funde multiplicación y suma (compila para x86-64 sin FMA); aquí tampoco, o cambiaría algún último bit */
#if defined(__clang__) || !defined(__GNUC__)
#pragma STDC FP_CONTRACT OFF
#endif

#define VOL_TOPE 1.80

static double tab_vol[256];     /* 0 = sin atenuación, 0x40 = -36 dB; con el 1/4 de MAME */
static double tab_pan[0xF];     /* potencia constante */
static int tablas_hechas;

static void hacer_tablas(void)
{
    for (int i = 0; i < 256; i++) tab_vol[i] = pow(10.0, (-36.0 * (double)i / (double)0x40) / 20.0) / 4.0;
    for (int i = 0; i < 0xF; i++) tab_pan[i] = sqrt((double)i) / sqrt((double)0xE);
    tablas_hechas = 1;
}

void k539_iniciar(K539 *k)
{
    if (!tablas_hechas) hacer_tablas();
    memset(k, 0, sizeof *k);
}

void k539_reiniciar(K539 *k)
{
    k->regs[0x22C] = 0;
    k->regs[0x22F] = 0;
    memset(k->ram, 0, sizeof k->ram);
}

/* Con el bit 7 de 0x22F, el chip no toca sus registros */
static int actualiza(const K539 *k) { return !(k->regs[0x22F] & 0x80); }

static void pulsar(K539 *k, int c)
{
    if (actualiza(k)) k->regs[0x22C] |= (uint8_t)(1 << c);
}

static void soltar(K539 *k, int c)
{
    if (actualiza(k)) k->regs[0x22C] &= (uint8_t)~(1 << c);
}

static uint8_t leer_rom(const uint8_t *rom, uint32_t tam, uint32_t a)
{
    a &= 0xFFFFFFu;
    if (tam && !(tam & (tam - 1u))) return rom[a & (tam - 1u)];
    return a < tam ? rom[a] : 0;
}

static uint32_t dir_de_ram(int32_t p) { return (uint32_t)(p & 0x3FFF) | (uint32_t)((p & 0x10000) >> 2); }

void k539_escribir(K539 *k, unsigned reg, uint8_t v)
{
    if (reg >= K539_REGS) return;
    const int retiene = k->regs[0x22F] & 1;     /* UPDATE_AT_KEYON de MAME, que init_chip deja siempre puesto */
    if (retiene && reg < 0x100u) {
        const int i = (int)(reg & 0x1Fu) - 0xC;
        if (i >= 0 && i <= 2) { k->pos_latch[reg >> 5][i] = v; return; }
    } else {
        switch (reg) {
        case 0x214:
            for (int c = 0; c < 8; c++) {
                if (!(v & (1 << c))) continue;
                if (retiene) memcpy(k->regs + c * 0x20 + 0xC, k->pos_latch[c], 3);
                pulsar(k, c);
            }
            break;
        case 0x215:
            for (int c = 0; c < 8; c++)
                if (v & (1 << c)) soltar(k, c);
            break;
        case 0x22D:
            if (k->rom_sel == 0x80) k->ram[dir_de_ram(k->cur_ptr)] = v;
            k->cur_ptr = (k->cur_ptr + 1) & 0x1FFFF;
            break;
        case 0x22E:
            k->rom_sel = v;
            k->cur_ptr = 0;
            break;
        default:
            break;
        }
    }
    k->regs[reg] = v;
}

uint8_t k539_leer(K539 *k, unsigned reg, const uint8_t *rom, uint32_t rom_tam)
{
    if (reg >= K539_REGS) return 0;
    if (reg == 0x22D) {
        if (!(k->regs[0x22F] & 0x10)) return 0;
        const uint8_t v = k->rom_sel == 0x80 ? k->ram[dir_de_ram(k->cur_ptr)]
                                             : leer_rom(rom, rom_tam, 0x20000u * k->rom_sel + (uint32_t)k->cur_ptr);
        k->cur_ptr = (k->cur_ptr + 1) & 0x1FFFF;
        return v;
    }
    return k->regs[reg];
}

static int16_t rev_leer(const K539 *k, uint32_t i) { return (int16_t)(uint16_t)(k->ram[2 * i] | (k->ram[2 * i + 1] << 8)); }

static void rev_poner(K539 *k, uint32_t i, int v)
{
    k->ram[2 * i] = (uint8_t)v;
    k->ram[2 * i + 1] = (uint8_t)((unsigned)v >> 8);
}

/* Las tres direcciones de 24 bits de una voz */
static int32_t dir24(const uint8_t *r) { return (int32_t)(r[0] | ((uint32_t)r[1] << 8) | ((uint32_t)r[2] << 16)); }

void k539_muestra(K539 *k, const uint8_t *rom, uint32_t rom_tam, int32_t salida[2])
{
    static const int16_t dpcm[16] = {
        0 * 0x100,   1 * 0x100,   2 * 0x100,   4 * 0x100,  8 * 0x100, 16 * 0x100, 32 * 0x100, 64 * 0x100,
        0 * 0x100, -64 * 0x100, -32 * 0x100, -16 * 0x100, -8 * 0x100, -4 * 0x100, -2 * 0x100, -1 * 0x100
    };
    salida[0] = salida[1] = 0;
    if (!(k->regs[0x22F] & 1)) return;

    double l = rev_leer(k, (uint32_t)k->reverb_pos);
    double r = l;
    rev_poner(k, (uint32_t)k->reverb_pos, 0);

    for (int c = 0; c < 8; c++) {
        if (!(k->regs[0x22C] & (1 << c))) continue;
        uint8_t *b1 = k->regs + 0x20 * c;
        const uint8_t *b2 = k->regs + 0x200 + 2 * c;
        K539Canal *v = &k->canal[c];

        int32_t delta = dir24(b1);
        const int vol = b1[3];
        int bval = vol + b1[4];
        if (bval > 255) bval = 255;
        int pan = b1[5];
        if (pan >= 0x81 && pan <= 0x8F) pan -= 0x81;
        else if (pan >= 0x11 && pan <= 0x1F) pan -= 0x11;
        else pan = 0x18 - 0x11;

        double lvol = tab_vol[vol] * tab_pan[pan];
        if (lvol > VOL_TOPE) lvol = VOL_TOPE;
        double rvol = tab_vol[vol] * tab_pan[0xE - pan];
        if (rvol > VOL_TOPE) rvol = VOL_TOPE;
        double rbvol = tab_vol[bval] / 2;
        if (rbvol > VOL_TOPE) rbvol = VOL_TOPE;

        int rdelta = (b1[6] | (b1[7] << 8)) >> 3;
        rdelta = (rdelta + k->reverb_pos) & 0x3FFF;

        int32_t pos = dir24(b1 + 0xC);
        int32_t paso_frac, paso_pos;
        if (b2[0] & 0x20) {                 /* al revés */
            delta = -delta;
            paso_frac = 0x10000;
            paso_pos = -1;
        } else {
            paso_frac = -0x10000;
            paso_pos = 1;
        }

        int32_t frac, val, pval;
        if ((uint32_t)pos != v->pos) {      /* la posición la cambió el programa: empieza de cero */
            v->pos = (uint32_t)pos;
            frac = val = pval = 0;
        } else {
            frac = (int32_t)v->pfrac;
            val = v->val;
            pval = v->pval;
        }

        switch (b2[0] & 0xC) {
        case 0x0:                           /* PCM de 8 bits */
            frac += delta;
            while (frac & ~0xFFFF) {
                frac += paso_frac;
                pos += paso_pos;
                pval = val;
                val = (int16_t)(uint16_t)(leer_rom(rom, rom_tam, (uint32_t)pos) << 8);
                if (val == -32768 && (b2[1] & 1)) {
                    pos = dir24(b1 + 0x8);
                    val = (int16_t)(uint16_t)(leer_rom(rom, rom_tam, (uint32_t)pos) << 8);
                }
                if (val == -32768) {
                    soltar(k, c);
                    val = 0;
                    break;
                }
            }
            break;

        case 0x4:                           /* PCM de 16 bits, byte bajo primero */
            paso_pos *= 2;
            frac += delta;
            while (frac & ~0xFFFF) {
                frac += paso_frac;
                pos += paso_pos;
                pval = val;
                val = (int16_t)(uint16_t)(leer_rom(rom, rom_tam, (uint32_t)pos) |
                                          (leer_rom(rom, rom_tam, (uint32_t)pos + 1u) << 8));
                if (val == -32768 && (b2[1] & 1)) {
                    pos = dir24(b1 + 0x8);
                    val = (int16_t)(uint16_t)(leer_rom(rom, rom_tam, (uint32_t)pos) |
                                              (leer_rom(rom, rom_tam, (uint32_t)pos + 1u) << 8));
                }
                if (val == -32768) {
                    soltar(k, c);
                    val = 0;
                    break;
                }
            }
            break;

        case 0x8:                           /* DPCM de 4 bits: la posición cuenta medios bytes */
            pos *= 2;
            frac *= 2;
            if (frac & 0x10000) {
                frac &= 0xFFFF;
                pos |= 1;
            }
            frac += delta;
            while (frac & ~0xFFFF) {
                frac += paso_frac;
                pos += paso_pos;
                pval = val;
                val = leer_rom(rom, rom_tam, (uint32_t)(pos >> 1));
                if (val == 0x88 && (b2[1] & 1)) {
                    pos = dir24(b1 + 0x8) * 2;
                    val = leer_rom(rom, rom_tam, (uint32_t)(pos >> 1));
                }
                if (val == 0x88) {
                    soltar(k, c);
                    val = 0;
                    break;
                }
                if (pos & 1) val >>= 4;
                else val &= 15;
                val = pval + dpcm[val];
                if (val < -32768) val = -32768;
                else if (val > 32767) val = 32767;
            }
            frac >>= 1;
            if (pos & 1) frac |= 0x8000;
            pos >>= 1;
            break;

        default:                            /* tipo desconocido: la voz se queda donde está */
            break;
        }

        l += val * lvol;
        r += val * rvol;
        const uint32_t i = (uint32_t)(rdelta + k->reverb_pos) & 0x1FFFu;
        rev_poner(k, i, rev_leer(k, i) + (int16_t)(val * rbvol));

        v->pos = (uint32_t)pos;
        v->pfrac = (uint32_t)frac;
        v->val = val;
        v->pval = pval;

        if (actualiza(k)) {
            b1[0xC] = (uint8_t)pos;
            b1[0xD] = (uint8_t)((uint32_t)pos >> 8);
            b1[0xE] = (uint8_t)((uint32_t)pos >> 16);
        }
    }

    k->reverb_pos = (k->reverb_pos + 1) & 0x1FFF;
    salida[0] = (int32_t)l;
    salida[1] = (int32_t)r;
}
