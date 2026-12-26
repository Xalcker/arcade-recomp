/*
 * Lo que hace cada instrucción de la CPU Konami. Lo incluyen el intérprete (konami.c) y el código recompilado, después de la cabecera de
 * la placa: aquí se usa su estructura.
 */
#ifndef KONAMI_OPS_H
#define KONAMI_OPS_H

#include "konami.h"
#include KONAMI_HOST_HEADER

typedef struct KONAMI_HOST KonHost;

/* Los accesos, las banderas, la aritmética y las pilas son los de toda la familia (nucleos/familia6809) */
#define F6809(n) kon_##n
#define F6809_CPU Konami
#define F6809_HOST KonHost
#define F6809_LEER konami_leer
#define F6809_ESCRIBIR konami_escribir
#include "../familia6809/familia6809_ops.h"

#define KON_D(k) kon_d(k)
#define KON_MENOR(k) kon_menor(k)
#define KON_NZ (KON_N | KON_Z)
#define KON_NZV (KON_NZ | KON_V)
#define KON_NZVC (KON_NZV | KON_C)

/* --- Lo que solo tiene esta CPU --- */

static inline uint8_t kon_abs8(Konami *k, uint8_t v) { return v & 0x80 ? kon_sub8(k, 0, v, 0) : (kon_acarreo(k, 0), kon_ld8(k, v)); }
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

static inline void kon_pshs(KonHost *g, int r) { ESPERA(2); kon_meter_s(g, r); }
static inline void kon_pshu(KonHost *g, int r) { ESPERA(2); kon_meter_u(g, r); }
static inline void kon_puls(KonHost *g, int r) { ESPERA(1); kon_sacar_s(g, r); ESPERA(1); }
static inline void kon_pulu(KonHost *g, int r) { ESPERA(1); kon_sacar_u(g, r); ESPERA(1); }

static inline void kon_rti(KonHost *g)
{
    ESPERA(1);
    kon_sacar_s(g, 0x01);
    kon_sacar_s(g, g->cpu.cc & KON_E ? 0xFE : 0x80);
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
