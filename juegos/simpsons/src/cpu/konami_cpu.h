/*
 * Konami 053248 — estado de la CPU y semántica de las instrucciones.
 *
 * Todas las funciones son 'static inline' para que el código recompilado y
 * el intérprete generado compartan exactamente la misma semántica.
 */
#ifndef KONAMI_CPU_H
#define KONAMI_CPU_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define CC_E 0x80
#define CC_F 0x40
#define CC_H 0x20
#define CC_I 0x10
#define CC_N 0x08
#define CC_Z 0x04
#define CC_V 0x02
#define CC_C 0x01

typedef struct KCpu {
    uint8_t a, b, dp, cc;
    uint16_t x, y, u, s, pc;
    uint8_t lds;          /* ya se ejecutó LDS/LEAS (habilita NMI) */
    uint8_t irq_line;     /* nivel de la línea IRQ */
    uint8_t firq_line;    /* nivel de la línea FIRQ */
    uint8_t nmi_pending;
    int32_t cycles;       /* ciclos restantes en la porción actual */
    uint64_t insns;       /* instrucciones ejecutadas (validación) */
    uint64_t total_cycles;
} KCpu;

/* Bus de memoria: lo implementa la máquina (src/machine). */
uint8_t k_rd(uint16_t addr);
void k_wr(uint16_t addr, uint8_t v);
uint8_t k_peek(uint16_t addr);     /* lectura sin efectos secundarios */
void k_setlines_cb(uint8_t v);     /* instrucción SETLN */
void k_irq_taken(void);            /* se acaba de atender una IRQ (volcado por cuadro, simpsons.c) */

#define RD8(a) k_rd((uint16_t)(a))
#define WR8(a, v) k_wr((uint16_t)(a), (uint8_t)(v))
static inline uint16_t RD16(uint16_t a)
{
    uint16_t hi = k_rd(a);
    return (uint16_t)(hi << 8 | k_rd((uint16_t)(a + 1)));
}
static inline void WR16(uint16_t a, uint16_t v)
{
    k_wr(a, (uint8_t)(v >> 8));
    k_wr((uint16_t)(a + 1), (uint8_t)v);
}

#define K_D(c) ((uint16_t)((c)->a << 8 | (c)->b))
static inline void k_setd(KCpu *c, uint16_t v)
{
    c->a = (uint8_t)(v >> 8);
    c->b = (uint8_t)v;
}

#define K_LT(c) ((((c)->cc & CC_N) ? 1 : 0) != (((c)->cc & CC_V) ? 1 : 0))
#define K_LE(c) (K_LT(c) || ((c)->cc & CC_Z))

/* Equivalente a set_flags() de MAME para 8 y 16 bits. */
static inline uint32_t k_f8(KCpu *c, uint8_t mask, uint32_t a, uint32_t b, uint32_t r)
{
    uint8_t cc = (uint8_t)(c->cc & ~mask);
    if ((mask & CC_H) && ((a ^ b ^ r) & 0x10)) cc |= CC_H;
    if ((mask & CC_N) && (r & 0x80)) cc |= CC_N;
    if ((mask & CC_Z) && !(r & 0xFF)) cc |= CC_Z;
    if ((mask & CC_V) && ((a ^ b ^ r ^ (r >> 1)) & 0x80)) cc |= CC_V;
    if ((mask & CC_C) && (r & 0x100)) cc |= CC_C;
    c->cc = cc;
    return r & 0xFF;
}

static inline uint32_t k_f16(KCpu *c, uint8_t mask, uint32_t a, uint32_t b, uint32_t r)
{
    uint8_t cc = (uint8_t)(c->cc & ~mask);
    if ((mask & CC_N) && (r & 0x8000)) cc |= CC_N;
    if ((mask & CC_Z) && !(r & 0xFFFF)) cc |= CC_Z;
    if ((mask & CC_V) && ((a ^ b ^ r ^ (r >> 1)) & 0x8000)) cc |= CC_V;
    if ((mask & CC_C) && (r & 0x10000)) cc |= CC_C;
    c->cc = cc;
    return r & 0xFFFF;
}

static inline void k_setz16(KCpu *c, uint16_t v)
{
    c->cc = (uint8_t)((c->cc & ~CC_Z) | (v ? 0 : CC_Z));
}

/* ---- 8 bits ---- */
static inline uint8_t k_ld8(KCpu *c, uint8_t v) { return (uint8_t)k_f8(c, CC_N | CC_Z | CC_V, 0, v, v); }
static inline uint8_t k_add8(KCpu *c, uint8_t a, uint8_t b, int carry)
{
    return (uint8_t)k_f8(c, CC_H | CC_N | CC_Z | CC_V | CC_C, a, b, (uint32_t)a + b + (carry ? 1 : 0));
}
static inline uint8_t k_sub8(KCpu *c, uint8_t a, uint8_t b, int borrow)
{
    return (uint8_t)k_f8(c, CC_N | CC_Z | CC_V | CC_C, a, b, (uint32_t)a - b - (borrow ? 1 : 0));
}
static inline uint8_t k_clr8(KCpu *c)
{
    c->cc = (uint8_t)((c->cc & ~(CC_N | CC_V | CC_C)) | CC_Z);
    return 0;
}
static inline uint8_t k_com8(KCpu *c, uint8_t v)
{
    uint8_t r = (uint8_t)~v;
    k_f8(c, CC_N | CC_Z | CC_V, 0, r, r);
    c->cc |= CC_C;
    return r;
}
static inline uint8_t k_inc8(KCpu *c, uint8_t v) { return (uint8_t)k_f8(c, CC_N | CC_Z | CC_V, v, 1, (uint32_t)v + 1); }
static inline uint8_t k_dec8(KCpu *c, uint8_t v) { return (uint8_t)k_f8(c, CC_N | CC_Z | CC_V, v, 1, (uint32_t)v - 1); }
static inline uint8_t k_lsr8(KCpu *c, uint8_t v)
{
    c->cc = (uint8_t)((c->cc & ~CC_C) | (v & 1));
    return (uint8_t)k_f8(c, CC_N | CC_Z, 0, (uint32_t)(v >> 1), (uint32_t)(v >> 1));
}
static inline uint8_t k_ror8(KCpu *c, uint8_t v)
{
    uint8_t r = (uint8_t)((v >> 1) | ((c->cc & CC_C) ? 0x80 : 0));
    c->cc = (uint8_t)((c->cc & ~CC_C) | (v & 1));
    return (uint8_t)k_f8(c, CC_N | CC_Z, 0, r, r);
}
static inline uint8_t k_asr8(KCpu *c, uint8_t v)
{
    uint8_t r = (uint8_t)((v & 0x80) | (v >> 1));
    c->cc = (uint8_t)((c->cc & ~CC_C) | (v & 1));
    return (uint8_t)k_f8(c, CC_N | CC_Z, 0, r, r);
}
static inline uint8_t k_asl8(KCpu *c, uint8_t v)
{
    return (uint8_t)k_f8(c, CC_N | CC_Z | CC_V | CC_C, v, v, (uint32_t)v << 1);
}
static inline uint8_t k_rol8(KCpu *c, uint8_t v)
{
    uint32_t r = ((uint32_t)v << 1) | ((c->cc & CC_C) ? 1 : 0);
    c->cc = (uint8_t)((c->cc & ~CC_C) | ((v & 0x80) ? CC_C : 0));
    return (uint8_t)k_f8(c, CC_N | CC_Z | CC_V, v, v, r);
}
static inline uint8_t k_abs8(KCpu *c, uint8_t v)
{
    uint8_t r = (v & 0x80) ? (uint8_t)(0 - v) : v;
    uint8_t cc = (uint8_t)(c->cc & ~(CC_N | CC_Z | CC_V | CC_C));
    if (r & 0x80) cc |= CC_N;
    if (!r) cc |= CC_Z;
    if (v == 0x80) cc |= CC_V;
    if (v & 0x80) cc |= CC_C;
    c->cc = cc;
    return r;
}

/* ---- 16 bits ---- */
static inline uint16_t k_ld16(KCpu *c, uint16_t v) { return (uint16_t)k_f16(c, CC_N | CC_Z | CC_V, 0, v, v); }
static inline uint16_t k_ld16nz(KCpu *c, uint16_t v) { return (uint16_t)k_f16(c, CC_N | CC_Z, 0, v, v); }
static inline uint16_t k_add16(KCpu *c, uint16_t a, uint16_t b)
{
    return (uint16_t)k_f16(c, CC_N | CC_Z | CC_V | CC_C, a, b, (uint32_t)a + b);
}
static inline uint16_t k_sub16(KCpu *c, uint16_t a, uint16_t b)
{
    return (uint16_t)k_f16(c, CC_N | CC_Z | CC_V | CC_C, a, b, (uint32_t)a - b);
}
static inline uint16_t k_clr16(KCpu *c)
{
    c->cc = (uint8_t)((c->cc & ~(CC_N | CC_V | CC_C)) | CC_Z);
    return 0;
}
static inline uint16_t k_inc16(KCpu *c, uint16_t v) { return (uint16_t)k_f16(c, CC_N | CC_Z | CC_V | CC_C, v, 1, (uint32_t)v + 1); }
static inline uint16_t k_dec16(KCpu *c, uint16_t v) { return (uint16_t)k_f16(c, CC_N | CC_Z | CC_V | CC_C, v, 1, (uint32_t)v - 1); }
static inline uint16_t k_dec16nzv(KCpu *c, uint16_t v) { return (uint16_t)k_f16(c, CC_N | CC_Z | CC_V, v, 1, (uint32_t)v - 1); }
static inline uint16_t k_abs16(KCpu *c, uint16_t v)
{
    uint16_t r = (v & 0x8000) ? (uint16_t)(0 - v) : v;
    uint8_t cc = (uint8_t)(c->cc & ~(CC_N | CC_Z | CC_V | CC_C));
    if (r & 0x8000) cc |= CC_N;
    if (!r) cc |= CC_Z;
    if (v == 0x8000) cc |= CC_V;
    if (v & 0x8000) cc |= CC_C;
    c->cc = cc;
    return r;
}

/* Desplazamientos de 16 bits: la cuenta se toma módulo 16; con cuenta 0 no
 * cambian ni el valor ni las banderas. */
static inline uint16_t k_lsr16n(KCpu *c, uint16_t v, unsigned n)
{
    n &= 15;
    while (n--) {
        c->cc = (uint8_t)((c->cc & ~CC_C) | (v & 1));
        v = (uint16_t)(v >> 1);
        k_f16(c, CC_N | CC_Z, 0, v, v);
    }
    return v;
}
static inline uint16_t k_ror16n(KCpu *c, uint16_t v, unsigned n)
{
    n &= 15;
    while (n--) {
        uint16_t r = (uint16_t)((v >> 1) | ((c->cc & CC_C) ? 0x8000 : 0));
        c->cc = (uint8_t)((c->cc & ~CC_C) | (v & 1));
        v = r;
        k_f16(c, CC_N | CC_Z, 0, v, v);
    }
    return v;
}
static inline uint16_t k_asr16n(KCpu *c, uint16_t v, unsigned n)
{
    n &= 15;
    while (n--) {
        c->cc = (uint8_t)((c->cc & ~CC_C) | (v & 1));
        v = (uint16_t)((v & 0x8000) | (v >> 1));
        k_f16(c, CC_N | CC_Z, 0, v, v);
    }
    return v;
}
static inline uint16_t k_asl16n(KCpu *c, uint16_t v, unsigned n)
{
    n &= 15;
    while (n--)
        v = (uint16_t)k_f16(c, CC_N | CC_Z | CC_V | CC_C, v, v, (uint32_t)v << 1);
    return v;
}
static inline uint16_t k_rol16n(KCpu *c, uint16_t v, unsigned n)
{
    n &= 15;
    while (n--) {
        uint16_t r = (uint16_t)((v << 1) | ((c->cc & CC_C) ? 1 : 0));
        c->cc = (uint8_t)((c->cc & ~CC_C) | ((v & 0x8000) ? CC_C : 0));
        v = r;
        k_f16(c, CC_N | CC_Z | CC_V, 0, v, v);
    }
    return v;
}

/* ---- varias ---- */
static inline void k_daa(KCpu *c)
{
    uint8_t msn = c->a & 0xF0, lsn = c->a & 0x0F;
    uint16_t cf = 0, t;
    if (lsn > 9 || (c->cc & CC_H)) cf |= 0x06;
    if (msn > 0x80 && lsn > 9) cf |= 0x60;
    if (msn > 0x90 || (c->cc & CC_C)) cf |= 0x60;
    t = (uint16_t)(cf + c->a);
    c->cc = (uint8_t)(c->cc & ~CC_V);
    if (t & 0x100) c->cc |= CC_C;
    c->a = (uint8_t)k_f8(c, CC_N | CC_Z, 0, t & 0xFF, t & 0xFF);
}

static inline void k_mul(KCpu *c)
{
    uint16_t r = (uint16_t)(c->a * c->b);
    k_setd(c, r);
    c->cc = (uint8_t)(c->cc & ~(CC_Z | CC_C));
    if (!r) c->cc |= CC_Z;
    if (r & 0x80) c->cc |= CC_C;
}

static inline void k_lmul(KCpu *c)
{
    uint32_t r = (uint32_t)c->x * c->y;
    c->x = (uint16_t)(r >> 16);
    c->y = (uint16_t)r;
    c->cc = (uint8_t)(c->cc & ~(CC_Z | CC_C));
    if (!r) c->cc |= CC_Z;
    if (r & 0x8000) c->cc |= CC_C;
}

static inline void k_divx(KCpu *c)
{
    uint16_t q;
    uint8_t rem;
    if (c->b) {
        q = (uint16_t)(c->x / c->b);
        rem = (uint8_t)(c->x % c->b);
    } else {
        q = 0;
        rem = 0;
    }
    c->x = q;
    c->b = rem;
    c->cc = (uint8_t)(c->cc & ~(CC_Z | CC_C));
    if (!q) c->cc |= CC_Z;
    if (q & 0x80) c->cc |= CC_C;
}

static inline void k_bmove(KCpu *c)
{
    while (c->u) {
        WR8(c->x, RD8(c->y));
        c->x++;
        c->y++;
        c->u--;
        c->cycles -= 2;
    }
}

static inline void k_move(KCpu *c)
{
    WR8(c->x, RD8(c->y));
    c->x++;
    c->y++;
    c->u--;
}

static inline void k_bset(KCpu *c)
{
    while (c->u) {
        WR8(c->x, c->a);
        c->x++;
        c->u--;
        c->cycles -= 2;
    }
}

static inline void k_bsetw(KCpu *c)
{
    while (c->u) {
        WR8(c->x, c->a);
        WR8(c->x + 1, c->b);
        c->x = (uint16_t)(c->x + 2);
        c->u--;
        c->cycles -= 3;
    }
}

static inline void k_setlines(KCpu *c, uint8_t v)
{
    (void)c;
    k_setlines_cb(v);
}

/* ---- pila ---- */
static inline void k_push8s(KCpu *c, uint8_t v) { c->s--; WR8(c->s, v); }
static inline void k_push8u(KCpu *c, uint8_t v) { c->u--; WR8(c->u, v); }
static inline uint8_t k_pull8s(KCpu *c) { return RD8(c->s++); }
static inline uint8_t k_pull8u(KCpu *c) { return RD8(c->u++); }
static inline void k_push16s(KCpu *c, uint16_t v) { k_push8s(c, (uint8_t)v); k_push8s(c, (uint8_t)(v >> 8)); }
static inline void k_push16u(KCpu *c, uint16_t v) { k_push8u(c, (uint8_t)v); k_push8u(c, (uint8_t)(v >> 8)); }
static inline uint16_t k_pull16s(KCpu *c) { uint16_t h = k_pull8s(c); return (uint16_t)(h << 8 | k_pull8s(c)); }
static inline uint16_t k_pull16u(KCpu *c) { uint16_t h = k_pull8u(c); return (uint16_t)(h << 8 | k_pull8u(c)); }

static inline void k_pshs(KCpu *c, uint8_t m)
{
    if (m & 0x80) k_push16s(c, c->pc);
    if (m & 0x40) k_push16s(c, c->u);
    if (m & 0x20) k_push16s(c, c->y);
    if (m & 0x10) k_push16s(c, c->x);
    if (m & 0x08) k_push8s(c, c->dp);
    if (m & 0x04) k_push8s(c, c->b);
    if (m & 0x02) k_push8s(c, c->a);
    if (m & 0x01) k_push8s(c, c->cc);
}
static inline void k_pshu(KCpu *c, uint8_t m)
{
    if (m & 0x80) k_push16u(c, c->pc);
    if (m & 0x40) k_push16u(c, c->s);
    if (m & 0x20) k_push16u(c, c->y);
    if (m & 0x10) k_push16u(c, c->x);
    if (m & 0x08) k_push8u(c, c->dp);
    if (m & 0x04) k_push8u(c, c->b);
    if (m & 0x02) k_push8u(c, c->a);
    if (m & 0x01) k_push8u(c, c->cc);
}
static inline void k_puls(KCpu *c, uint8_t m)
{
    if (m & 0x01) c->cc = k_pull8s(c);
    if (m & 0x02) c->a = k_pull8s(c);
    if (m & 0x04) c->b = k_pull8s(c);
    if (m & 0x08) c->dp = k_pull8s(c);
    if (m & 0x10) c->x = k_pull16s(c);
    if (m & 0x20) c->y = k_pull16s(c);
    if (m & 0x40) c->u = k_pull16s(c);
    if (m & 0x80) c->pc = k_pull16s(c);
}
static inline void k_pulu(KCpu *c, uint8_t m)
{
    if (m & 0x01) c->cc = k_pull8u(c);
    if (m & 0x02) c->a = k_pull8u(c);
    if (m & 0x04) c->b = k_pull8u(c);
    if (m & 0x08) c->dp = k_pull8u(c);
    if (m & 0x10) c->x = k_pull16u(c);
    if (m & 0x20) c->y = k_pull16u(c);
    if (m & 0x40) c->s = k_pull16u(c);
    if (m & 0x80) c->pc = k_pull16u(c);
}

static inline void k_rti(KCpu *c)
{
    c->cc = k_pull8s(c);
    if (c->cc & CC_E) {
        c->a = k_pull8s(c);
        c->b = k_pull8s(c);
        c->dp = k_pull8s(c);
        c->x = k_pull16s(c);
        c->y = k_pull16s(c);
        c->u = k_pull16s(c);
        c->cycles -= 9;
    }
    c->pc = k_pull16s(c);
}

/* EXG/TFR con las particularidades del 053248. */
static inline uint16_t k_exg_read(KCpu *c, int r)
{
    switch (r & 7) {
    case 0: return (uint16_t)(0x1000 | c->a);
    case 1: return K_D(c);
    case 2: return c->x;
    case 3: return c->y;
    case 4: return 0;
    case 5: return c->u;
    case 6: return c->s;
    default: return c->pc;
    }
}
static inline void k_exg_write(KCpu *c, int r, uint16_t v)
{
    switch (r & 7) {
    case 0: c->a = (uint8_t)v; break;
    case 1: c->b = (uint8_t)v; break;
    case 2: c->x = v; break;
    case 3: c->y = v; break;
    case 4: break;
    case 5: c->u = v; break;
    case 6: c->s = v; c->lds = 1; break;
    default: c->pc = v; break;
    }
}
static inline void k_exgtfr(KCpu *c, uint8_t p)
{
    int r1 = p & 7, r2 = (p >> 4) & 7;
    if (p & 0x80) {
        k_exg_write(c, r2, k_exg_read(c, r1));
    } else {
        uint16_t v1 = k_exg_read(c, r1), v2 = k_exg_read(c, r2);
        k_exg_write(c, r1, v2);
        k_exg_write(c, r2, v1);
    }
}

/* Interrupciones y reset (konami_cpu.c). k_check_interrupts devuelve 0 si no atendió ninguna, 1 si atendió
 * una NMI o FIRQ y 2 si atendió la IRQ. */
void k_reset(KCpu *c);
int k_check_interrupts(KCpu *c);

#ifdef __cplusplus
}
#endif

#endif
