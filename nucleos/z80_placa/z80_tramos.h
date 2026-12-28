/*
 * Un Z80 que corre por tramos como el de MAME 0.289, para las placas en las que varias CPU se esperan por una memoria común o por una línea
 * (placas/comun/src/reparto.h). El intérprete de nucleos/z80 hace instrucciones enteras; el de MAME se queda a la mitad de una si se le acaba el
 * tiempo, y lo que falta lo hace en el tramo que sigue, cuando las demás ya corrieron. Aquí la instrucción que no cabe se deshace y en el tramo
 * siguiente se hace otra vez, sin repetir los accesos que ya hizo: se recuerda lo que leyó.
 *
 * Una placa puede llevar varios. El z80_host.h pone en Z80_HOST una estructura con un Z80Tramos dentro, no la placa entera: así el núcleo se
 * compila una sola vez para todos, y su bus dice de cuál se trata. El bus de memoria (z80_read y z80_write) pasa cada acceso por
 * z80_tramos_turno, y las escrituras, además, por z80_tramos_orden. El de E/S (z80_in y z80_out) pasa los suyos por z80_tramos_turno_es, con
 * el ciclo que dice Z80_IO_AT.
 */
#ifndef Z80_TRAMOS_H
#define Z80_TRAMOS_H

#include <stdint.h>

#include "z80.h"

#define Z80_ACCESOS 8           /* los que caben en una instrucción, contando sus códigos: a lo más 6 */

/* La instrucción en curso */
typedef struct {
    Z80      antes;             /* la CPU cuando la empezó */
    uint8_t  leido[Z80_ACCESOS];        /* lo que dio cada acceso, si era de lectura */
    uint8_t  hechos;            /* los que ya hizo de verdad */
    uint8_t  van;               /* y los que lleva en este intento */
    uint8_t  otra_vez;          /* ya leyó dos veces el código que sigue a un prefijo DD o FD */
    uint8_t  tipo;              /* Z80_ES_* */
    uint8_t  no_cabe, a_medias;
    uint8_t  es, es_ciclo;      /* 1 + el número de acceso que es de E/S (0: ninguno), y su ciclo desde que empieza la instrucción */
} Z80Paso;

typedef struct {
    Z80      cpu;
    uint64_t cyc;               /* el ciclo en que empieza la instrucción en curso, o la que sigue */
    uint64_t fin;               /* el primero que ya no es de este tramo */
    uint64_t acceso;            /* el del último acceso */
    uint64_t hasta;             /* dónde terminó el tramo anterior */
    uint64_t tras;              /* cuándo acabó el último acceso de la instrucción anterior */
    Z80Paso  paso;
    uint8_t  irq;               /* la línea INT */
    uint8_t  nmi, nmi_pide;     /* la línea NMI, y si subió desde que se atendió la última */
} Z80Tramos;

enum { Z80_ES_INSTRUCCION, Z80_ES_NMI, Z80_ES_IRQ, Z80_ES_HALT };

/* Los ciclos T que van desde que empieza la instrucción hasta su acceso a memoria número `n`, contando los de sus códigos. `b` es lo que dieron los
 * anteriores. Va en el orden del chip; nucleos/z80 hace al revés las dos escrituras de EX (SP),HL. Cada acceso dura 3 ciclos y el de un código, 4:
 * aquí está lo que se sale de eso. Los de E/S no se cuentan: su ciclo lo da Z80_IO_AT (ver z80_tramos_ciclo) */
static inline int z80_ciclo_acceso(const uint8_t *b, int n)
{
    int t = 0;
    if (!n) return 0;
    if (b[0] == 0xCB) return 4 * n;
    if (b[0] == 0xED) {
        if (n == 1) return 4;
        if ((b[1] & 0xE6) == 0xA2) return b[1] & 1 ? 9 : 13;                            /* OUTI y las suyas leen; INI y las suyas escriben */
        if (n == 3 && (b[1] & 0xF7) == 0x67) return 15;                                 /* RRD y RLD */
        return 8 + 3 * (n - 2);
    }
    if (b[0] == 0xDD || b[0] == 0xFD) {
        const uint8_t op = b[1];
        if (n == 1) return 4;
        if (op == 0xCB || op == 0x36) return n == 2 ? 8 : n == 3 ? 11 : n == 4 || op == 0x36 ? 16 : 20;     /* DD CB d op y LD (IX+d),n */
        if ((op & 0xFE) == 0x34 || (op >= 0x40 && op < 0xC0)) return n == 2 ? 8 : n == 3 ? 16 : 20;         /* INC, DEC y lo demás de (IX+d) */
        b++;                                                                            /* el resto, como sin prefijo pero 4 después */
        n--;
        t = 4;
    }
    const uint8_t op = b[0];
    if ((op & 0xFE) == 0x34) return t + 4 * n;                                          /* INC (HL) y DEC (HL) */
    if (op == 0xE3) return t + 4 + 3 * (n - 1) + (n > 2);                               /* EX (SP),HL */
    if (op == 0xCD || (op & 0xC7) == 0xC4) return t + 4 + 3 * (n - 1) + (n > 2);        /* CALL */
    /* En RET con condición, PUSH, RST y DJNZ, el código dura 5 */
    return t + 4 + 3 * (n - 1) + ((op & 0xC7) == 0xC0 || (op & 0xCF) == 0xC5 || (op & 0xC7) == 0xC7 || op == 0x10);
}

/* Lo mismo en la entrada a una NMI (dos escrituras) y a una IRQ (dos y, en IM 2, las lecturas de su vector) */
static inline int z80_ciclo_entrada(int tipo, int n) { return (tipo == Z80_ES_NMI ? 5 : 7) + 3 * n; }

static inline uint64_t z80_tramos_ciclo(const Z80Tramos *t, int n)
{
    const Z80Paso *p = &t->paso;
    if (p->es) {
        if (n == p->es - 1) return t->cyc + p->es_ciclo;
        if (n >= p->es) n--;            /* INI lee el puerto y luego escribe en memoria */
    }
    return t->cyc + (uint64_t)(p->tipo == Z80_ES_INSTRUCCION ? z80_ciclo_acceso(p->leido, n) : z80_ciclo_entrada(p->tipo, n));
}

/* El bus la llama en cada acceso a memoria. Devuelve su lugar en paso.leido, o -1 si ya no cabe en el tramo: entonces no se hace nada. `nuevo`: si
 * hay que hacerlo de verdad, en el ciclo t->acceso, y dejar en leido lo que dé. Si no, ya se hizo: vale lo que hay ahí */
static inline int z80_tramos_turno(Z80Tramos *t, int *nuevo)
{
    Z80Paso *p = &t->paso;
    *nuevo = 0;
    if (p->no_cabe) return -1;
    if (p->van == 2 && !p->otra_vez && p->tipo == Z80_ES_INSTRUCCION && (p->leido[0] == 0xDD || p->leido[0] == 0xFD) && p->leido[1] != 0xCB) {
        p->otra_vez = 1;        /* el núcleo mira el código que sigue al prefijo y luego lo lee: para el chip es uno solo */
        return 1;
    }
    const int n = p->van++;
    if (n >= p->hechos) {
        const uint64_t c = z80_tramos_ciclo(t, n);
        if (c >= t->fin) {
            p->no_cabe = 1;
            p->van--;
            return -1;
        }
        t->acceso = c;
        p->hechos++;
        p->leido[n % Z80_ACCESOS] = 0;
        *nuevo = 1;
    }
    return n % Z80_ACCESOS;
}

/* Lo mismo para una E/S. El núcleo anuncia cada una con Z80_IO_AT justo antes de hacerla: `ciclo` es el de su ciclo de máquina, contado desde
 * que empieza la instrucción */
static inline int z80_tramos_turno_es(Z80Tramos *t, int ciclo, int *nuevo)
{
    Z80Paso *p = &t->paso;
    *nuevo = 0;
    if (p->no_cabe) return -1;
    p->es = (uint8_t)(p->van + 1);
    p->es_ciclo = (uint8_t)ciclo;
    return z80_tramos_turno(t, nuevo);
}

/* Lo que de verdad toca escribir ahora. nucleos/z80 hace al revés las dos escrituras de EX (SP),HL, y el chip empieza por el byte alto: si el tramo
 * se acaba entre las dos, se nota */
static inline void z80_tramos_orden(const Z80Tramos *t, uint16_t *a, uint8_t *v)
{
    const Z80Paso *p = &t->paso;
    const Z80 *z = &p->antes;
    const int prefijo = p->leido[0] == 0xDD || p->leido[0] == 0xFD, alto = p->van == prefijo + 4;
    if (p->tipo != Z80_ES_INSTRUCCION || p->leido[prefijo] != 0xE3) return;
    const uint16_t hl = !prefijo ? (uint16_t)(z->h << 8 | z->l) : p->leido[0] == 0xDD ? z->ix : z->iy;
    *a = (uint16_t)(z->sp + alto);
    *v = (uint8_t)(alto ? hl >> 8 : hl);
}

/* Lo que hizo en este acceso le cambia algo a otra CPU: MAME corta el tramo ahí */
static inline void z80_tramos_cortar(Z80Tramos *t)
{
    if (t->acceso < t->fin) t->fin = t->acceso;
}

/* Dónde se para MAME si el tramo se acaba entre el último acceso que hizo la instrucción y el ciclo `sigue`: no parte un acceso (el de un código lo
 * hace en dos mitades), y los ciclos internos los cuenta de uno en uno. Deja en `tras` cuándo termina ese acceso */
static inline uint64_t z80_tramos_para(Z80Tramos *t, uint64_t sigue)
{
    const Z80Paso *p = &t->paso;
    const int entra = p->tipo == Z80_ES_NMI || p->tipo == Z80_ES_IRQ, n = p->van;
    const uint8_t b0 = p->leido[0];
    if (entra) t->tras = n ? z80_tramos_ciclo(t, n - 1) + 3 : sigue;
    else {                              /* un HALT lee códigos aunque no les haga caso */
        const int codigo = n < 2 || (n == 2 && (b0 == 0xCB || b0 == 0xDD || b0 == 0xED || b0 == 0xFD));
        const uint64_t c = n ? z80_tramos_ciclo(t, n - 1) : t->cyc;
        t->tras = c + (codigo || (p->es && n == p->es) ? 4 : 3);     /* el de E/S dura 4, como el de un código */
        if (codigo && t->fin <= c + 2) return c + 2;
    }
    if (t->fin <= t->tras) return t->tras;
    return t->fin < sigue ? t->fin : sigue;
}

/* Las líneas. La NMI se atiende cuando sube */
static inline void z80_tramos_nmi(Z80Tramos *t, int estado)
{
    if (estado && !t->nmi) t->nmi_pide = 1;
    t->nmi = (uint8_t)(estado != 0);
}

/* Corre un tramo de `ciclos` desde `desde` y dice cuántos corrió. Si `desde` no es donde terminó el anterior, entre tanto estuvo parada y sigue donde
 * iba. t->cyc puede ir por delante: los ciclos internos del final de una instrucción aquí ya pasaron */
static inline uint32_t z80_tramos_correr(struct Z80_HOST *g, Z80Tramos *t, uint64_t desde, uint32_t ciclos)
{
    Z80Paso *p = &t->paso;
    uint64_t hasta = 0;
    t->cyc += desde - t->hasta;
    t->tras += desde - t->hasta;
    t->fin = desde + ciclos;
    if (!p->a_medias && t->cyc >= t->fin && t->tras > t->fin) hasta = t->tras;  /* le falta media lectura de un código */
    while (p->a_medias || t->cyc < t->fin) {
        if (!p->a_medias) {             /* las líneas las mira al empezar cada instrucción */
            Z80 *z = &t->cpu;
            z->irq = t->irq;
            z->nmi |= t->nmi_pide;
            t->nmi_pide = 0;
            p->tipo = z->nmi ? Z80_ES_NMI : z->irq && z->iff1 && !z->ei ? Z80_ES_IRQ : z->halted ? Z80_ES_HALT : Z80_ES_INSTRUCCION;
            p->antes = *z;
            p->hechos = p->es = 0;
        }
        p->van = p->otra_vez = p->no_cabe = 0;
        const uint64_t termina = t->cyc + (uint64_t)z80_step(g, &t->cpu);
        p->a_medias = p->no_cabe;
        if (p->a_medias) {
            hasta = z80_tramos_para(t, z80_tramos_ciclo(t, p->van));
            t->cpu = p->antes;
            break;
        }
        if (termina >= t->fin) hasta = z80_tramos_para(t, termina);
        t->cyc = termina;
    }
    t->hasta = hasta ? hasta : t->fin;
    return (uint32_t)(t->hasta - desde);
}

/* El reset del chip: los registros que no toca siguen como estaban. `desde`: los ciclos que lleva, en marcha o parada */
static inline void z80_tramos_reiniciar(Z80Tramos *t, uint64_t desde)
{
    Z80 *z = &t->cpu;
    const Z80 antes = *z;
    z80_reset(z);
    z->a = antes.a;
    z->f = antes.f;
    z->b = antes.b;
    z->c = antes.c;
    z->d = antes.d;
    z->e = antes.e;
    z->h = antes.h;
    z->l = antes.l;
    z->af_ = antes.af_;
    z->bc_ = antes.bc_;
    z->de_ = antes.de_;
    z->hl_ = antes.hl_;
    z->ix = antes.ix;
    z->iy = antes.iy;
    z->sp = antes.sp;
    t->nmi_pide = 0;
    t->paso = (Z80Paso){ .tipo = Z80_ES_INSTRUCCION };
    t->cyc = t->hasta = t->tras = desde;
}

/* Al darle corriente: la estructura ya viene en cero, y lo que el chip deja sin definir va como en MAME */
static inline void z80_tramos_encender(Z80Tramos *t)
{
    t->cpu.f = 0x40;
    t->cpu.ix = t->cpu.iy = 0xFFFF;
    t->paso.tipo = Z80_ES_INSTRUCCION;
}

#endif
