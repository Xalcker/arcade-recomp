/*
 * Lo que hacen igual las CPU de la familia del 6809 (nucleos/m6809 y nucleos/konami, que tiene otros códigos de operación y otros ciclos):
 * los accesos, las banderas, la aritmética y las pilas. Es una plantilla: la incluye el <cpu>_ops.h de cada una, que antes define
 *
 *   F6809(n)              el nombre de cada función: kon_##n, m9_##n
 *   F6809_CPU             la estructura de la CPU, con a, b, dp, cc, x, y, u, s y pc
 *   F6809_HOST            la de la placa, con cpu y cyc
 *   F6809_LEER(g, a)      el bus de la placa
 *   F6809_ESCRIBIR(g, a, v)
 *
 * Cada acceso es un ciclo, y cyc avanza dentro de la instrucción.
 */

#ifndef FAMILIA6809_CC
#define FAMILIA6809_CC
/* Las banderas de cc */
enum { CC_C = 0x01, CC_V = 0x02, CC_Z = 0x04, CC_N = 0x08, CC_I = 0x10, CC_H = 0x20, CC_F = 0x40, CC_E = 0x80 };
#define CC_NZ (CC_N | CC_Z)
#define CC_NZV (CC_NZ | CC_V)
#define CC_NZVC (CC_NZV | CC_C)
#endif

/* --- Los accesos: un ciclo cada uno --- */

static inline uint8_t F6809(leer)(F6809_HOST *g, uint16_t a)
{
    const uint8_t v = F6809_LEER(g, a);
    g->cyc++;
    return v;
}

static inline void F6809(escribir)(F6809_HOST *g, uint16_t a, uint8_t v)
{
    F6809_ESCRIBIR(g, a, v);
    g->cyc++;
}

static inline uint16_t F6809(leer16)(F6809_HOST *g, uint16_t a)
{
    const uint8_t alto = F6809(leer)(g, a);
    return (uint16_t)(alto << 8 | F6809(leer)(g, (uint16_t)(a + 1u)));
}

static inline void F6809(escribir16)(F6809_HOST *g, uint16_t a, uint16_t v)
{
    F6809(escribir)(g, a, (uint8_t)(v >> 8));
    F6809(escribir)(g, (uint16_t)(a + 1u), (uint8_t)v);
}

/* Como los nombran las tablas */
#define LEE(a) F6809(leer)(g, (a))
#define LEE16(a) F6809(leer16)(g, (a))
#define ESCRIBE(a, v) F6809(escribir)(g, (a), (v))
#define ESCRIBE16(a, v) F6809(escribir16)(g, (a), (v))
#define ESPERA(n) (g->cyc += (unsigned)(n))

/* --- Las banderas --- */

static inline uint16_t F6809(d)(const F6809_CPU *k) { return (uint16_t)(k->a << 8 | k->b); }
static inline void F6809(poner_d)(F6809_CPU *k, uint16_t v)
{
    k->a = (uint8_t)(v >> 8);
    k->b = (uint8_t)v;
}

/* N distinta de V: el resultado con signo fue menor */
static inline int F6809(menor)(const F6809_CPU *k) { return ((k->cc & CC_N) != 0) != ((k->cc & CC_V) != 0); }

/* Las de `cuales`, después de una suma o una resta de a y b con resultado r (con su acarreo) */
static inline uint8_t F6809(banderas8)(F6809_CPU *k, int cuales, uint32_t a, uint32_t b, uint32_t r)
{
    int cc = 0;
    if ((a ^ b ^ r) & 0x10) cc |= CC_H;
    if (r & 0x80) cc |= CC_N;
    if (!(r & 0xFF)) cc |= CC_Z;
    if ((a ^ b ^ r ^ r >> 1) & 0x80) cc |= CC_V;
    if (r & 0x100) cc |= CC_C;
    k->cc = (uint8_t)((k->cc & ~cuales) | (cc & cuales));
    return (uint8_t)r;
}

static inline uint16_t F6809(banderas16)(F6809_CPU *k, int cuales, uint32_t a, uint32_t b, uint32_t r)
{
    int cc = 0;
    if (r & 0x8000) cc |= CC_N;
    if (!(r & 0xFFFF)) cc |= CC_Z;
    if ((a ^ b ^ r ^ r >> 1) & 0x8000) cc |= CC_V;
    if (r & 0x10000) cc |= CC_C;
    k->cc = (uint8_t)((k->cc & ~cuales) | (cc & cuales));
    return (uint16_t)r;
}

static inline void F6809(cero16)(F6809_CPU *k, uint16_t v) { k->cc = (uint8_t)((k->cc & ~CC_Z) | (v ? 0 : CC_Z)); }

/* C es el bit que sale */
static inline void F6809(acarreo)(F6809_CPU *k, int c) { k->cc = (uint8_t)((k->cc & ~CC_C) | (c ? CC_C : 0)); }

/* --- De 8 bits --- */

static inline uint8_t F6809(ld8)(F6809_CPU *k, int v) { return F6809(banderas8)(k, CC_NZV, 0, (uint8_t)v, (uint8_t)v); }
static inline uint8_t F6809(add8)(F6809_CPU *k, uint8_t a, uint8_t b, int c)
{
    return F6809(banderas8)(k, CC_H | CC_NZVC, a, b, (uint32_t)a + b + (c ? 1u : 0u));
}
static inline uint8_t F6809(sub8)(F6809_CPU *k, uint8_t a, uint8_t b, int c)
{
    return F6809(banderas8)(k, CC_NZVC, a, b, (uint32_t)a - b - (c ? 1u : 0u));
}
static inline uint8_t F6809(clr8)(F6809_CPU *k)
{
    k->cc = (uint8_t)((k->cc & ~CC_NZVC) | CC_Z);
    return 0;
}
static inline uint8_t F6809(com8)(F6809_CPU *k, uint8_t v)
{
    F6809(acarreo)(k, 1);
    return F6809(ld8)(k, ~v);
}
static inline uint8_t F6809(inc8)(F6809_CPU *k, uint8_t v) { return F6809(banderas8)(k, CC_NZV, v, 1, (uint32_t)v + 1u); }
static inline uint8_t F6809(dec8)(F6809_CPU *k, uint8_t v) { return F6809(banderas8)(k, CC_NZV, v, 1, (uint32_t)v - 1u); }
static inline uint8_t F6809(lsr8)(F6809_CPU *k, uint8_t v)
{
    F6809(acarreo)(k, v & 1);
    return F6809(banderas8)(k, CC_NZ, 0, 0, v >> 1);
}
static inline uint8_t F6809(ror8)(F6809_CPU *k, uint8_t v)
{
    const int entra = k->cc & CC_C;
    F6809(acarreo)(k, v & 1);
    return F6809(banderas8)(k, CC_NZ, 0, 0, (uint32_t)(v >> 1 | (entra ? 0x80 : 0)));
}
static inline uint8_t F6809(asr8)(F6809_CPU *k, uint8_t v)
{
    F6809(acarreo)(k, v & 1);
    return F6809(banderas8)(k, CC_NZ, 0, 0, (uint32_t)(v >> 1 | (v & 0x80)));
}
static inline uint8_t F6809(asl8)(F6809_CPU *k, uint8_t v) { return F6809(banderas8)(k, CC_NZVC, v, v, (uint32_t)v << 1); }
static inline uint8_t F6809(rol8)(F6809_CPU *k, uint8_t v)
{
    const uint32_t r = (uint32_t)v << 1 | (k->cc & CC_C ? 1u : 0u);
    return F6809(banderas8)(k, CC_NZVC, v, v, r);
}

/* --- De 16 bits --- */

static inline uint16_t F6809(ld16)(F6809_CPU *k, uint16_t v) { return F6809(banderas16)(k, CC_NZV, 0, v, v); }
static inline uint16_t F6809(add16)(F6809_CPU *k, uint16_t a, uint16_t b) { return F6809(banderas16)(k, CC_NZVC, a, b, (uint32_t)a + b); }
static inline uint16_t F6809(sub16)(F6809_CPU *k, uint16_t a, uint16_t b) { return F6809(banderas16)(k, CC_NZVC, a, b, (uint32_t)a - b); }

/* --- Aritmética suelta --- */

static inline void F6809(sex)(F6809_CPU *k)
{
    const uint16_t v = (uint16_t)(int8_t)k->b;
    F6809(poner_d)(k, F6809(banderas16)(k, CC_NZ, 0, v, v));
}

static inline void F6809(daa)(F6809_CPU *k)
{
    const unsigned alto = k->a & 0xF0u, bajo = k->a & 0x0Fu;
    unsigned mas = 0;
    if (bajo > 9 || (k->cc & CC_H)) mas |= 0x06;
    if (alto > 0x90 || (k->cc & CC_C) || (alto > 0x80 && bajo > 9)) mas |= 0x60;
    const unsigned t = k->a + mas;
    k->cc = (uint8_t)(k->cc & ~CC_V);
    if (t & 0x100) k->cc |= CC_C;
    k->a = F6809(banderas8)(k, CC_NZ, 0, 0, t & 0xFF);
}

/* Z y C de un producto o un cociente */
static inline void F6809(zc)(F6809_CPU *k, int z, int c) { k->cc = (uint8_t)((k->cc & ~(CC_Z | CC_C)) | (z ? CC_Z : 0) | (c ? CC_C : 0)); }

static inline void F6809(mul)(F6809_CPU *k)
{
    const uint16_t r = (uint16_t)(k->a * k->b);
    F6809(poner_d)(k, r);
    F6809(zc)(k, !r, r & 0x80);
}

/* --- Las pilas --- */

static inline void F6809(meter8s)(F6809_HOST *g, uint8_t v) { ESCRIBE(--g->cpu.s, v); }
static inline void F6809(meter8u)(F6809_HOST *g, uint8_t v) { ESCRIBE(--g->cpu.u, v); }
static inline void F6809(meter16s)(F6809_HOST *g, uint16_t v) { F6809(meter8s)(g, (uint8_t)v); F6809(meter8s)(g, (uint8_t)(v >> 8)); }
static inline void F6809(meter16u)(F6809_HOST *g, uint16_t v) { F6809(meter8u)(g, (uint8_t)v); F6809(meter8u)(g, (uint8_t)(v >> 8)); }
static inline uint8_t F6809(sacar8s)(F6809_HOST *g) { return LEE(g->cpu.s++); }
static inline uint8_t F6809(sacar8u)(F6809_HOST *g) { return LEE(g->cpu.u++); }
static inline uint16_t F6809(sacar16s)(F6809_HOST *g)
{
    const uint8_t alto = F6809(sacar8s)(g);
    return (uint16_t)(alto << 8 | F6809(sacar8s)(g));
}
static inline uint16_t F6809(sacar16u)(F6809_HOST *g)
{
    const uint8_t alto = F6809(sacar8u)(g);
    return (uint16_t)(alto << 8 | F6809(sacar8u)(g));
}

/* Los registros que dice el byte de PSHS, PULS, PSHU y PULU, sin los ciclos de más, que son de cada CPU */
static inline void F6809(meter_s)(F6809_HOST *g, int r)
{
    const F6809_CPU *k = &g->cpu;
    if (r & 0x80) F6809(meter16s)(g, k->pc);
    if (r & 0x40) F6809(meter16s)(g, k->u);
    if (r & 0x20) F6809(meter16s)(g, k->y);
    if (r & 0x10) F6809(meter16s)(g, k->x);
    if (r & 0x08) F6809(meter8s)(g, k->dp);
    if (r & 0x04) F6809(meter8s)(g, k->b);
    if (r & 0x02) F6809(meter8s)(g, k->a);
    if (r & 0x01) F6809(meter8s)(g, k->cc);
}

static inline void F6809(meter_u)(F6809_HOST *g, int r)
{
    const F6809_CPU *k = &g->cpu;
    if (r & 0x80) F6809(meter16u)(g, k->pc);
    if (r & 0x40) F6809(meter16u)(g, k->s);
    if (r & 0x20) F6809(meter16u)(g, k->y);
    if (r & 0x10) F6809(meter16u)(g, k->x);
    if (r & 0x08) F6809(meter8u)(g, k->dp);
    if (r & 0x04) F6809(meter8u)(g, k->b);
    if (r & 0x02) F6809(meter8u)(g, k->a);
    if (r & 0x01) F6809(meter8u)(g, k->cc);
}

static inline void F6809(sacar_s)(F6809_HOST *g, int r)
{
    F6809_CPU *k = &g->cpu;
    if (r & 0x01) k->cc = F6809(sacar8s)(g);
    if (r & 0x02) k->a = F6809(sacar8s)(g);
    if (r & 0x04) k->b = F6809(sacar8s)(g);
    if (r & 0x08) k->dp = F6809(sacar8s)(g);
    if (r & 0x10) k->x = F6809(sacar16s)(g);
    if (r & 0x20) k->y = F6809(sacar16s)(g);
    if (r & 0x40) k->u = F6809(sacar16s)(g);
    if (r & 0x80) k->pc = F6809(sacar16s)(g);
}

static inline void F6809(sacar_u)(F6809_HOST *g, int r)
{
    F6809_CPU *k = &g->cpu;
    if (r & 0x01) k->cc = F6809(sacar8u)(g);
    if (r & 0x02) k->a = F6809(sacar8u)(g);
    if (r & 0x04) k->b = F6809(sacar8u)(g);
    if (r & 0x08) k->dp = F6809(sacar8u)(g);
    if (r & 0x10) k->x = F6809(sacar16u)(g);
    if (r & 0x20) k->y = F6809(sacar16u)(g);
    if (r & 0x40) k->s = F6809(sacar16u)(g);
    if (r & 0x80) k->pc = F6809(sacar16u)(g);
}
