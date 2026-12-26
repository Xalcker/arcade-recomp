/*
 * Lo que hace cada instrucción de la CPU Konami. Lo incluyen el intérprete (konami.c) y el código recompilado, después de la cabecera de
 * la placa: aquí se usa su estructura.
 */
#ifndef KONAMI_OPS_H
#define KONAMI_OPS_H

#include "konami.h"
#include KONAMI_HOST_HEADER

typedef struct KONAMI_HOST KonHost;

/* --- Los accesos: un ciclo cada uno --- */

static inline uint8_t kon_leer(KonHost *g, uint16_t a)
{
    const uint8_t v = konami_leer(g, a);
    g->cyc++;
    return v;
}

static inline void kon_escribir(KonHost *g, uint16_t a, uint8_t v)
{
    konami_escribir(g, a, v);
    g->cyc++;
}

static inline uint16_t kon_leer16(KonHost *g, uint16_t a)
{
    const uint8_t alto = kon_leer(g, a);
    return (uint16_t)(alto << 8 | kon_leer(g, (uint16_t)(a + 1u)));
}

static inline void kon_escribir16(KonHost *g, uint16_t a, uint16_t v)
{
    kon_escribir(g, a, (uint8_t)(v >> 8));
    kon_escribir(g, (uint16_t)(a + 1u), (uint8_t)v);
}

/* Como los nombra la tabla */
#define LEE(a) kon_leer(g, (a))
#define LEE16(a) kon_leer16(g, (a))
#define ESCRIBE(a, v) kon_escribir(g, (a), (v))
#define ESCRIBE16(a, v) kon_escribir16(g, (a), (v))
#define ESPERA(n) (g->cyc += (unsigned)(n))

/* --- Las banderas --- */

#define KON_D(k) ((uint16_t)((k)->a << 8 | (k)->b))
#define KON_MENOR(k) ((((k)->cc & KON_N) != 0) != (((k)->cc & KON_V) != 0))

static inline void kon_poner_d(Konami *k, uint16_t v)
{
    k->a = (uint8_t)(v >> 8);
    k->b = (uint8_t)v;
}

/* Las de `cuales`, después de una suma o una resta de a y b con resultado r (con su acarreo) */
static inline uint8_t kon_banderas8(Konami *k, int cuales, uint32_t a, uint32_t b, uint32_t r)
{
    int cc = 0;
    if ((a ^ b ^ r) & 0x10) cc |= KON_H;
    if (r & 0x80) cc |= KON_N;
    if (!(r & 0xFF)) cc |= KON_Z;
    if ((a ^ b ^ r ^ r >> 1) & 0x80) cc |= KON_V;
    if (r & 0x100) cc |= KON_C;
    k->cc = (uint8_t)((k->cc & ~cuales) | (cc & cuales));
    return (uint8_t)r;
}

static inline uint16_t kon_banderas16(Konami *k, int cuales, uint32_t a, uint32_t b, uint32_t r)
{
    int cc = 0;
    if (r & 0x8000) cc |= KON_N;
    if (!(r & 0xFFFF)) cc |= KON_Z;
    if ((a ^ b ^ r ^ r >> 1) & 0x8000) cc |= KON_V;
    if (r & 0x10000) cc |= KON_C;
    k->cc = (uint8_t)((k->cc & ~cuales) | (cc & cuales));
    return (uint16_t)r;
}

#define KON_NZ (KON_N | KON_Z)
#define KON_NZV (KON_NZ | KON_V)
#define KON_NZVC (KON_NZV | KON_C)

static inline void kon_cero16(Konami *k, uint16_t v) { k->cc = (uint8_t)((k->cc & ~KON_Z) | (v ? 0 : KON_Z)); }

/* C es el bit que sale */
static inline void kon_acarreo(Konami *k, int c) { k->cc = (uint8_t)((k->cc & ~KON_C) | (c ? KON_C : 0)); }

/* --- De 8 bits --- */

static inline uint8_t kon_ld8(Konami *k, int v) { return kon_banderas8(k, KON_NZV, 0, (uint8_t)v, (uint8_t)v); }
static inline uint8_t kon_add8(Konami *k, uint8_t a, uint8_t b, int c)
{
    return kon_banderas8(k, KON_H | KON_NZVC, a, b, (uint32_t)a + b + (c ? 1u : 0u));
}
static inline uint8_t kon_sub8(Konami *k, uint8_t a, uint8_t b, int c)
{
    return kon_banderas8(k, KON_NZVC, a, b, (uint32_t)a - b - (c ? 1u : 0u));
}
static inline uint8_t kon_clr8(Konami *k)
{
    k->cc = (uint8_t)((k->cc & ~KON_NZVC) | KON_Z);
    return 0;
}
static inline uint8_t kon_com8(Konami *k, uint8_t v)
{
    kon_acarreo(k, 1);
    return kon_ld8(k, ~v);
}
static inline uint8_t kon_inc8(Konami *k, uint8_t v) { return kon_banderas8(k, KON_NZV, v, 1, (uint32_t)v + 1u); }
static inline uint8_t kon_dec8(Konami *k, uint8_t v) { return kon_banderas8(k, KON_NZV, v, 1, (uint32_t)v - 1u); }
static inline uint8_t kon_lsr8(Konami *k, uint8_t v)
{
    kon_acarreo(k, v & 1);
    return kon_banderas8(k, KON_NZ, 0, 0, v >> 1);
}
static inline uint8_t kon_ror8(Konami *k, uint8_t v)
{
    const int entra = k->cc & KON_C;
    kon_acarreo(k, v & 1);
    return kon_banderas8(k, KON_NZ, 0, 0, (uint32_t)(v >> 1 | (entra ? 0x80 : 0)));
}
static inline uint8_t kon_asr8(Konami *k, uint8_t v)
{
    kon_acarreo(k, v & 1);
    return kon_banderas8(k, KON_NZ, 0, 0, (uint32_t)(v >> 1 | (v & 0x80)));
}
static inline uint8_t kon_asl8(Konami *k, uint8_t v) { return kon_banderas8(k, KON_NZVC, v, v, (uint32_t)v << 1); }
static inline uint8_t kon_rol8(Konami *k, uint8_t v)
{
    const uint32_t r = (uint32_t)v << 1 | (k->cc & KON_C ? 1u : 0u);
    return kon_banderas8(k, KON_NZVC, v, v, r);
}
static inline uint8_t kon_abs8(Konami *k, uint8_t v) { return v & 0x80 ? kon_sub8(k, 0, v, 0) : (kon_acarreo(k, 0), kon_ld8(k, v)); }

/* --- De 16 bits --- */

static inline uint16_t kon_ld16(Konami *k, uint16_t v) { return kon_banderas16(k, KON_NZV, 0, v, v); }
static inline uint16_t kon_add16(Konami *k, uint16_t a, uint16_t b) { return kon_banderas16(k, KON_NZVC, a, b, (uint32_t)a + b); }
static inline uint16_t kon_sub16(Konami *k, uint16_t a, uint16_t b) { return kon_banderas16(k, KON_NZVC, a, b, (uint32_t)a - b); }
static inline uint16_t kon_clr16(Konami *k)
{
    k->cc = (uint8_t)((k->cc & ~KON_NZVC) | KON_Z);
    return 0;
}
static inline uint16_t kon_inc16(Konami *k, uint16_t v) { return kon_add16(k, v, 1); }
static inline uint16_t kon_dec16(Konami *k, uint16_t v) { return kon_sub16(k, v, 1); }
static inline uint16_t kon_dec16_sin_c(Konami *k, uint16_t v) { return kon_banderas16(k, KON_NZV, v, 1, (uint32_t)v - 1u); }
static inline uint16_t kon_abs16(Konami *k, uint16_t v)
{
    if (v & 0x8000) return kon_sub16(k, 0, v);
    kon_acarreo(k, 0);
    return kon_ld16(k, v);
}

/* Los desplazamientos: la cuenta es de 4 bits, y con 0 no cambian ni el valor ni las banderas */
static inline uint16_t kon_lsr16(Konami *k, uint16_t v, unsigned n)
{
    for (n &= 15; n; n--) {
        kon_acarreo(k, v & 1);
        v = kon_banderas16(k, KON_NZ, 0, 0, v >> 1);
    }
    return v;
}
static inline uint16_t kon_ror16(Konami *k, uint16_t v, unsigned n)
{
    for (n &= 15; n; n--) {
        const int entra = k->cc & KON_C;
        kon_acarreo(k, v & 1);
        v = kon_banderas16(k, KON_NZ, 0, 0, (uint32_t)(v >> 1 | (entra ? 0x8000 : 0)));
    }
    return v;
}
static inline uint16_t kon_asr16(Konami *k, uint16_t v, unsigned n)
{
    for (n &= 15; n; n--) {
        kon_acarreo(k, v & 1);
        v = kon_banderas16(k, KON_NZ, 0, 0, (uint32_t)(v >> 1 | (v & 0x8000)));
    }
    return v;
}
static inline uint16_t kon_asl16(Konami *k, uint16_t v, unsigned n)
{
    for (n &= 15; n; n--) v = kon_banderas16(k, KON_NZVC, v, v, (uint32_t)v << 1);
    return v;
}
/* Al contrario que kon_rol8 y kon_asl16, deja V en 0 */
static inline uint16_t kon_rol16(Konami *k, uint16_t v, unsigned n)
{
    for (n &= 15; n; n--) {
        const int entra = k->cc & KON_C;
        kon_acarreo(k, v & 0x8000);
        v = kon_ld16(k, (uint16_t)(v << 1 | (entra ? 1 : 0)));
    }
    return v;
}

/* --- Aritmética suelta --- */

static inline void kon_sex(Konami *k)
{
    const uint16_t v = (uint16_t)(int8_t)k->b;
    kon_poner_d(k, kon_banderas16(k, KON_NZ, 0, v, v));
}

static inline void kon_daa(Konami *k)
{
    const unsigned alto = k->a & 0xF0u, bajo = k->a & 0x0Fu;
    unsigned mas = 0;
    if (bajo > 9 || (k->cc & KON_H)) mas |= 0x06;
    if (alto > 0x90 || (k->cc & KON_C) || (alto > 0x80 && bajo > 9)) mas |= 0x60;
    const unsigned t = k->a + mas;
    k->cc = (uint8_t)(k->cc & ~KON_V);
    if (t & 0x100) k->cc |= KON_C;
    k->a = kon_banderas8(k, KON_NZ, 0, 0, t & 0xFF);
}

/* Z y C de un producto o un cociente */
static inline void kon_zc(Konami *k, int z, int c) { k->cc = (uint8_t)((k->cc & ~(KON_Z | KON_C)) | (z ? KON_Z : 0) | (c ? KON_C : 0)); }

static inline void kon_mul(Konami *k)
{
    const uint16_t r = (uint16_t)(k->a * k->b);
    kon_poner_d(k, r);
    kon_zc(k, !r, r & 0x80);
}

static inline void kon_lmul(Konami *k)
{
    const uint32_t r = (uint32_t)k->x * k->y;
    k->x = (uint16_t)(r >> 16);
    k->y = (uint16_t)r;
    kon_zc(k, !r, r & 0x8000);
}

/* X entre B: el cociente en X y el resto en B. Entre 0, los dos quedan en 0 */
static inline void kon_divx(Konami *k)
{
    const uint16_t q = k->b ? (uint16_t)(k->x / k->b) : 0;
    k->b = k->b ? (uint8_t)(k->x % k->b) : 0;
    k->x = q;
    kon_zc(k, !q, q & 0x80);
}

/* --- La dirección efectiva, con sus ciclos ---
 * forma, reg, indirecto y dato, de KonamiIns; tras_el_pb: la dirección que sigue al segundo byte, que es desde donde cuenta el PC. En el
 * código recompilado todo eso es constante, y el compilador deja solo su caso */
__attribute__((always_inline)) static inline uint16_t kon_direccion(KonHost *g, int forma, int reg, int indirecto, uint16_t dato,
                                                                    uint16_t tras_el_pb)
{
    Konami *k = &g->cpu;
    uint16_t *r = reg == KON_X ? &k->x : reg == KON_Y ? &k->y : reg == KON_U ? &k->u : reg == KON_S ? &k->s : &tras_el_pb;
    uint16_t ea = *r;
    ESPERA(forma == KON_EXT || forma == KON_DIRECTO || forma == KON_CERO ? 1 : forma == KON_POSINC2 || forma == KON_PREDEC2 ? 3 : 2);
    switch (forma) {
    case KON_CERO: break;
    case KON_EXT: ea = dato; break;
    case KON_DIRECTO: ea = (uint16_t)(k->dp << 8 | dato); break;
    case KON_POSINC1: *r = (uint16_t)(ea + 1u); break;
    case KON_POSINC2: *r = (uint16_t)(ea + 2u); break;
    case KON_PREDEC1: ea = *r = (uint16_t)(ea - 1u); break;
    case KON_PREDEC2: ea = *r = (uint16_t)(ea - 2u); break;
    case KON_DESP8: ea = (uint16_t)(ea + (uint16_t)(int8_t)dato); break;
    case KON_DESP16: ea = (uint16_t)(ea + dato); break;
    case KON_CON_A: ea = (uint16_t)(ea + (uint16_t)(int8_t)k->a); break;
    case KON_CON_B: ea = (uint16_t)(ea + (uint16_t)(int8_t)k->b); break;
    case KON_CON_D: ea = (uint16_t)(ea + KON_D(k)); break;
    default: ea = 0; break;                     /* las formas que no existen: ningún juego las usa */
    }
    if (indirecto) {
        ea = LEE16(ea);
        ESPERA(1);
    }
    return ea;
}

/* --- Bloques: de Y a X, U bytes ---
 * Los que repiten hacen un elemento cada vez y, si quedan, dejan el PC en ellos mismos y k->bloque en 1. Pueden durar un cuadro entero, y
 * así la placa se pone al día en medio, como en MAME; las IRQ esperan a que acaben */

static inline void kon_move(KonHost *g)
{
    Konami *k = &g->cpu;
    const uint8_t v = LEE(k->y++);
    ESCRIBE(k->x++, v);
    k->u--;
}

/* ¿Quedan elementos? Las tres instrucciones miden un byte */
static inline void kon_repetir(Konami *k)
{
    k->bloque = k->u != 0;
    if (k->bloque) k->pc--;
}

static inline void kon_bmove(KonHost *g)
{
    if (g->cpu.u) kon_move(g);
    kon_repetir(&g->cpu);
}

static inline void kon_bset(KonHost *g)
{
    Konami *k = &g->cpu;
    if (k->u) {
        ESPERA(1);
        ESCRIBE(k->x++, k->a);
        k->u--;
    }
    kon_repetir(k);
}

static inline void kon_bsetw(KonHost *g)
{
    Konami *k = &g->cpu;
    if (k->u) {
        ESPERA(1);
        ESCRIBE(k->x++, k->a);
        ESCRIBE(k->x++, k->b);
        k->u--;
    }
    kon_repetir(k);
}

/* --- Las pilas --- */

static inline void kon_meter8s(KonHost *g, uint8_t v) { ESCRIBE(--g->cpu.s, v); }
static inline void kon_meter8u(KonHost *g, uint8_t v) { ESCRIBE(--g->cpu.u, v); }
static inline void kon_meter16s(KonHost *g, uint16_t v) { kon_meter8s(g, (uint8_t)v); kon_meter8s(g, (uint8_t)(v >> 8)); }
static inline void kon_meter16u(KonHost *g, uint16_t v) { kon_meter8u(g, (uint8_t)v); kon_meter8u(g, (uint8_t)(v >> 8)); }
static inline uint8_t kon_sacar8s(KonHost *g) { return LEE(g->cpu.s++); }
static inline uint8_t kon_sacar8u(KonHost *g) { return LEE(g->cpu.u++); }
static inline uint16_t kon_sacar16s(KonHost *g)
{
    const uint8_t alto = kon_sacar8s(g);
    return (uint16_t)(alto << 8 | kon_sacar8s(g));
}
static inline uint16_t kon_sacar16u(KonHost *g)
{
    const uint8_t alto = kon_sacar8u(g);
    return (uint16_t)(alto << 8 | kon_sacar8u(g));
}

static inline void kon_pshs(KonHost *g, int r)
{
    const Konami *k = &g->cpu;
    ESPERA(2);
    if (r & 0x80) kon_meter16s(g, k->pc);
    if (r & 0x40) kon_meter16s(g, k->u);
    if (r & 0x20) kon_meter16s(g, k->y);
    if (r & 0x10) kon_meter16s(g, k->x);
    if (r & 0x08) kon_meter8s(g, k->dp);
    if (r & 0x04) kon_meter8s(g, k->b);
    if (r & 0x02) kon_meter8s(g, k->a);
    if (r & 0x01) kon_meter8s(g, k->cc);
}

static inline void kon_pshu(KonHost *g, int r)
{
    const Konami *k = &g->cpu;
    ESPERA(2);
    if (r & 0x80) kon_meter16u(g, k->pc);
    if (r & 0x40) kon_meter16u(g, k->s);
    if (r & 0x20) kon_meter16u(g, k->y);
    if (r & 0x10) kon_meter16u(g, k->x);
    if (r & 0x08) kon_meter8u(g, k->dp);
    if (r & 0x04) kon_meter8u(g, k->b);
    if (r & 0x02) kon_meter8u(g, k->a);
    if (r & 0x01) kon_meter8u(g, k->cc);
}

static inline void kon_puls(KonHost *g, int r)
{
    Konami *k = &g->cpu;
    ESPERA(1);
    if (r & 0x01) k->cc = kon_sacar8s(g);
    if (r & 0x02) k->a = kon_sacar8s(g);
    if (r & 0x04) k->b = kon_sacar8s(g);
    if (r & 0x08) k->dp = kon_sacar8s(g);
    if (r & 0x10) k->x = kon_sacar16s(g);
    if (r & 0x20) k->y = kon_sacar16s(g);
    if (r & 0x40) k->u = kon_sacar16s(g);
    if (r & 0x80) k->pc = kon_sacar16s(g);
    ESPERA(1);
}

static inline void kon_pulu(KonHost *g, int r)
{
    Konami *k = &g->cpu;
    ESPERA(1);
    if (r & 0x01) k->cc = kon_sacar8u(g);
    if (r & 0x02) k->a = kon_sacar8u(g);
    if (r & 0x04) k->b = kon_sacar8u(g);
    if (r & 0x08) k->dp = kon_sacar8u(g);
    if (r & 0x10) k->x = kon_sacar16u(g);
    if (r & 0x20) k->y = kon_sacar16u(g);
    if (r & 0x40) k->s = kon_sacar16u(g);
    if (r & 0x80) k->pc = kon_sacar16u(g);
    ESPERA(1);
}

static inline void kon_rti(KonHost *g)
{
    Konami *k = &g->cpu;
    ESPERA(1);
    k->cc = kon_sacar8s(g);
    if (k->cc & KON_E) {
        k->a = kon_sacar8s(g);
        k->b = kon_sacar8s(g);
        k->dp = kon_sacar8s(g);
        k->x = kon_sacar16s(g);
        k->y = kon_sacar16s(g);
        k->u = kon_sacar16s(g);
    }
    k->pc = kon_sacar16s(g);
    ESPERA(1);
}

/* --- EXG y TFR ---
 * Los dos códigos hacen lo mismo: el bit 7 del byte dice si copia (de los bits 0-2 a los 4-6) o cambia. Los registros: 0 = A, 1 = B, 2 = X,
 * 3 = Y, 4 = ninguno (se lee 0), 5 = U, 6 = S y 7 = PC */

static inline uint16_t kon_reg_leer(const Konami *k, int r)
{
    switch (r & 7) {
    case 0: return (uint16_t)(0x1000 | k->a);
    case 1: return KON_D(k);
    case 2: return k->x;
    case 3: return k->y;
    case 5: return k->u;
    case 6: return k->s;
    case 7: return k->pc;
    default: return 0;
    }
}

static inline void kon_reg_poner(Konami *k, int r, uint16_t v)
{
    switch (r & 7) {
    case 0: k->a = (uint8_t)v; break;
    case 1: k->b = (uint8_t)v; break;
    case 2: k->x = v; break;
    case 3: k->y = v; break;
    case 5: k->u = v; break;
    case 6: k->s = v; k->lds = 1; break;
    case 7: k->pc = v; break;
    }
}

static inline void kon_exg_tfr(KonHost *g, int pb)
{
    Konami *k = &g->cpu;
    const uint16_t v1 = kon_reg_leer(k, pb), v2 = kon_reg_leer(k, pb >> 4);
    if (pb & 0x80) {
        kon_reg_poner(k, pb >> 4, v1);
        ESPERA(2);
    } else {
        kon_reg_poner(k, pb, v2);
        kon_reg_poner(k, pb >> 4, v1);
        ESPERA(3);
    }
}

#endif
