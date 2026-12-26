/*
 * El intérprete del HD6301 (ver hd6301.h y PROCEDENCIA.md). Los códigos de 80 a FF son dos mitades iguales, una por acumulador, con cuatro
 * modos cada una; los de 40 a 7F, una operación sobre A, sobre B o sobre la memoria.
 */
#include "hd6301.h"
#include HD6301_HOST_HEADER

typedef struct HD6301_HOST Host;

const uint8_t hd6301_ciclos[256] = {
    0, 1, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 0, 0, 0, 0, 1, 1, 2, 2, 4, 1, 0, 0, 0, 0,
    3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3,
    1, 1, 3, 3, 1, 1, 4, 4, 4, 5, 1, 10, 5, 7, 9, 12,
    1, 0, 0, 1, 1, 0, 1, 1, 1, 1, 1, 0, 1, 1, 0, 1,
    1, 0, 0, 1, 1, 0, 1, 1, 1, 1, 1, 0, 1, 1, 0, 1,
    6, 7, 7, 6, 6, 7, 6, 6, 6, 6, 6, 5, 6, 4, 3, 5,
    6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 4, 6, 4, 3, 5,
    2, 2, 2, 3, 2, 2, 2, 0, 2, 2, 2, 2, 3, 5, 3, 0,
    3, 3, 3, 4, 3, 3, 3, 3, 3, 3, 3, 3, 4, 5, 4, 4,
    4, 4, 4, 5, 4, 4, 4, 4, 4, 4, 4, 4, 5, 5, 5, 5,
    4, 4, 4, 5, 4, 4, 4, 4, 4, 4, 4, 4, 5, 6, 5, 5,
    2, 2, 2, 3, 2, 2, 2, 0, 2, 2, 2, 2, 3, 0, 3, 0,
    3, 3, 3, 4, 3, 3, 3, 3, 3, 3, 3, 3, 4, 4, 4, 4,
    4, 4, 4, 5, 4, 4, 4, 4, 4, 4, 4, 4, 5, 5, 5, 5,
    4, 4, 4, 5, 4, 4, 4, 4, 4, 4, 4, 4, 5, 5, 5, 5,
};
#define ENTRADA 12          /* apilar todo y leer el vector */
#define ENTRADA_WAI 4       /* después de WAI ya está apilado */
#define TRAS_ILEGAL 4       /* lo que MAME cuenta por el código que no existe, además de la entrada */

enum { V_TRAP = 0xFFEE, V_IRQ = 0xFFF8, V_SWI = 0xFFFA, V_NMI = 0xFFFC, V_RESET = 0xFFFE };

/* --- Los accesos --- */

#define K (&g->cpu)

static uint16_t leer16(Host *g, uint16_t a)
{
    const unsigned alto = hd6301_leer(g, a);
    return (uint16_t)(alto << 8 | hd6301_leer(g, (uint16_t)(a + 1u)));
}
static void escribir16(Host *g, uint16_t a, uint16_t v)
{
    hd6301_escribir(g, a, (uint8_t)(v >> 8));
    hd6301_escribir(g, (uint16_t)(a + 1u), (uint8_t)v);
}
static uint8_t arg8(Host *g) { return hd6301_leer(g, K->pc++); }
static uint16_t arg16(Host *g)
{
    const uint16_t v = leer16(g, K->pc);
    K->pc = (uint16_t)(K->pc + 2u);
    return v;
}

static void apilar(Host *g, uint8_t v) { hd6301_escribir(g, K->s--, v); }
static void apilar16(Host *g, uint16_t v)
{
    apilar(g, (uint8_t)v);
    apilar(g, (uint8_t)(v >> 8));
}
static uint8_t sacar(Host *g) { return hd6301_leer(g, ++K->s); }
static uint16_t sacar16(Host *g)
{
    const unsigned alto = sacar(g);
    return (uint16_t)(alto << 8 | sacar(g));
}
static void apilar_todo(Host *g)
{
    apilar16(g, K->pc);
    apilar16(g, K->x);
    apilar(g, K->a);
    apilar(g, K->b);
    apilar(g, K->cc);
}
static uint16_t en_d(const Hd6301 *k) { return (uint16_t)(k->a << 8 | k->b); }
static void poner_d(Hd6301 *k, uint16_t v)
{
    k->a = (uint8_t)(v >> 8);
    k->b = (uint8_t)v;
}

/* La dirección de los modos que tienen una: 1, directo; 2, indexado; 3, extendido */
static uint16_t direccion(Host *g, int modo)
{
    if (modo == 1) return arg8(g);
    if (modo == 3) return arg16(g);
    return (uint16_t)(K->x + arg8(g));
}

/* --- Las banderas --- */

#define NZV  (HD_N | HD_Z | HD_V)
#define NZVC (NZV | HD_C)

static void banderas(Hd6301 *k, int cuales, int valen) { k->cc = (uint8_t)((k->cc & ~cuales) | (valen & cuales)); }

/* Las de `cuales` tras una suma o una resta de a y b con resultado r, con su acarreo. V: el signo no es el que tocaba */
static uint8_t cuenta8(Hd6301 *k, int cuales, unsigned a, unsigned b, unsigned r)
{
    banderas(k, cuales, ((a ^ b ^ r) & 0x10 ? HD_H : 0) | (r & 0x80 ? HD_N : 0) | (r & 0xFF ? 0 : HD_Z) |
                        ((a ^ b ^ r ^ r >> 1) & 0x80 ? HD_V : 0) | (r & 0x100 ? HD_C : 0));
    return (uint8_t)r;
}
static uint16_t cuenta16(Hd6301 *k, uint32_t a, uint32_t b, uint32_t r)
{
    banderas(k, NZVC, (r & 0x8000 ? HD_N : 0) | (r & 0xFFFF ? 0 : HD_Z) | ((a ^ b ^ r ^ r >> 1) & 0x8000 ? HD_V : 0) | (r & 0x10000 ? HD_C : 0));
    return (uint16_t)r;
}
static uint8_t dato8(Hd6301 *k, unsigned v) { return cuenta8(k, NZV, 0, v & 0xFFu, v & 0xFFu); }
static uint16_t dato16(Hd6301 *k, uint16_t v)
{
    banderas(k, NZV, (v & 0x8000 ? HD_N : 0) | (v ? 0 : HD_Z));
    return v;
}

/* Un desplazamiento con resultado r: `sale` es el bit que va a C, y V es N distinta de C */
static uint8_t corrido(Hd6301 *k, unsigned r, unsigned sale)
{
    dato8(k, r);
    const int n = (r & 0x80) != 0, c = sale != 0;
    banderas(k, HD_V | HD_C, (n != c ? HD_V : 0) | (c ? HD_C : 0));
    return (uint8_t)r;
}

/* --- Las interrupciones --- */

static int entrar(Host *g, uint16_t vector)
{
    const int apilado = K->espera == HD_EN_WAI;
    K->espera = 0;
    if (!apilado) apilar_todo(g);
    K->cc |= HD_I;
    K->pc = leer16(g, vector);
    g->cyc += apilado ? ENTRADA_WAI : ENTRADA;
    return 1;
}

int hd6301_atender(Host *g)
{
    if (K->nmi) {
        K->nmi = 0;
        return entrar(g, V_NMI);
    }
    if (!K->irq) return 0;
    if (K->espera == HD_EN_SLP) K->espera = 0;          /* despierta aunque estén cerradas */
    return K->cc & HD_I ? 0 : entrar(g, V_IRQ);
}

void hd6301_linea_nmi(Hd6301 *k, int nivel)
{
    if (nivel && !k->nmi_linea) k->nmi = 1;
    k->nmi_linea = (uint8_t)(nivel != 0);
}

void hd6301_reiniciar(Host *g)
{
    K->cc = 0xC0 | HD_I;
    K->espera = K->nmi = K->nmi_linea = 0;
    K->pc = leer16(g, V_RESET);
}

/* --- Las instrucciones --- */

/* De 40 a 7F: `n` son los cuatro bits bajos del código. Devuelve el resultado; TST lo deja igual */
static uint8_t una(Hd6301 *k, int n, uint8_t v)
{
    const unsigned c = k->cc & HD_C;
    switch (n) {
    case 0x0: return cuenta8(k, NZVC, 0, v, 0u - v);                                    /* NEG */
    case 0x3: v = dato8(k, ~(unsigned)v); k->cc |= HD_C; return v;                      /* COM */
    case 0x4: return corrido(k, v >> 1, v & 1u);                                        /* LSR */
    case 0x6: return corrido(k, v >> 1 | c << 7, v & 1u);                               /* ROR */
    case 0x7: return corrido(k, v >> 1 | (v & 0x80u), v & 1u);                          /* ASR */
    case 0x8: return corrido(k, (unsigned)v << 1 & 0xFFu, v & 0x80u);                   /* ASL */
    case 0x9: return corrido(k, ((unsigned)v << 1 | c) & 0xFFu, v & 0x80u);             /* ROL */
    case 0xA: return cuenta8(k, NZV, v, 1, v - 1u);                                     /* DEC */
    case 0xC: return cuenta8(k, NZV, v, 1, v + 1u);                                     /* INC */
    case 0xD: k->cc &= (uint8_t)~HD_C; return dato8(k, v);                              /* TST */
    default:  k->cc &= (uint8_t)~HD_C; return dato8(k, 0);                              /* CLR */
    }
}

static void en_memoria(Host *g, int op)
{
    const int n = op & 0x0F;
    if (n == 0xE) {
        K->pc = direccion(g, (op >> 4) - 4);                                            /* JMP */
        return;
    }
    if (n == 1 || n == 2 || n == 5 || n == 0xB) {       /* AIM, OIM, EIM y TIM, que solo tiene esta CPU: con un inmediato, y directo o indexado */
        const uint8_t m = arg8(g);
        const uint16_t a = direccion(g, op < 0x70 ? 2 : 1);
        const uint8_t v = hd6301_leer(g, a);
        const uint8_t r = dato8(K, n == 2 ? v | m : n == 5 ? v ^ m : v & m);
        if (n != 0xB) hd6301_escribir(g, a, r);
        return;
    }
    const uint16_t a = direccion(g, (op >> 4) - 4);
    const uint8_t r = una(K, n, hd6301_leer(g, a));     /* CLR también lee */
    if (n != 0xD) hd6301_escribir(g, a, r);
}

/* De 80 a FF, con un operando de 8 bits: el acumulador que queda */
static uint8_t con_acumulador(Hd6301 *k, int n, uint8_t r, uint8_t v)
{
    const unsigned c = k->cc & HD_C;
    switch (n) {
    case 0x0: return cuenta8(k, NZVC, r, v, (unsigned)r - v);                           /* SUB */
    case 0x1: cuenta8(k, NZVC, r, v, (unsigned)r - v); return r;                        /* CMP */
    case 0x2: return cuenta8(k, NZVC, r, v, (unsigned)r - v - c);                       /* SBC */
    case 0x4: return dato8(k, r & v);                                                   /* AND */
    case 0x5: dato8(k, r & v); return r;                                                /* BIT */
    case 0x6: return dato8(k, v);                                                       /* LDA */
    case 0x8: return dato8(k, r ^ v);                                                   /* EOR */
    case 0x9: return cuenta8(k, HD_H | NZVC, r, v, (unsigned)r + v + c);                /* ADC */
    case 0xA: return dato8(k, r | v);                                                   /* ORA */
    default:  return cuenta8(k, HD_H | NZVC, r, v, (unsigned)r + v);                    /* ADD */
    }
}

static void de_dos_mitades(Host *g, int op)
{
    const int n = op & 0x0F, modo = op >> 4 & 3, es_b = op & 0x40;
    uint8_t *const r = es_b ? &K->b : &K->a;
    if (n == 0xD && !es_b) {                            /* BSR y JSR */
        const int8_t o = modo ? 0 : (int8_t)arg8(g);
        const uint16_t a = modo ? direccion(g, modo) : (uint16_t)(K->pc + o);
        apilar16(g, K->pc);
        K->pc = a;
        return;
    }
    if (n == 0x3 || n == 0xC || n == 0xE) {             /* las que leen 16 bits */
        const uint16_t v = modo ? leer16(g, direccion(g, modo)) : arg16(g);
        if (n == 0xE) *(es_b ? &K->x : &K->s) = dato16(K, v);                           /* LDX y LDS */
        else if (n == 0xC && es_b) poner_d(K, dato16(K, v));                            /* LDD */
        else if (n == 0xC) cuenta16(K, K->x, v, (uint32_t)K->x - v);                    /* CPX */
        else {
            const uint32_t d = en_d(K);
            poner_d(K, cuenta16(K, d, v, es_b ? d + v : d - v));                        /* ADDD y SUBD */
        }
        return;
    }
    if (n == 0xD || n == 0xF) {                         /* STD, STX y STS */
        escribir16(g, direccion(g, modo), dato16(K, n == 0xD ? en_d(K) : es_b ? K->x : K->s));
        return;
    }
    if (n == 0x7) hd6301_escribir(g, direccion(g, modo), dato8(K, *r));                 /* STA */
    else *r = con_acumulador(K, n, *r, modo ? hd6301_leer(g, direccion(g, modo)) : arg8(g));
}

/* ¿Salta esa rama? Van por pares: la impar, al revés que la par */
static int salta(const Hd6301 *k, int n)
{
    const int c = (k->cc & HD_C) != 0, v = (k->cc & HD_V) != 0, z = (k->cc & HD_Z) != 0, menos = (k->cc & HD_N) != 0;
    int si;
    switch (n >> 1) {
    case 0:  si = 1; break;                     /* BRA, BRN */
    case 1:  si = !(c | z); break;              /* BHI, BLS */
    case 2:  si = !c; break;                    /* BCC, BCS */
    case 3:  si = !z; break;                    /* BNE, BEQ */
    case 4:  si = !v; break;                    /* BVC, BVS */
    case 5:  si = !menos; break;                /* BPL, BMI */
    case 6:  si = menos == v; break;            /* BGE, BLT */
    default: si = !z && menos == v;             /* BGT, BLE */
    }
    return si != (n & 1);
}

static void ajuste_decimal(Hd6301 *k)
{
    const unsigned alto = k->a & 0xF0u, bajo = k->a & 0x0Fu, c = k->cc & HD_C;
    unsigned mas = bajo > 9 || k->cc & HD_H ? 0x06 : 0;
    if (alto > 0x90 || c || (alto > 0x80 && bajo > 9)) mas |= 0x60;
    const unsigned r = k->a + mas;
    k->a = dato8(k, r);
    if (r & 0x100) k->cc |= HD_C;
}

/* TAP y CLI abren las interrupciones cuando termina la que sigue */
static void abrir_despues(Host *g, int estaban_cerradas)
{
    if (estaban_cerradas) hd6301_paso(g);
    hd6301_atender(g);
}

static void sin_operando(Host *g, int op)
{
    Hd6301 *const k = K;
    const uint16_t d = en_d(k);
    switch (op) {
    case 0x01: break;                                                                   /* NOP */
    case 0x04:                                                                          /* LSRD */
        dato16(k, d >> 1);
        banderas(k, HD_V | HD_C, d & 1 ? HD_V | HD_C : 0);
        poner_d(k, d >> 1);
        break;
    case 0x05: poner_d(k, cuenta16(k, d, d, (uint32_t)d << 1)); break;                  /* ASLD */
    case 0x06: k->cc = k->a; abrir_despues(g, 1); break;                                /* TAP */
    case 0x07: k->a = k->cc; break;                                                     /* TPA */
    case 0x08: k->x++; banderas(k, HD_Z, k->x ? 0 : HD_Z); break;                       /* INX */
    case 0x09: k->x--; banderas(k, HD_Z, k->x ? 0 : HD_Z); break;                       /* DEX */
    case 0x0A: case 0x0B: banderas(k, HD_V, op & 1 ? HD_V : 0); break;                  /* CLV, SEV */
    case 0x0C: case 0x0D: banderas(k, HD_C, op & 1); break;                             /* CLC, SEC */
    case 0x0E: {                                                                        /* CLI */
        const int cerradas = k->cc & HD_I;
        k->cc &= (uint8_t)~HD_I;
        abrir_despues(g, cerradas);
        break;
    }
    case 0x0F: k->cc |= HD_I; break;                                                    /* SEI */
    case 0x10: k->a = con_acumulador(k, 0x0, k->a, k->b); break;                        /* SBA */
    case 0x11: con_acumulador(k, 0x1, k->a, k->b); break;                               /* CBA */
    case 0x16: k->b = dato8(k, k->a); break;                                            /* TAB */
    case 0x17: k->a = dato8(k, k->b); break;                                            /* TBA */
    case 0x18: poner_d(k, k->x); k->x = d; break;                                       /* XGDX */
    case 0x19: ajuste_decimal(k); break;                                                /* DAA */
    case 0x1A: k->espera = HD_EN_SLP; hd6301_atender(g); break;                         /* SLP */
    case 0x1B: k->a = con_acumulador(k, 0xB, k->a, k->b); break;                        /* ABA */
    case 0x30: k->x = (uint16_t)(k->s + 1u); break;                                     /* TSX */
    case 0x31: k->s++; break;                                                           /* INS */
    case 0x32: k->a = sacar(g); break;                                                  /* PULA */
    case 0x33: k->b = sacar(g); break;                                                  /* PULB */
    case 0x34: k->s--; break;                                                           /* DES */
    case 0x35: k->s = (uint16_t)(k->x - 1u); break;                                     /* TXS */
    case 0x36: apilar(g, k->a); break;                                                  /* PSHA */
    case 0x37: apilar(g, k->b); break;                                                  /* PSHB */
    case 0x38: k->x = sacar16(g); break;                                                /* PULX */
    case 0x39: k->pc = sacar16(g); break;                                               /* RTS */
    case 0x3A: k->x = (uint16_t)(k->x + k->b); break;                                   /* ABX */
    case 0x3B:                                                                          /* RTI */
        k->cc = sacar(g);
        k->b = sacar(g);
        k->a = sacar(g);
        k->x = sacar16(g);
        k->pc = sacar16(g);
        hd6301_atender(g);
        break;
    case 0x3C: apilar16(g, k->x); break;                                                /* PSHX */
    case 0x3D: {                                                                        /* MUL */
        const uint16_t r = (uint16_t)(k->a * k->b);
        banderas(k, HD_C, r & 0x80 ? HD_C : 0);
        poner_d(k, r);
        break;
    }
    case 0x3E: apilar_todo(g); k->espera = HD_EN_WAI; hd6301_atender(g); break;         /* WAI */
    case 0x3F: apilar_todo(g); k->cc |= HD_I; k->pc = leer16(g, V_SWI); break;          /* SWI */
    }
}

void hd6301_paso(Host *g)
{
    if (K->espera) {
        g->cyc++;
        return;
    }
    const uint16_t pc = K->pc;
    const int op = arg8(g);
    if (!hd6301_ciclos[op]) {
        if (!K->ilegal) K->ilegal_pc = pc;
        K->ilegal = 1;
        K->pc = pc;
        entrar(g, V_TRAP);
        g->cyc += TRAS_ILEGAL;
        return;
    }
    if (op >= 0x80) de_dos_mitades(g, op);
    else if (op >= 0x60) en_memoria(g, op);
    else if (op >= 0x40) *(op & 0x10 ? &K->b : &K->a) = una(K, op & 0x0F, op & 0x10 ? K->b : K->a);
    else if (op >> 4 == 2) {
        const int8_t o = (int8_t)arg8(g);
        if (salta(K, op & 0x0F)) K->pc = (uint16_t)(K->pc + o);
    } else sin_operando(g, op);
    g->cyc += hd6301_ciclos[op];
}
