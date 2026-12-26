/*
 * El Z80 como CPU principal (ver cpu.h): lo mismo que cpu_68000.h, sobre nucleos/z80, nucleos/bus_z80 y nucleos/z80_placa.
 *
 * La placa lleva en su estructura cpu (Z80), cyc y trace. rom es su espacio de direcciones desde 0 hasta donde acaba su última ROM:
 * el byte de la dirección a está en rom[a], y lo que en medio no es ROM queda en 0. Para el planificador, la única línea INT del
 * Z80 es el nivel 1; el byte que pone la placa en el bus (el vector en IM 2) va en el Z80_INT_BUS de su z80_host.h.
 */
#ifndef CPU_Z80_H
#define CPU_Z80_H

#include <stdio.h>
#include <string.h>

#include "bus_z80.h"
#include "z80_correr.h"
#include "z80_escritura.h"

#define CPU_NOMBRE "Z80"

/* --- Para el planificador --- */

#define CPU_AL_ATENDER z80_int_ack

/* Lo que el 68000 define en su núcleo: los contadores de la métrica (metrica.h) */
#define CPU_DEFINIR METRICA_DEFINIR

/* El Z80 mira la línea INT al acabar cada instrucción, y sus tiempos son los que da nucleos/z80: no hay nada que ajustar */
#define CPU_AJUSTE_MAX 0u
static inline void cpu_tiempo_seguir(struct PLACA *g) { (void)g; }
static inline void cpu_tiempo_anotar(struct PLACA *g, int entrada) { (void)g; (void)entrada; }
static inline int cpu_ve_irq(const struct PLACA *g, uint64_t ciclo) { (void)g; (void)ciclo; return 1; }
static inline uint64_t cpu_reconocer(struct PLACA *g) { return g->cyc; }

/* El ciclo en que empieza la lectura de un dato que está en curso */
static inline uint64_t cpu_ciclo_lectura(const struct PLACA *g)
{
    const uint16_t pc = g->cpu.pc;
    return g->cyc + (uint64_t)z80_ciclo_lectura(bus_z80_ver(g, pc), bus_z80_ver(g, (uint16_t)(pc + 1)));
}

/* El reset del chip pone en 0 el PC, I, R y lo de las IRQ. Los demás registros siguen como estaban, también en MAME (medido) */
static inline void cpu_reiniciar(struct PLACA *g)
{
    Z80 *z = &g->cpu;
    const Z80 antes = *z;
    z80_reset(z);
    memcpy(&z->a, &antes.a, 8);
    z->af_ = antes.af_;
    z->bc_ = antes.bc_;
    z->de_ = antes.de_;
    z->hl_ = antes.hl_;
    z->ix = antes.ix;
    z->iy = antes.iy;
    z->sp = antes.sp;
}
static inline void cpu_poner_en_fase(struct PLACA *g) { (void)g; }
static inline int cpu_tiempo_distinto(const struct PLACA *a, const struct PLACA *b) { (void)a; (void)b; return 0; }

/* Al encender, lo que el chip deja sin definir va como en MAME 0.289: solo la bandera Z, e IX = IY = 0xFFFF. Se ve: hay programas que
 * apilan esos registros antes de escribirlos */
static inline void cpu_limpiar(struct PLACA *g)
{
    memset(&g->cpu, 0, sizeof g->cpu);
    g->cpu.f = 0x40;
    g->cpu.ix = g->cpu.iy = 0xFFFF;
}
static inline void cpu_poner_irq(struct PLACA *g, int nivel) { g->cpu.irq = nivel != 0; }
static inline void cpu_correr(struct PLACA *g, int (*despues)(struct PLACA *g)) { z80_correr(g, despues, NULL); }

/* --- Para run.c --- */

static inline uint32_t cpu_pc(const struct PLACA *g) { return g->cpu.pc; }

/* Nunca: de un HALT con las IRQ cerradas lo saca el perro guardián */
static inline int cpu_detenida(const struct PLACA *g) { (void)g; return 0; }

static inline void cpu_paso(struct PLACA *g) { if (!z80_atender(g)) z80_interpretar(g); }

static inline unsigned cpu_leer8(struct PLACA *g, uint32_t a) { return z80_read(g, (uint16_t)a); }
static inline unsigned cpu_leer16(struct PLACA *g, uint32_t a)
{
    const unsigned bajo = z80_read(g, (uint16_t)a);
    return bajo | (unsigned)z80_read(g, (uint16_t)(a + 1u)) << 8;
}

static inline const char *cpu_mapa_error(void)
{
    const char *e = bus_z80_error(&z80_mapa);
    return e ? e : bus_z80_error(&z80_puertos);
}

static inline const char *cpu_comparar(const struct PLACA *a, const struct PLACA *b)
{
    const Z80 *x = &a->cpu, *y = &b->cpu;
    if (memcmp(&x->a, &y->a, 8) || x->af_ != y->af_ || x->bc_ != y->bc_ || x->de_ != y->de_ || x->hl_ != y->hl_ || x->ix != y->ix ||
        x->iy != y->iy || x->sp != y->sp || x->wz != y->wz || x->i != y->i || x->r != y->r)
        return "registros";
    if (x->pc != y->pc) return "PC";
    if (x->iff1 != y->iff1 || x->iff2 != y->iff2 || x->im != y->im || x->ei != y->ei || x->q != y->q || x->p != y->p ||
        x->irq != y->irq || x->nmi != y->nmi || x->halted != y->halted)
        return "IRQ pendiente o HALT";
    return NULL;
}

static inline void cpu_decir(const struct PLACA *g, char *dst, size_t n)
{
    snprintf(dst, n, "PC=%04X SP=%04X IM=%d%s", g->cpu.pc, g->cpu.sp, g->cpu.im, g->cpu.halted ? " en HALT" : "");
}
static inline void cpu_decir_reset(const struct PLACA *g, char *dst, size_t n) { snprintf(dst, n, "PC=%04X", g->cpu.pc); }

/* El Z80 no tiene excepciones */
static inline unsigned long cpu_excepciones_raras(const struct PLACA *g, const char *set, unsigned niveles)
{
    (void)g;
    (void)set;
    (void)niveles;
    return 0;
}

#define CPU_PILAS 1
static inline uint32_t cpu_pila(const struct PLACA *g, int *cual)
{
    *cual = 0;
    return g->cpu.sp;
}
static inline void cpu_decir_pilas(const char *set, const uint32_t min[CPU_PILAS], const uint32_t max[CPU_PILAS])
{
    printf("%s: pila: %04X-%04X\n", set, (unsigned)min[0], (unsigned)max[0]);
}

/* El PC de la instrucción que la IRQ interrumpió. Al atenderla ya está en la pila */
static inline uint32_t cpu_pc_apilado(const struct PLACA *g, const uint8_t *ram, uint32_t base, uint32_t tam)
{
    const uint32_t i = g->cpu.sp - base;
    return (uint32_t)(ram[i & (tam - 1u)] | ram[(i + 1u) & (tam - 1u)] << 8);
}
static inline uint32_t cpu_pc_interrumpido(const struct PLACA *g)
{
    return (uint32_t)(bus_z80_ver(g, g->cpu.sp) | bus_z80_ver(g, (uint16_t)(g->cpu.sp + 1u)) << 8);
}

#define CPU_INS_MIN 1

#endif
