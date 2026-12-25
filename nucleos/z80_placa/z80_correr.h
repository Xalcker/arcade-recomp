/*
 * El Z80 como CPU principal de una placa: el bucle que lo corre, igual con el intérprete que con el código recompilado. Es lo que
 * m68k_run y m68k_run_hybrid son para el 68000. Cuando el Z80 es la CPU de sonido no hace falta: su placa llama a z80_step.
 *
 * El z80_host.h de la placa define Z80_HOST (su estructura) y Z80_HOST_HEADER (su cabecera). De la estructura usa cpu (Z80), cyc
 * (los ciclos T desde el encendido) y trace: NULL, o una casilla por byte del espacio de direcciones que llega hasta sizeof rom.
 *
 * cyc avanza al terminar cada instrucción: dentro de ella, la E/S lo ve en el ciclo en que empezó.
 */
#ifndef Z80_CORRER_H
#define Z80_CORRER_H

#include "z80.h"
#include Z80_HOST_HEADER

#include "bus_z80.h"
#include "metrica.h"

#define Z80_RARO(x) __builtin_expect(!!(x), 0)

/* La CPU acaba de atender una IRQ: el PC de vuelta ya está en la pila, z->pc es el del manejador y cyc cuenta la entrada. La define
 * el chasis (placas/comun/src/planificador.c). `nivel` es siempre 1: el Z80 tiene una sola línea INT */
void z80_int_ack(struct Z80_HOST *g, int nivel);

/* ¿El programa está en la ROM en esa dirección? */
static inline int z80_en_rom(uint16_t pc)
{
    uint16_t base;
    const BusZ80Rango *r = bus_z80_rango(&z80_mapa, pc, &base);
    return r && r->tipo == BUS_Z80_TIPO_ROM;
}

/* ¿Hay algo que atender antes de la siguiente instrucción? Es la misma regla que z80_service */
static inline int z80_por_atender(const Z80 *z) { return z->nmi | (z->irq & z->iff1 & (uint8_t)!z->ei) | z->halted; }

/* Atiende la NMI o la IRQ, o pasa 4 ciclos en HALT. 0 si toca ejecutar una instrucción */
static inline int z80_atender(struct Z80_HOST *g)
{
    Z80 *z = &g->cpu;
    if (!Z80_RARO(z80_por_atender(z))) return 0;
    const int nmi = z->nmi, irq = !nmi && z->irq && z->iff1 && !z->ei;
    const int t = z80_service(g, z);
    g->cyc += (uint64_t)t;
    if (nmi || irq) METRICA(g, irq, (unsigned)t);
    else METRICA(g, espera, (unsigned)t);
    if (irq) z80_int_ack(g, 1);
    return 1;
}

/* Una instrucción con el intérprete, sin mirar las IRQ */
static inline void z80_interpretar(struct Z80_HOST *g)
{
    Z80 *z = &g->cpu;
    const uint16_t pc = z->pc;
    if (g->trace && pc < sizeof g->rom && !g->trace[pc] && z80_en_rom(pc)) g->trace[pc] = 0x80000000u | pc;
    const int t = z80_step(g, z);
    g->cyc += (uint64_t)t;
    if ((const void *)g != metrica_de) return;
    metrica.ins_int++;
    if (z80_en_rom(pc)) metrica.rom += (unsigned)t;
    else metrica.ram += (unsigned)t;
}

/* Corre hasta que `despues`, que va tras cada instrucción y tras cada entrada a una IRQ, devuelva 1. `nativo`: NULL, o quien corre
 * el código recompilado (z80_nativo, en z80_placa.h). Devuelve 0 si no tiene esa instrucción, y entonces la hace el intérprete; 1 si
 * corrió y 2 si además terminó, y en los dos casos ya llamó a `despues` tras cada instrucción */
static inline void z80_correr(struct Z80_HOST *g, int (*despues)(struct Z80_HOST *g), int (*nativo)(struct Z80_HOST *g))
{
    for (;;) {
        if (!z80_atender(g)) {
            const int r = nativo ? nativo(g) : 0;
            if (r == 2) return;
            if (r) continue;
            z80_interpretar(g);
        }
        if (despues(g)) return;
    }
}

#endif
