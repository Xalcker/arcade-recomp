/*
 * Lo que hace cada instrucción del 6809. Lo incluyen el intérprete (m6809.c) y el código recompilado, después de la cabecera de la placa: aquí
 * se usa su estructura.
 */
#ifndef M6809_OPS_H
#define M6809_OPS_H

#include "m6809.h"
#include M6809_HOST_HEADER

typedef struct M6809_HOST M9Host;

/* Los accesos, las banderas, la aritmética y las pilas son los de toda la familia (nucleos/familia6809) */
#define F6809(n) m9_##n
#define F6809_CPU M6809
#define F6809_HOST M9Host
#define F6809_LEER m6809_leer
#define F6809_ESCRIBIR m6809_escribir
#include "../familia6809/familia6809_ops.h"

/* Los últimos n ciclos van de golpe: entre ellos, MAME no mira si se acabó el tramo de la CPU (m6809_se_para_en). Con `antes`, los de otro
 * grupo que va justo delante. Los demás ciclos van de uno en uno */
#define JUNTOS(n) JUNTOS_TRAS(n, 0)
#define JUNTOS_TRAS(n, antes) (g->cpu.juntos_hasta = g->cyc, g->cpu.juntos = (uint8_t)((antes) << 4 | (n)))

/* Escribe en ea el resultado de una ST de 8 bits */
#define GUARDA(v) ESCRIBE(ea, v)

static inline uint8_t m9_neg8(M6809 *k, uint8_t v) { return m9_sub8(k, 0, v, 0); }

/* Un operando de memoria que se lee, se cambia y se escribe */
#define M9_CAMBIA(que) const uint8_t v = LEE(ea); ESPERA(1); ESCRIBE(ea, que)

/* --- La dirección efectiva, con sus ciclos ---
 * Lo de M6809Ins. En el código recompilado todo eso es constante, y el compilador deja solo su caso */
__attribute__((always_inline)) static inline uint16_t m9_direccion(M9Host *g, int forma, int reg, int indirecto, uint16_t dato, uint16_t base_pc)
{
    static const uint8_t ciclos[] = {
        [M9_INVALIDO] = 1, [M9_EXTENDIDO] = 1, [M9_DIRECTO] = 1, [M9_POSINC1] = 3, [M9_POSINC2] = 4, [M9_PREDEC1] = 3, [M9_PREDEC2] = 4,
        [M9_DESP5] = 2, [M9_DESP8] = 1, [M9_DESP16] = 3, [M9_CERO] = 1, [M9_CON_A] = 2, [M9_CON_B] = 2, [M9_CON_D] = 5, [M9_CORCHETES] = 1,
    };
#ifdef M6809_ES_6309
#define M9_DE_GOLPE (forma > M9_DIRECTO ? n : 0)
#else                                           /* el MC6809 vuelve a leer la instrucción que sigue, una o dos veces, y junta los demás */
#define M9_DE_GOLPE (forma == M9_DESP16 ? n : forma == M9_CON_D ? 3 : n > 2 ? n - 1 : 0)
#endif
    M6809 *k = &g->cpu;
    uint16_t *r = reg == M9_X ? &k->x : reg == M9_Y ? &k->y : reg == M9_U ? &k->u : reg == M9_S ? &k->s : &base_pc;
    uint16_t ea = *r;
    const int n = ciclos[forma] + (forma == M9_DESP16 && reg == M9_PC);
    ESPERA(n);
    if (M9_DE_GOLPE) JUNTOS(M9_DE_GOLPE);
#undef M9_DE_GOLPE
#ifdef M6809_ES_6309
    if (indirecto) {                            /* y con ellos va el primer byte del puntero */
        g->cpu.juntos_hasta++;
        g->cpu.juntos++;
    }
#endif
    switch (forma) {
    case M9_CERO: break;
    case M9_EXTENDIDO: case M9_CORCHETES: ea = dato; break;
    case M9_DIRECTO: ea = (uint16_t)(k->dp << 8 | dato); break;
    case M9_POSINC1: *r = (uint16_t)(ea + 1u); break;
    case M9_POSINC2: *r = (uint16_t)(ea + 2u); break;
    case M9_PREDEC1: ea = *r = (uint16_t)(ea - 1u); break;
    case M9_PREDEC2: ea = *r = (uint16_t)(ea - 2u); break;
    case M9_DESP5: case M9_DESP8: ea = (uint16_t)(ea + (uint16_t)(int8_t)dato); break;
    case M9_DESP16: ea = (uint16_t)(ea + dato); break;
    case M9_CON_A: ea = (uint16_t)(ea + (uint16_t)(int8_t)k->a); break;
    case M9_CON_B: ea = (uint16_t)(ea + (uint16_t)(int8_t)k->b); break;
    case M9_CON_D: ea = (uint16_t)(ea + m9_d(k)); break;
    default: ea = 0; break;                     /* las formas que no existen */
    }
    if (indirecto) {
        ea = LEE16(ea);
        ESPERA(1);
    }
    return ea;
}

/* --- Las pilas --- */

/* Antes de meter, la CPU lee donde apunta la pila. Al terminar de sacar, el MC6809 también; el HD6309 deja pasar ese ciclo sin leer */
#ifdef M6809_ES_6309
#define M9_SACADO(p) ESPERA(1)
#else
#define M9_SACADO(p) (void)LEE(p)
#endif
static inline void m9_pshs(M9Host *g, int r) { ESPERA(2); JUNTOS(2); (void)LEE(g->cpu.s); m9_meter_s(g, r); }
static inline void m9_pshu(M9Host *g, int r) { ESPERA(2); JUNTOS(2); (void)LEE(g->cpu.u); m9_meter_u(g, r); }
static inline void m9_puls(M9Host *g, int r) { ESPERA(2); JUNTOS(2); m9_sacar_s(g, r); M9_SACADO(g->cpu.s); }
static inline void m9_pulu(M9Host *g, int r) { ESPERA(2); JUNTOS(2); m9_sacar_u(g, r); M9_SACADO(g->cpu.u); }

static inline void m9_rts(M9Host *g)
{
    ESPERA(1);
    m9_sacar_s(g, 0x80);
    M9_SACADO(g->cpu.s);
}

static inline void m9_rti(M9Host *g)
{
    ESPERA(1);
    m9_sacar_s(g, 0x01);
    m9_sacar_s(g, g->cpu.cc & CC_E ? 0xFE : 0x80);
    M9_SACADO(g->cpu.s);
}

/* La vuelta a la pila y el salto. El PC ya es el de la instrucción de después */
static inline void m9_llamar(M9Host *g, uint16_t a)
{
    m9_meter16s(g, g->cpu.pc);
    g->cpu.pc = a;
}

/* El MC6809 lee de golpe el código y el byte que le sigue en las de un inmediato de 8 bits, EXG y TFR. El HD6309, no */
#ifdef M6809_ES_6309
#define M9_JUNTOS_IMM() JUNTOS(1)
#define M9_JUNTOS_REG(n) JUNTOS((n) + 1)        /* van con el byte que dice los registros */
#else
#define M9_JUNTOS_IMM() JUNTOS(2)
#define M9_JUNTOS_REG(n) JUNTOS_TRAS(n, 2)
#endif

/* --- EXG y TFR ---
 * El byte lleva el origen en los bits 4-7 y el destino en los bits 0-3: 0 = D, 1 = X, 2 = Y, 3 = U, 4 = S, 5 = PC, 8 = A, 9 = B, 10 = CC y
 * 11 = DP. Con uno de 8 bits y otro de 16, cada CPU pone su relleno. Los registros que solo tiene el HD6309 cuentan como ilegales */

static inline uint16_t m9_reg_leer(const M6809 *k, int r, int cambia)
{
    uint8_t v;
    switch (r & 15) {
    case 0: return m9_d(k);
    case 1: return k->x;
    case 2: return k->y;
    case 3: return k->u;
    case 4: return k->s;
    case 5: return k->pc;
    case 8: v = k->a; break;
    case 9: v = k->b; break;
    case 10: v = k->cc; break;
    case 11: v = k->dp; break;
#ifdef M6809_ES_6309
    default: return 0;
#else
    default: return 0xFFFF;
#endif
    }
#ifdef M6809_ES_6309
    (void)cambia;
    return (uint16_t)(v << 8 | v);
#else
    /* CC y DP se repiten en los dos bytes, salvo en un EXG que empieza por uno de 16 bits */
    return (uint16_t)((r & 2 && !cambia ? v : 0xFF) << 8 | v);
#endif
}

static inline void m9_reg_poner(M6809 *k, int r, uint16_t v)
{
#ifdef M6809_ES_6309
    const uint8_t alto = (uint8_t)(v >> 8);     /* A y DP toman el byte alto */
#else
    const uint8_t alto = (uint8_t)v;
#endif
    switch (r & 15) {
    case 0: m9_poner_d(k, v); break;
    case 1: k->x = v; break;
    case 2: k->y = v; break;
    case 3: k->u = v; break;
    case 4: k->s = v; break;
    case 5: k->pc = v; break;
    case 8: k->a = alto; break;
    case 9: k->b = (uint8_t)v; break;
    case 10: k->cc = (uint8_t)v; break;
    case 11: k->dp = alto; break;
    }
}

static inline void m9_tfr(M9Host *g, int pb)
{
    M6809 *k = &g->cpu;
    m9_reg_poner(k, pb, m9_reg_leer(k, pb >> 4, 0));
#ifndef M6809_ES_6309
    if ((pb & 15) == 4) k->lds = 1;
#endif
    ESPERA(4);
    M9_JUNTOS_REG(4);
}

static inline void m9_exg(M9Host *g, int pb)
{
    M6809 *k = &g->cpu;
    const int cambia = !(pb & 0x80);
    const uint16_t v1 = m9_reg_leer(k, pb >> 4, cambia), v2 = m9_reg_leer(k, pb, cambia);
#ifdef M6809_ES_6309
    m9_reg_poner(k, pb >> 4, v2);
    m9_reg_poner(k, pb, v1);
#else
    m9_reg_poner(k, pb, v1);
    m9_reg_poner(k, pb >> 4, v2);
#endif
    ESPERA(6);
    M9_JUNTOS_REG(6);
}

/* --- Las interrupciones por programa y las esperas --- */

/* Uno en blanco, el vector y otro en blanco */
static inline void m9_vector(M9Host *g, uint16_t a)
{
    ESPERA(4);
    g->cpu.pc = (uint16_t)(m6809_ver(g, a) << 8 | m6809_ver(g, (uint16_t)(a + 1u)));
}

static inline void m9_swi(M9Host *g, uint16_t vector, int cierra)
{
    g->cpu.cc |= CC_E;
    ESPERA(2);
    m9_meter_s(g, 0xFF);
    g->cpu.cc |= (uint8_t)cierra;
    m9_vector(g, vector);
}

/* Guarda todo y se para: al llegar la interrupción solo falta su vector (m6809_entrar) */
static inline void m9_cwai(M9Host *g, int mascara)
{
    M6809 *k = &g->cpu;
    k->cc = (uint8_t)((k->cc & mascara) | CC_E);
    ESPERA(2);
    m9_meter_s(g, 0xFF);
    k->espera = M9_EN_CWAI;
}

#endif
