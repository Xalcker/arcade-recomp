/*
 * La CPU Konami como CPU principal de una placa: el bucle que la corre, igual con el intérprete que con el código recompilado. Es lo que
 * z80_correr.h es para el Z80.
 *
 * El konami_host.h de la placa define KONAMI_HOST (su estructura) y KONAMI_HOST_HEADER (su cabecera). De la estructura usa cpu (Konami),
 * cyc y trace: NULL, o una casilla por byte de rom.
 */
#ifndef KONAMI_CORRER_H
#define KONAMI_CORRER_H

#include "konami.h"
#include KONAMI_HOST_HEADER

#include "metrica.h"

#define KON_RARO(x) __builtin_expect(!!(x), 0)
#define KON_SIN_ROM 0xFFFFFFFFu

/* Dónde está en rom el código que la CPU ve en esa dirección, con el banco de ahora; KON_SIN_ROM si no es ROM. La define la placa */
uint32_t konami_en_rom(const struct KONAMI_HOST *g, uint16_t pc);

#ifdef KONAMI_OMITIR
int konami_omitir(struct KONAMI_HOST *g, uint32_t donde);       /* ver konami_placa.h */
#endif

/* La CPU acaba de atender una IRQ: el PC de vuelta ya está en la pila, cpu.pc es el del manejador y cyc cuenta la entrada. La define el
 * chasis (placas/comun/src/planificador.c). nivel: KON_LA_IRQ o KON_LA_FIRQ */
void konami_int_ack(struct KONAMI_HOST *g, int nivel);

/* ¿Hay algo que atender antes de la siguiente instrucción? Es la misma regla que konami_entrar */
static inline int konami_por_atender(const Konami *k)
{
    return !k->bloque && ((k->nmi && k->lds) || (k->firq && !(k->cc & KON_F)) || (k->irq && !(k->cc & KON_I)));
}

/* Atiende la NMI, la FIRQ o la IRQ. 0 si toca ejecutar una instrucción */
static inline int konami_atender(struct KONAMI_HOST *g)
{
    if (!KON_RARO(konami_por_atender(&g->cpu))) return 0;
    const uint64_t antes = g->cyc;
    const int cual = konami_entrar(g);
    METRICA(g, irq, g->cyc - antes);
    if (cual != KON_LA_NMI) konami_int_ack(g, cual);
    return 1;
}

/* Una instrucción con el intérprete, sin mirar las IRQ */
static inline void konami_paso(struct KONAMI_HOST *g)
{
    const uint32_t donde = konami_en_rom(g, g->cpu.pc);
    const uint64_t antes = g->cyc;
    const int empieza = !g->cpu.bloque;
    if (g->trace && donde != KON_SIN_ROM && !g->trace[donde]) g->trace[donde] = 0x80000000u | donde;
#ifdef KONAMI_OMITIR
    if (KON_RARO(konami_omitir(g, donde))) konami_saltar(g);
    else
#endif
    konami_interpretar(g);
    if ((const void *)g != metrica_de) return;
    metrica.ins_int += (unsigned)empieza;
    if (donde != KON_SIN_ROM) metrica.rom += g->cyc - antes;
    else metrica.ram += g->cyc - antes;
}

/* Corre hasta que `despues`, que va tras cada instrucción (y tras cada elemento de un bloque) y tras cada entrada a una IRQ, devuelva 1.
 * `nativo`: NULL, o quien corre el código recompilado (konami_nativo, en konami_placa.h). Devuelve 0 si no tiene esa instrucción, y
 * entonces la hace el intérprete; 1 si corrió y 2 si además terminó, y en los dos casos ya llamó a `despues` tras cada instrucción */
static inline void konami_correr(struct KONAMI_HOST *g, int (*despues)(struct KONAMI_HOST *g), int (*nativo)(struct KONAMI_HOST *g))
{
    for (;;) {
        if (!konami_atender(g)) {
            const int r = nativo ? nativo(g) : 0;
            if (r == 2) return;
            if (r) continue;
            konami_paso(g);
        }
        if (despues(g)) return;
    }
}

#endif
