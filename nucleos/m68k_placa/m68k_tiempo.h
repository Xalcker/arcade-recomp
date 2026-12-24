/*
 * Los tiempos del 68000 que MAME 0.289 tiene y nucleos/m68k no: lo que hace falta para que una IRQ se atienda en la misma
 * instrucción que en MAME. Se midieron con CPS1 (docs/ALTA-JUEGO.md, «G2 en la práctica»); una placa los usa si los necesita
 * (konami-tmnt2 no: cumple sus compuertas sin ellos).
 *
 *   - la IRQ por autovector espera al reloj E (m68k_reloj_e);
 *   - el 68000 decide si atiende una IRQ antes de terminar la instrucción (nucleos/m68k_irq);
 *   - ADDQ.L y SUBQ.L #q,An duran 8 ciclos, no 6.
 *
 * La placa lleva en su estructura tres campos, que van en su estado guardado:
 *
 *   u64 ins_ini;     ciclo en que empezó la instrucción que está por ejecutarse
 *   u16 ins_op;      su código
 *   u64 irq_hasta;   la última instrucción atiende una IRQ puesta en este ciclo o antes
 *
 * y llama a m68k_tiempo_empezar tras cada reset y a m68k_tiempo_anotar tras cada instrucción.
 */
#ifndef M68K_TIEMPO_H
#define M68K_TIEMPO_H

#include "m68k.h"
#include M68K_HOST_HEADER
#include "m68k_irq.h"

/* Los ciclos que m68k_reset cuenta de más: MAME empieza la primera instrucción en el ciclo 34 y el núcleo, en el 40 (el dato
 * del manual). La placa que quiera la fase de MAME con el vblank y con el reloj E pone cyc en este valor al encender */
#define M68K_CICLO_INICIAL 34u

/*
 * La entrada a una IRQ por autovector (VPA), para el m68k_int_ack de la placa. El reconocimiento espera al reloj E, la décima
 * parte del reloj del 68000. Según MAME 0.289 (medido; SF2Recomp, docs/DECISIONES.md D65) termina en el primer múltiplo de 10
 * ciclos a partir de inicio + 14, y el manejador empieza 35 después: la entrada dura de 49 a 58 ciclos, no los 44 que cuenta el
 * núcleo. En m68k_int_ack cyc todavía está en el inicio:
 *
 *   m68k_reloj_e           el ciclo en que termina el reconocimiento;
 *   m68k_ciclo_tras_iack   lo que hay que dejar en cyc para que, con los 44 del núcleo, el manejador empiece a su hora.
 */
static inline u64 m68k_reloj_e(u64 cyc) { return (cyc + 23u) / 10u * 10u; }
static inline u64 m68k_ciclo_tras_iack(u64 fin_iack) { return fin_iack + 35u - 44u; }

/* La próxima instrucción empieza ahora. Su código se lee de memoria y no de cpu.ir: así vale también para el código generado,
 * que no lleva la cola de prefetch */
static inline void m68k_tiempo_empezar(struct M68K_HOST *g)
{
    g->ins_ini = g->cyc;
    g->ins_op = m68k_peek16(g, g->cpu.pc);
}

/* ADDQ.L y SUBQ.L #q,An: MAME 0.289 y el manual cuentan 8 ciclos; el núcleo, 6 (lo que dan las SingleStepTests). Se suman los 2
 * que faltan (medido: sin ellos las IRQ se separan de MAME en pocos cuadros) */
#define M68K_AJUSTE_MAX 2u          /* lo más que m68k_tiempo_ajustar suma a cyc */
static inline void m68k_tiempo_ajustar(struct M68K_HOST *g)
{
    if ((g->ins_op & 0xF0F8) == 0x5088 && g->cyc - g->ins_ini == 6) g->cyc += M68K_AJUSTE_MAX;
}

/* Tras cada instrucción: su duración y hasta qué ciclo veía una IRQ. `entrada`: el paso no fue una instrucción sino la entrada
 * a una interrupción */
static inline void m68k_tiempo_anotar(struct M68K_HOST *g, int entrada)
{
    if (entrada) {
        g->irq_hasta = g->cyc;
    } else {
        m68k_tiempo_ajustar(g);
        g->irq_hasta = g->ins_ini + m68k_irq_punto(g->ins_op, (uint32_t)(g->cyc - g->ins_ini));
    }
    m68k_tiempo_empezar(g);
}

/* Lo mismo cuando la placa ya sabe que esta instrucción no decide ninguna IRQ: no calcula irq_hasta, que solo vale para la
 * última instrucción. Quien la use tiene que pasar por m68k_tiempo_anotar antes de volver a mirarlo o de guardar el estado */
static inline void m68k_tiempo_seguir(struct M68K_HOST *g)
{
    m68k_tiempo_ajustar(g);
    m68k_tiempo_empezar(g);
}

#endif
