/*
 * Yamaha YM2151 (OPM) — implementación propia y compacta.
 * Tablas de seno logarítmico y exponencial generadas al iniciar.
 * Una muestra = un ciclo del motor (reloj / 64).
 */
#include "ym2151.h"
#include <math.h>
#include <string.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

YM2151 g_ym2151;

static uint16_t logsin_tab[256];
static uint16_t exp_tab[256];
static uint32_t step_tab[8 * 768 + 1024]; /* incremento base por índice de nota (1/64 semitono) */

/* Desafinación DT1 (por código de tecla de 5 bits) */
static const uint8_t dt1_tab[32][4] = {
    { 0, 0, 1, 2 }, { 0, 0, 1, 2 }, { 0, 0, 1, 2 }, { 0, 0, 1, 2 },
    { 0, 1, 2, 2 }, { 0, 1, 2, 3 }, { 0, 1, 2, 3 }, { 0, 1, 2, 3 },
    { 0, 1, 2, 4 }, { 0, 1, 3, 4 }, { 0, 1, 3, 4 }, { 0, 1, 3, 5 },
    { 0, 2, 4, 5 }, { 0, 2, 4, 6 }, { 0, 2, 4, 6 }, { 0, 2, 5, 7 },
    { 0, 2, 5, 8 }, { 0, 3, 6, 8 }, { 0, 3, 6, 9 }, { 0, 3, 7, 10 },
    { 0, 4, 8, 11 }, { 0, 4, 8, 12 }, { 0, 4, 9, 13 }, { 0, 5, 10, 14 },
    { 0, 5, 11, 16 }, { 0, 6, 12, 17 }, { 0, 6, 13, 19 }, { 0, 7, 14, 20 },
    { 0, 8, 16, 22 }, { 0, 8, 16, 22 }, { 0, 8, 16, 22 }, { 0, 8, 16, 22 },
};
static const int dt2_tab[4] = { 0, 384, 500, 608 };

static const uint8_t eg_inc[19][8] = {
    { 0, 1, 0, 1, 0, 1, 0, 1 }, { 0, 1, 0, 1, 1, 1, 0, 1 },
    { 0, 1, 1, 1, 0, 1, 1, 1 }, { 0, 1, 1, 1, 1, 1, 1, 1 },
    { 1, 1, 1, 1, 1, 1, 1, 1 }, { 1, 1, 1, 2, 1, 1, 1, 2 },
    { 1, 2, 1, 2, 1, 2, 1, 2 }, { 1, 2, 2, 2, 1, 2, 2, 2 },
    { 2, 2, 2, 2, 2, 2, 2, 2 }, { 2, 2, 2, 4, 2, 2, 2, 4 },
    { 2, 4, 2, 4, 2, 4, 2, 4 }, { 2, 4, 4, 4, 2, 4, 4, 4 },
    { 4, 4, 4, 4, 4, 4, 4, 4 }, { 4, 4, 4, 8, 4, 4, 4, 8 },
    { 4, 8, 4, 8, 4, 8, 4, 8 }, { 4, 8, 8, 8, 4, 8, 8, 8 },
    { 8, 8, 8, 8, 8, 8, 8, 8 }, { 8, 8, 8, 8, 8, 8, 8, 8 },
    { 0, 0, 0, 0, 0, 0, 0, 0 },
};

/* registro de operador: slot (0..3 en el registro) -> operador interno */
static const int slot_to_op[4] = { 0, 2, 1, 3 };

void ym2151_init(double clock)
{
    YM2151 *y = &g_ym2151;
    memset(y, 0, sizeof(*y));
    y->rate = clock / 64.0;
    y->noise_lfsr = 1;
    for (int i = 0; i < 256; i++) {
        double s = sin(((double)i + 0.5) * M_PI / 2.0 / 256.0);
        logsin_tab[i] = (uint16_t)lround(-log2(s) * 256.0);
        exp_tab[i] = (uint16_t)lround(8191.0 * pow(2.0, -(double)i / 256.0));
    }
    /* índice de nota n: octava*768 + semitono*64 + fracción; A4 (oct 4, semitono 8) = 440 Hz */
    for (int n = 0; n < (int)(sizeof(step_tab) / sizeof(step_tab[0])); n++) {
        double semis = (double)n / 64.0 - (4 * 12 + 8);
        double f = 440.0 * pow(2.0, semis / 12.0) * (clock / 3579545.0);
        step_tab[n] = (uint32_t)lround(f * 1048576.0 / y->rate);
    }
    for (int c = 0; c < 8; c++)
        for (int o = 0; o < 4; o++) {
            y->ch[c].op[o].env = 1023;
            y->ch[c].op[o].state = 3;
        }
}

static int op_reg(const YM2151 *y, int base, int ch, int op)
{
    static const int op_to_slot[4] = { 0, 2, 1, 3 };
    return y->regs[base + ch + op_to_slot[op] * 8];
}

static void key_event(YM2151 *y, int ch, int mask)
{
    for (int o = 0; o < 4; o++) {
        OpmOp *op = &y->ch[ch].op[o];
        int on = (mask >> o) & 1;
        if (on && !op->keyon) {
            op->state = 0;
            op->phase = 0;
            int ar = op_reg(y, 0x80, ch, o) & 0x1F;
            int ks = op_reg(y, 0x80, ch, o) >> 6;
            int kc = (y->regs[0x28 + ch] >> 2) & 0x1F;
            int rate = ar ? 2 * ar + (kc >> (3 - ks)) : 0;
            if (rate >= 62)
                op->env = 0;
        } else if (!on && op->keyon) {
            op->state = 3;
        }
        op->keyon = on;
    }
}

void ym2151_write(int port, uint8_t v)
{
    YM2151 *y = &g_ym2151;
    if (!(port & 1)) {
        y->addr = v;
        return;
    }
    y->regs[y->addr] = v;
    switch (y->addr) {
    case 0x08:
        key_event(y, v & 7, (v >> 3) & 15);
        break;
    case 0x14:
        if (v & 0x10) y->status &= (uint8_t)~1;
        if (v & 0x20) y->status &= (uint8_t)~2;
        if ((v & 1) && y->timer_a <= 0)
            y->timer_a = 1024 - ((y->regs[0x10] << 2) | (y->regs[0x11] & 3));
        if (!(v & 1))
            y->timer_a = 0;
        if ((v & 2) && y->timer_b <= 0)
            y->timer_b = (256 - y->regs[0x12]) * 16;
        if (!(v & 2))
            y->timer_b = 0;
        break;
    case 0x19:
        if (v & 0x80) y->pmd = v & 0x7F;
        else y->amd = v & 0x7F;
        break;
    default:
        break;
    }
}

uint8_t ym2151_read(void)
{
    return g_ym2151.status;
}

static inline int32_t op_calc(uint32_t phase, int32_t mod, int32_t att)
{
    uint32_t p = ((phase >> 10) + (uint32_t)mod) & 0x3FF;
    uint32_t idx = (p & 0x100) ? (~p & 0xFF) : (p & 0xFF);
    uint32_t total = logsin_tab[idx] + ((uint32_t)att << 2);
    int32_t v = (total >> 8) >= 16 ? 0 : (int32_t)(exp_tab[total & 0xFF] >> (total >> 8));
    return (p & 0x200) ? -v : v;
}

static void timers_tick(YM2151 *y)
{
    uint8_t ctl = y->regs[0x14];
    if (y->timer_a > 0 && --y->timer_a == 0) {
        if (ctl & 4) y->status |= 1;
        y->timer_a = 1024 - ((y->regs[0x10] << 2) | (y->regs[0x11] & 3));
        if (ctl & 0x80) {
            for (int c = 0; c < 8; c++) {
                key_event(y, c, 15);
                key_event(y, c, 0);
            }
        }
    }
    if (y->timer_b > 0 && --y->timer_b == 0) {
        if (ctl & 8) y->status |= 2;
        y->timer_b = (256 - y->regs[0x12]) * 16;
    }
}

static void eg_tick(YM2151 *y)
{
    y->eg_counter++;
    for (int c = 0; c < 8; c++) {
        int kc = (y->regs[0x28 + c] >> 2) & 0x1F;
        for (int o = 0; o < 4; o++) {
            OpmOp *op = &y->ch[c].op[o];
            int r80 = op_reg(y, 0x80, c, o), rA0 = op_reg(y, 0xA0, c, o);
            int rC0 = op_reg(y, 0xC0, c, o), rE0 = op_reg(y, 0xE0, c, o);
            int ks = r80 >> 6;
            int base;
            int d1l = rE0 >> 4;
            int sl = (d1l == 15 ? 31 : d1l) * 32;
            if (op->state == 0 && op->env == 0)
                op->state = 1;
            if (op->state == 1 && op->env >= sl)
                op->state = 2;
            switch (op->state) {
            case 0: base = 2 * (r80 & 0x1F); break;
            case 1: base = 2 * (rA0 & 0x1F); break;
            case 2: base = 2 * (rC0 & 0x1F); break;
            default: base = 4 * (rE0 & 0x0F) + 2; break;
            }
            int rate = base ? base + (kc >> (3 - ks)) : 0;
            if (rate > 63) rate = 63;
            if (rate < 2)
                continue;
            int shift = rate >> 2;
            uint32_t x = y->eg_counter << shift;
            int inc;
            if (shift <= 11) {
                if (x & 0x7FF)
                    continue;
                inc = eg_inc[rate < 48 ? (rate & 3) : (4 + (rate - 48))][(x >> 11) & 7];
            } else {
                inc = eg_inc[4 + (rate - 48)][y->eg_counter & 7];
            }
            if (op->state == 0) {
                if (rate < 62)
                    op->env += (~op->env * inc) >> 4;
                if (op->env < 0)
                    op->env = 0;
            } else {
                op->env += inc;
                if (op->env > 1023)
                    op->env = 1023;
            }
        }
    }
}

void ym2151_sample(int32_t *outl, int32_t *outr)
{
    YM2151 *y = &g_ym2151;
    int32_t suml = 0, sumr = 0;

    timers_tick(y);
    if (++y->eg_sub >= 3) {
        y->eg_sub = 0;
        eg_tick(y);
    }

    /* LFO */
    uint8_t lrate = y->regs[0x18];
    y->lfo_counter += (uint32_t)(0x10 | (lrate & 15)) << (lrate >> 4);
    int li = (int)((y->lfo_counter >> 22) & 0xFF);
    int am, pm;
    switch (y->regs[0x1B] & 3) {
    case 0: am = li ^ 0xFF; pm = (int8_t)li; break;
    case 1: am = (li & 0x80) ? 0 : 255; pm = (int8_t)(am ^ 0x80); break;
    case 2: am = (li & 0x80) ? ((li << 1) & 0xFF) : (((li ^ 0xFF) << 1) & 0xFF);
        pm = (li & 0x40) ? (int8_t)am : (int8_t)~am; break;
    default: am = (int)((y->noise_lfsr >> 9) & 0xFF); pm = (int8_t)am; break;
    }
    int am_out = (am * y->amd) >> 7;
    int pm_out = (pm * y->pmd) >> 7;

    /* ruido */
    if (y->noise_counter++ >= (uint32_t)((y->regs[0x0F] & 0x1F) ^ 0x1F)) {
        y->noise_counter = 0;
        uint32_t b = ((y->noise_lfsr >> 16) ^ (y->noise_lfsr >> 13) ^ 1) & 1;
        y->noise_lfsr = ((y->noise_lfsr << 1) | b) & 0x1FFFF;
        y->noise_out = (int)(y->noise_lfsr & 1);
    }

    for (int c = 0; c < 8; c++) {
        OpmCh *ch = &y->ch[c];
        uint8_t r20 = y->regs[0x20 + c];
        int alg = r20 & 7, fbl = (r20 >> 3) & 7;
        int kc = y->regs[0x28 + c] & 0x7F;
        int kf = y->regs[0x30 + c] >> 2;
        int pms = (y->regs[0x38 + c] >> 4) & 7, ams = y->regs[0x38 + c] & 3;
        int oct = (kc >> 4) & 7, note = kc & 15;
        int semi = note - (note >> 2);
        int kcode5 = (kc >> 2) & 0x1F;
        int pmdelta = 0;
        if (pms) {
            static const int sh[8] = { 0, 5, 4, 3, 2, 1, -1, -2 };
            pmdelta = sh[pms] > 0 ? (pm_out >> sh[pms]) : (pm_out << -sh[pms]);
        }
        int32_t att[4];
        uint32_t inc[4];
        for (int o = 0; o < 4; o++) {
            OpmOp *op = &ch->op[o];
            int r40 = op_reg(y, 0x40, c, o), rC0 = op_reg(y, 0xC0, c, o);
            int mul = r40 & 15, dt1 = (r40 >> 4) & 7, dt2 = rC0 >> 6;
            int n = oct * 768 + semi * 64 + kf + dt2_tab[dt2] + pmdelta;
            if (n < 0) n = 0;
            if (n >= (int)(sizeof(step_tab) / sizeof(step_tab[0]))) n = (int)(sizeof(step_tab) / sizeof(step_tab[0])) - 1;
            int32_t base = (int32_t)step_tab[n];
            int d = dt1_tab[kcode5][dt1 & 3] * 8;
            base += (dt1 & 4) ? -d : d;
            if (base < 0) base = 0;
            inc[o] = mul ? (uint32_t)base * (uint32_t)mul : (uint32_t)base / 2;
            int tl = op_reg(y, 0x60, c, o) & 0x7F;
            int32_t a = op->env + tl * 8;
            if ((op_reg(y, 0xA0, c, o) & 0x80) && ams)
                a += am_out << (ams - 1);
            if (a > 1023) a = 1023;
            att[o] = op->env > 0x380 ? 1023 : a;
        }
        /* operadores */
        int32_t o1, o2, o3, o4;
        int32_t fbmod = fbl ? (ch->fb[0] + ch->fb[1]) >> (10 - fbl) : 0;
        o1 = op_calc(ch->op[0].phase, fbmod, att[0]);
        ch->fb[1] = ch->fb[0];
        ch->fb[0] = o1;
        switch (alg) {
        case 0: o2 = op_calc(ch->op[1].phase, o1 >> 1, att[1]);
                o3 = op_calc(ch->op[2].phase, o2 >> 1, att[2]);
                o4 = op_calc(ch->op[3].phase, o3 >> 1, att[3]); break;
        case 1: o2 = op_calc(ch->op[1].phase, 0, att[1]);
                o3 = op_calc(ch->op[2].phase, (o1 + o2) >> 1, att[2]);
                o4 = op_calc(ch->op[3].phase, o3 >> 1, att[3]); break;
        case 2: o2 = op_calc(ch->op[1].phase, 0, att[1]);
                o3 = op_calc(ch->op[2].phase, o2 >> 1, att[2]);
                o4 = op_calc(ch->op[3].phase, (o1 + o3) >> 1, att[3]); break;
        case 3: o2 = op_calc(ch->op[1].phase, o1 >> 1, att[1]);
                o3 = op_calc(ch->op[2].phase, 0, att[2]);
                o4 = op_calc(ch->op[3].phase, (o2 + o3) >> 1, att[3]); break;
        case 4: o2 = op_calc(ch->op[1].phase, o1 >> 1, att[1]);
                o3 = op_calc(ch->op[2].phase, 0, att[2]);
                o4 = op_calc(ch->op[3].phase, o3 >> 1, att[3]); break;
        case 5: o2 = op_calc(ch->op[1].phase, o1 >> 1, att[1]);
                o3 = op_calc(ch->op[2].phase, o1 >> 1, att[2]);
                o4 = op_calc(ch->op[3].phase, o1 >> 1, att[3]); break;
        case 6: o2 = op_calc(ch->op[1].phase, o1 >> 1, att[1]);
                o3 = op_calc(ch->op[2].phase, 0, att[2]);
                o4 = op_calc(ch->op[3].phase, 0, att[3]); break;
        default: o2 = op_calc(ch->op[1].phase, 0, att[1]);
                o3 = op_calc(ch->op[2].phase, 0, att[2]);
                o4 = op_calc(ch->op[3].phase, 0, att[3]); break;
        }
        if (c == 7 && (y->regs[0x0F] & 0x80)) {
            int32_t v = ((att[3] ^ 0x3FF) << 1);
            o4 = y->noise_out ? v : -v;
        }
        int32_t out;
        switch (alg) {
        case 4: out = o2 + o4; break;
        case 5: out = o2 + o3 + o4; break;
        case 6: out = o2 + o3 + o4; break;
        case 7: out = o1 + o2 + o3 + o4; break;
        default: out = o4; break;
        }
        if (out > 32767) out = 32767;
        if (out < -32768) out = -32768;
        if (r20 & 0x40) suml += out;
        if (r20 & 0x80) sumr += out;
        for (int o = 0; o < 4; o++)
            ch->op[o].phase += inc[o];
    }
    if (suml > 32767) suml = 32767;
    if (suml < -32768) suml = -32768;
    if (sumr > 32767) sumr = 32767;
    if (sumr < -32768) sumr = -32768;
    *outl = suml;
    *outr = sumr;
}
