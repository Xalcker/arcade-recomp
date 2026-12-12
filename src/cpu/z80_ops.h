/*
 * Semántica compartida del Z80: la usan el intérprete (z80.c) y el código
 * generado por el recompilador (zgen.c). Todas las funciones son inline y
 * reciben los operandos ya decodificados, así que en el código generado el
 * compilador resuelve en tiempo de compilación los 'switch' con constantes.
 */
#ifndef Z80_OPS_H
#define Z80_OPS_H

#include "z80.h"

#define FS 0x80
#define FZ 0x40
#define FY 0x20
#define FH 0x10
#define FX 0x08
#define FP 0x04
#define FN 0x02
#define FC 0x01

extern uint8_t z80_szp[256];
extern uint8_t z80_sz[256];
void z80_init_tables(void);

#define Z_BC(z) ((uint16_t)((z)->b << 8 | (z)->c))
#define Z_DE(z) ((uint16_t)((z)->d << 8 | (z)->e))
#define Z_HL(z) ((uint16_t)((z)->h << 8 | (z)->l))

static inline uint16_t z_rd16(uint16_t a) { return (uint16_t)(z80_rd(a) | z80_rd((uint16_t)(a + 1)) << 8); }
static inline void z_wr16(uint16_t a, uint16_t v)
{
    z80_wr(a, (uint8_t)v);
    z80_wr((uint16_t)(a + 1), (uint8_t)(v >> 8));
}
static inline void z_push(Z80 *z, uint16_t v) { z->sp -= 2; z_wr16(z->sp, v); }
static inline uint16_t z_pop(Z80 *z) { uint16_t v = z_rd16(z->sp); z->sp += 2; return v; }

/* El registro R cuenta los ciclos M1 (7 bits bajos). */
static inline void z_inc_r(Z80 *z, int n) { z->r = (uint8_t)((z->r & 0x80) | ((z->r + n) & 0x7F)); }

/* ---- ALU de 8 bits ---- */
static inline void z_add(Z80 *z, uint8_t v, int carry)
{
    int c = carry ? (z->f & FC) : 0;
    int r = z->a + v + c;
    uint8_t f = (uint8_t)(z80_sz[r & 0xFF] | (r > 0xFF ? FC : 0) | ((z->a ^ v ^ r) & FH));
    if (((z->a ^ ~v) & (z->a ^ r)) & 0x80) f |= FP;
    z->a = (uint8_t)r;
    z->f = f;
}
static inline uint8_t z_subf(Z80 *z, uint8_t v, int carry, uint8_t *res)
{
    int c = carry ? (z->f & FC) : 0;
    int r = z->a - v - c;
    uint8_t f = (uint8_t)(z80_sz[r & 0xFF] | FN | (r < 0 ? FC : 0) | ((z->a ^ v ^ r) & FH));
    if (((z->a ^ v) & (z->a ^ r)) & 0x80) f |= FP;
    *res = (uint8_t)r;
    return f;
}
/* op: 0 ADD, 1 ADC, 2 SUB, 3 SBC, 4 AND, 5 XOR, 6 OR, 7 CP */
static inline void z_alu(Z80 *z, int op, uint8_t v)
{
    uint8_t r;
    switch (op) {
    case 0: z_add(z, v, 0); break;
    case 1: z_add(z, v, 1); break;
    case 2: z->f = z_subf(z, v, 0, &r); z->a = r; break;
    case 3: z->f = z_subf(z, v, 1, &r); z->a = r; break;
    case 4: z->a &= v; z->f = (uint8_t)(z80_szp[z->a] | FH); break;
    case 5: z->a ^= v; z->f = z80_szp[z->a]; break;
    case 6: z->a |= v; z->f = z80_szp[z->a]; break;
    default:
        z->f = z_subf(z, v, 0, &r);
        z->f = (uint8_t)((z->f & ~(FX | FY)) | (v & (FX | FY)));
        break;
    }
}
static inline uint8_t z_inc8(Z80 *z, uint8_t v)
{
    uint8_t r = (uint8_t)(v + 1);
    z->f = (uint8_t)((z->f & FC) | z80_sz[r] | ((v ^ 1 ^ r) & FH) | (v == 0x7F ? FP : 0));
    return r;
}
static inline uint8_t z_dec8(Z80 *z, uint8_t v)
{
    uint8_t r = (uint8_t)(v - 1);
    z->f = (uint8_t)((z->f & FC) | z80_sz[r] | FN | ((v ^ 1 ^ r) & FH) | (v == 0x80 ? FP : 0));
    return r;
}

/* ---- ALU de 16 bits ---- */
static inline uint16_t z_add16(Z80 *z, uint16_t a, uint16_t b)
{
    uint32_t r = (uint32_t)a + b;
    z->f = (uint8_t)((z->f & (FS | FZ | FP)) | ((r >> 16) & FC) | (((a ^ b ^ r) >> 8) & FH) | ((r >> 8) & (FX | FY)));
    return (uint16_t)r;
}
static inline uint16_t z_adc16(Z80 *z, uint16_t a, uint16_t b)
{
    uint32_t r = (uint32_t)a + b + (z->f & FC);
    uint8_t f = (uint8_t)(((r >> 16) & FC) | (((a ^ b ^ r) >> 8) & FH) | ((r >> 8) & (FX | FY | FS)));
    if (!(r & 0xFFFF)) f |= FZ;
    if (((a ^ ~b) & (a ^ r)) & 0x8000) f |= FP;
    z->f = f;
    return (uint16_t)r;
}
static inline uint16_t z_sbc16(Z80 *z, uint16_t a, uint16_t b)
{
    uint32_t r = (uint32_t)a - b - (z->f & FC);
    uint8_t f = (uint8_t)(FN | ((r >> 16) & FC) | (((a ^ b ^ r) >> 8) & FH) | ((r >> 8) & (FX | FY | FS)));
    if (!(r & 0xFFFF)) f |= FZ;
    if (((a ^ b) & (a ^ r)) & 0x8000) f |= FP;
    z->f = f;
    return (uint16_t)r;
}

/* ---- Rotaciones y bits (prefijo CB) ---- */
static inline uint8_t z_rot(Z80 *z, int op, uint8_t v)
{
    uint8_t r, c;
    switch (op) {
    case 0: c = v >> 7; r = (uint8_t)(v << 1 | c); break;              /* RLC */
    case 1: c = v & 1; r = (uint8_t)(v >> 1 | c << 7); break;          /* RRC */
    case 2: c = v >> 7; r = (uint8_t)(v << 1 | (z->f & FC)); break;    /* RL */
    case 3: c = v & 1; r = (uint8_t)(v >> 1 | (z->f & FC) << 7); break; /* RR */
    case 4: c = v >> 7; r = (uint8_t)(v << 1); break;                  /* SLA */
    case 5: c = v & 1; r = (uint8_t)((v >> 1) | (v & 0x80)); break;    /* SRA */
    case 6: c = v >> 7; r = (uint8_t)(v << 1 | 1); break;              /* SLL */
    default: c = v & 1; r = (uint8_t)(v >> 1); break;                  /* SRL */
    }
    z->f = (uint8_t)(z80_szp[r] | c);
    return r;
}
static inline void z_bit(Z80 *z, int bit, uint8_t v)
{
    uint8_t f = (uint8_t)((z->f & FC) | FH);
    if (!(v & (1 << bit))) f |= FZ | FP;
    if (bit == 7 && (v & 0x80)) f |= FS;
    f |= v & (FX | FY);
    z->f = f;
}

/* Rotaciones del acumulador (RLCA, RRCA, RLA, RRA) y misceláneas del bloque 0. */
static inline void z_misc0(Z80 *z, int y)
{
    switch (y) {
    case 0: { uint8_t c = z->a >> 7; z->a = (uint8_t)(z->a << 1 | c);
        z->f = (uint8_t)((z->f & (FS | FZ | FP)) | c | (z->a & (FX | FY))); break; }
    case 1: { uint8_t c = z->a & 1; z->a = (uint8_t)(z->a >> 1 | c << 7);
        z->f = (uint8_t)((z->f & (FS | FZ | FP)) | c | (z->a & (FX | FY))); break; }
    case 2: { uint8_t c = z->a >> 7; z->a = (uint8_t)(z->a << 1 | (z->f & FC));
        z->f = (uint8_t)((z->f & (FS | FZ | FP)) | c | (z->a & (FX | FY))); break; }
    case 3: { uint8_t c = z->a & 1; z->a = (uint8_t)(z->a >> 1 | (z->f & FC) << 7);
        z->f = (uint8_t)((z->f & (FS | FZ | FP)) | c | (z->a & (FX | FY))); break; }
    case 4: { /* DAA */
        uint8_t a = z->a, corr = 0, c = z->f & FC;
        if ((z->f & FH) || (a & 0x0F) > 9) corr |= 0x06;
        if (c || a > 0x99) { corr |= 0x60; c = FC; }
        uint8_t r = (z->f & FN) ? (uint8_t)(a - corr) : (uint8_t)(a + corr);
        uint8_t h = (uint8_t)((a ^ r) & FH);
        z->a = r;
        z->f = (uint8_t)(z80_szp[r] | (z->f & FN) | c | h);
        break;
    }
    case 5: z->a = (uint8_t)~z->a; z->f = (uint8_t)((z->f & (FS | FZ | FP | FC)) | FH | FN | (z->a & (FX | FY))); break;
    case 6: z->f = (uint8_t)((z->f & (FS | FZ | FP)) | FC | (z->a & (FX | FY))); break;
    default: z->f = (uint8_t)(((z->f & (FS | FZ | FP)) | ((z->f & FC) ? FH : FC)) | (z->a & (FX | FY))); break;
    }
}

static inline int z_cond(const Z80 *z, int y)
{
    switch (y) {
    case 0: return !(z->f & FZ);
    case 1: return (z->f & FZ) != 0;
    case 2: return !(z->f & FC);
    case 3: return (z->f & FC) != 0;
    case 4: return !(z->f & FP);
    case 5: return (z->f & FP) != 0;
    case 6: return !(z->f & FS);
    default: return (z->f & FS) != 0;
    }
}

/* ---- Intercambios ---- */
static inline void z_ex_af(Z80 *z)
{
    uint8_t t;
    t = z->a; z->a = z->a2; z->a2 = t;
    t = z->f; z->f = z->f2; z->f2 = t;
}
static inline void z_exx(Z80 *z)
{
    uint8_t t;
    t = z->b; z->b = z->b2; z->b2 = t; t = z->c; z->c = z->c2; z->c2 = t;
    t = z->d; z->d = z->d2; z->d2 = t; t = z->e; z->e = z->e2; z->e2 = t;
    t = z->h; z->h = z->h2; z->h2 = t; t = z->l; z->l = z->l2; z->l2 = t;
}
static inline void z_ex_de_hl(Z80 *z)
{
    uint8_t t;
    t = z->d; z->d = z->h; z->h = t;
    t = z->e; z->e = z->l; z->l = t;
}

/* ---- Prefijo ED ---- */
static inline void z_neg(Z80 *z)
{
    uint8_t r, v = z->a;
    z->a = 0;
    z->f = z_subf(z, v, 0, &r);
    z->a = r;
}
static inline void z_ld_a_ir(Z80 *z, uint8_t v)
{
    z->a = v;
    z->f = (uint8_t)((z->f & FC) | z80_sz[z->a] | (z->iff2 ? FP : 0));
}
static inline void z_rrd(Z80 *z)
{
    uint8_t m = z80_rd(Z_HL(z));
    z80_wr(Z_HL(z), (uint8_t)((z->a << 4) | (m >> 4)));
    z->a = (uint8_t)((z->a & 0xF0) | (m & 0x0F));
    z->f = (uint8_t)((z->f & FC) | z80_szp[z->a]);
}
static inline void z_rld(Z80 *z)
{
    uint8_t m = z80_rd(Z_HL(z));
    z80_wr(Z_HL(z), (uint8_t)((m << 4) | (z->a & 0x0F)));
    z->a = (uint8_t)((z->a & 0xF0) | (m >> 4));
    z->f = (uint8_t)((z->f & FC) | z80_szp[z->a]);
}
static inline uint8_t z_in_c(Z80 *z)
{
    uint8_t v = z80_in(Z_BC(z));
    z->f = (uint8_t)((z->f & FC) | z80_szp[v]);
    return v;
}

/* Instrucciones de bloque. kind: 0 LDx, 1 CPx, 2 INx, 3 OUTx; inc: +1/-1.
 * Devuelve 1 si la versión repetitiva (LDIR, etc.) debe repetirse. */
static inline int z_block(Z80 *z, int kind, int inc)
{
    switch (kind) {
    case 0: {
        uint8_t v = z80_rd(Z_HL(z));
        z80_wr(Z_DE(z), v);
        uint16_t hl = (uint16_t)(Z_HL(z) + inc), de = (uint16_t)(Z_DE(z) + inc), bc = (uint16_t)(Z_BC(z) - 1);
        z->h = (uint8_t)(hl >> 8); z->l = (uint8_t)hl;
        z->d = (uint8_t)(de >> 8); z->e = (uint8_t)de;
        z->b = (uint8_t)(bc >> 8); z->c = (uint8_t)bc;
        uint8_t n = (uint8_t)(v + z->a);
        z->f = (uint8_t)((z->f & (FS | FZ | FC)) | (bc ? FP : 0) | (n & FX) | ((n << 4) & FY));
        return bc != 0;
    }
    case 1: {
        uint8_t v = z80_rd(Z_HL(z)), r = (uint8_t)(z->a - v);
        uint16_t hl = (uint16_t)(Z_HL(z) + inc), bc = (uint16_t)(Z_BC(z) - 1);
        z->h = (uint8_t)(hl >> 8); z->l = (uint8_t)hl;
        z->b = (uint8_t)(bc >> 8); z->c = (uint8_t)bc;
        uint8_t f = (uint8_t)((z->f & FC) | FN | (z80_sz[r] & ~(FX | FY)) | ((z->a ^ v ^ r) & FH) | (bc ? FP : 0));
        uint8_t n = (uint8_t)(r - ((f & FH) ? 1 : 0));
        f |= (uint8_t)((n & FX) | ((n << 4) & FY));
        z->f = f;
        return bc != 0 && r != 0;
    }
    case 2: {
        uint8_t v = z80_in(Z_BC(z));
        z80_wr(Z_HL(z), v);
        uint16_t hl = (uint16_t)(Z_HL(z) + inc);
        z->h = (uint8_t)(hl >> 8); z->l = (uint8_t)hl;
        z->b--;
        z->f = (uint8_t)(z80_sz[z->b] | FN);
        return z->b != 0;
    }
    default: {
        uint8_t v = z80_rd(Z_HL(z));
        z->b--;
        z80_out(Z_BC(z), v);
        uint16_t hl = (uint16_t)(Z_HL(z) + inc);
        z->h = (uint8_t)(hl >> 8); z->l = (uint8_t)hl;
        z->f = (uint8_t)(z80_sz[z->b] | FN);
        return z->b != 0;
    }
    }
}

#endif
