/*
 * El 68000 como CPU principal (ver cpu.h): lo que piden el planificador y run.c, sobre nucleos/m68k.
 *
 * La placa lleva en su estructura cpu (M68k), cyc, jb, trace, exc_count, met_c0 y los tres campos de m68k_tiempo.h. Si define
 * PLAN_SIN_TIEMPOS_DE_MAME (planificador.h), no lleva esos tres: las IRQ se ven al acabar la instrucción en la que se piden.
 */
#ifndef CPU_68000_H
#define CPU_68000_H

#include <stdio.h>
#include <string.h>

#include "bus.h"
#include "m68k.h"

#define CPU_NOMBRE "68000"

/* --- Para el planificador --- */

/* La función de planificador.c que la CPU llama al atender una IRQ */
#define CPU_AL_ATENDER m68k_int_ack

/* El ciclo en que empieza la lectura que está en curso: el núcleo cuenta los 4 del bus antes de hacerla */
static inline uint64_t cpu_ciclo_lectura(const struct PLACA *g) { return g->cyc - 4u; }

#ifdef PLAN_SIN_TIEMPOS_DE_MAME

/* Lo más que cpu_tiempo_* suma a cyc tras una instrucción */
#define CPU_AJUSTE_MAX 0u
/* Tras cada instrucción: que el planificador ya sabe que no decide nada, o que hay que mirar (`entrada`: no fue una instrucción
 * sino la entrada a una IRQ) */
static inline void cpu_tiempo_seguir(struct PLACA *g) { (void)g; }
static inline void cpu_tiempo_anotar(struct PLACA *g, int entrada) { (void)g; (void)entrada; }
/* ¿Ve la CPU, al terminar esta instrucción, una IRQ pedida en ese ciclo? */
static inline int cpu_ve_irq(const struct PLACA *g, uint64_t ciclo) { (void)g; (void)ciclo; return 1; }
/* Al atender una IRQ: deja cyc como lo tendría MAME y devuelve el ciclo en que termina el reconocimiento */
static inline uint64_t cpu_reconocer(struct PLACA *g) { return g->cyc; }
/* El reset, y al encender la fase de los ciclos con el vídeo */
static inline void cpu_reiniciar(struct PLACA *g) { m68k_reset(g); }
static inline void cpu_poner_en_fase(struct PLACA *g) { (void)g; }
static inline int cpu_tiempo_distinto(const struct PLACA *a, const struct PLACA *b) { (void)a; (void)b; return 0; }

#else

#include "m68k_tiempo.h"

#define CPU_AJUSTE_MAX M68K_AJUSTE_MAX
static inline void cpu_tiempo_seguir(struct PLACA *g) { m68k_tiempo_seguir(g); }
static inline void cpu_tiempo_anotar(struct PLACA *g, int entrada) { m68k_tiempo_anotar(g, entrada); }

/* El 68000 decide si atiende una IRQ antes de terminar la instrucción (nucleos/m68k_irq): la que llega después espera a la
 * siguiente. Parado en STOP la ve al momento */
static inline int cpu_ve_irq(const struct PLACA *g, uint64_t ciclo) { return g->cpu.stopped || g->irq_hasta >= ciclo; }

/* La entrada por autovector espera al reloj E */
static inline uint64_t cpu_reconocer(struct PLACA *g)
{
    const uint64_t fin_iack = m68k_reloj_e(g->cyc);
    g->cyc = m68k_ciclo_tras_iack(fin_iack);
    return fin_iack;
}

static inline void cpu_reiniciar(struct PLACA *g)
{
    m68k_reset(g);
    g->irq_hasta = 0;
    m68k_tiempo_empezar(g);
}

/* La fase de MAME con el vblank y con el reloj E */
static inline void cpu_poner_en_fase(struct PLACA *g)
{
    g->cyc = M68K_CICLO_INICIAL;
    g->irq_hasta = 0;
    m68k_tiempo_empezar(g);
}

static inline int cpu_tiempo_distinto(const struct PLACA *a, const struct PLACA *b)
{
    return a->ins_ini != b->ins_ini || a->ins_op != b->ins_op || a->irq_hasta != b->irq_hasta;
}

#endif

/* Lo que se limpia al encender, antes del reset */
static inline void cpu_limpiar(struct PLACA *g)
{
    memset(g->exc_count, 0, sizeof g->exc_count);
    g->jb = NULL;
    g->met_c0 = 0;
}

/* La IRQ que ve la CPU: su nivel, o 0 */
static inline void cpu_poner_irq(struct PLACA *g, int nivel) { g->cpu.ipl = (uint8_t)nivel; }

/* Corre con el intérprete hasta que `despues`, que va tras cada instrucción, devuelva 1 */
static inline void cpu_correr(struct PLACA *g, int (*despues)(struct PLACA *g)) { m68k_run(g, despues); }

/* --- Para run.c --- */

static inline uint32_t cpu_pc(const struct PLACA *g) { return g->cpu.pc & 0xFFFFFFu; }

/* ¿Se detuvo para siempre? (el doble error de bus) */
static inline int cpu_detenida(const struct PLACA *g) { return g->cpu.halted != 0; }

/* Una instrucción con el intérprete, sin planificador */
static inline void cpu_paso(struct PLACA *g) { m68k_step(g); }

/* Lo que lee por el bus */
static inline unsigned cpu_leer8(struct PLACA *g, uint32_t a) { return m68k_rd8(g, a); }
static inline unsigned cpu_leer16(struct PLACA *g, uint32_t a) { return m68k_rd16(g, a); }

/* NULL, o qué está mal en el mapa de la placa */
static inline const char *cpu_mapa_error(void) { return bus_error(&m68k_mapa); }

/* Qué registro difiere entre las dos corridas de --mode validate, o NULL */
static inline const char *cpu_comparar(const struct PLACA *a, const struct PLACA *b)
{
    if (memcmp(a->cpu.d, b->cpu.d, sizeof a->cpu.d) || memcmp(a->cpu.a, b->cpu.a, sizeof a->cpu.a) || a->cpu.osp != b->cpu.osp)
        return "registros";
    if (a->cpu.pc != b->cpu.pc || m68k_get_sr(&a->cpu) != m68k_get_sr(&b->cpu)) return "PC o SR";
    if (a->cpu.ipl != b->cpu.ipl || a->cpu.stopped != b->cpu.stopped || a->cpu.halted != b->cpu.halted)
        return "IRQ pendiente o CPU detenido";
    return memcmp(a->exc_count, b->exc_count, sizeof a->exc_count) ? "excepciones" : NULL;
}

/* Sus registros, para la línea del resumen y la del reset: «PC=... SR=... detenido=0» y «PC=... con SSP=...» */
static inline void cpu_decir(const struct PLACA *g, char *dst, size_t n)
{
    snprintf(dst, n, "PC=%06X SR=%04X detenido=%d", (unsigned)cpu_pc(g), (unsigned)m68k_get_sr(&g->cpu), g->cpu.halted);
}
static inline void cpu_decir_reset(const struct PLACA *g, char *dst, size_t n)
{
    snprintf(dst, n, "PC=%06X con SSP=%06X", (unsigned)cpu_pc(g), (unsigned)(g->cpu.a[7] & 0xFFFFFFu));
}

/* Dice las excepciones que no se esperan de un juego que anda (ni las IRQ de esos niveles ni los TRAP) y las cuenta */
static inline unsigned long cpu_excepciones_raras(const struct PLACA *g, const char *set, unsigned niveles)
{
    unsigned long raras = 0;
    for (int v = 0; v < VEC_COUNT; v++) {
        const int nivel = v - VEC_AUTO1 + 1;
        if (!g->exc_count[v] || (nivel >= 1 && nivel <= 7 && niveles >> nivel & 1u) || (v >= VEC_TRAP0 && v < VEC_TRAP0 + 16))
            continue;
        printf("%s: excepciones vector %d: %lu\n", set, v, (unsigned long)g->exc_count[v]);
        raras += g->exc_count[v];
    }
    return raras;
}

/* Sus pilas, para --pila: cuál usa ahora y por dónde va, y cómo se dice por dónde anduvieron. Aquí, [0] es la de usuario y [1],
 * la de supervisor */
#define CPU_PILAS 2
static inline uint32_t cpu_pila(const struct PLACA *g, int *cual)
{
    *cual = g->cpu.s ? 1 : 0;
    return g->cpu.a[7] & 0xFFFFFFu;
}
static inline void cpu_decir_pilas(const char *set, const uint32_t min[CPU_PILAS], const uint32_t max[CPU_PILAS])
{
    printf("%s: pilas: supervisor %06X-%06X, usuario %06X-%06X\n", set, (unsigned)min[1], (unsigned)max[1], (unsigned)min[0],
           (unsigned)max[0]);
}

/* El PC que la CPU acaba de apilar al entrar en una IRQ: en la pila está el SR, y detrás el PC. `ram` empieza en `base` y mide
 * `tam`, que es potencia de 2 */
static inline uint32_t cpu_pc_apilado(const struct PLACA *g, const uint8_t *ram, uint32_t base, uint32_t tam)
{
    uint32_t pc = 0;
    for (uint32_t i = 2; i < 6; i++) pc = pc << 8 | ram[(g->cpu.a[7] + i - base) & (tam - 1u)];
    return pc & 0xFFFFFFu;
}

/* Ese PC, visto desde CPU_AL_ATENDER */
static inline uint32_t cpu_pc_interrumpido(const struct PLACA *g) { return cpu_pc(g); }

/* Lo menos que mide una instrucción en bytes: la traza lleva una entrada por cada uno de esos tramos de la ROM */
#define CPU_INS_MIN 2

#endif
