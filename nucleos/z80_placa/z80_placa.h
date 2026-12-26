/*
 * Lo que el código generado por nucleos/z80_gen necesita para correr en una placa: las macros Z80RC_* que pide z80_recomp.h y el
 * despachador. Es lo que m68k_placa.h es para el 68000.
 *
 * Lo incluye el <prefijo>_recomp.h de la placa (en el chasis, por medio de planificador_recomp.h), después de definir:
 *
 *   Z80_PLACA_DESPUES(g)     lo que la placa hace tras cada instrucción, lo mismo que con el intérprete. Distinto de 0 al terminar
 *                            el cuadro. El PC ya es el de la instrucción que sigue;
 *   Z80_PLACA_REINICIO(g)    solo si la placa puede reiniciar el Z80 ahí (su perro guardián): el campo que lo dice.
 *
 * El código generado sale en cuanto hay una IRQ que atender, una NMI o un HALT: eso lo hace z80_correr, instrucción por instrucción
 * y no por bloque, así que las IRQ caen en la misma que con el intérprete.
 */
#ifndef Z80_PLACA_H
#define Z80_PLACA_H

#include "z80_correr.h"

#ifndef Z80_PLACA_DESPUES
#error "define Z80_PLACA_DESPUES(g) antes de incluir z80_placa.h"
#endif

/* Tras una instrucción de `t` ciclos: el reloj, la métrica, la placa al día y si hay que volver al despachador. 0: seguir; si no,
 * lo que devuelve la función generada */
static inline int z80_tras_instruccion(struct Z80_HOST *g, int t)
{
    g->cyc += (uint64_t)t;
    if ((const void *)g == metrica_de) {
        metrica.ins_nat++;
        metrica.nat += (unsigned)t;
    }
#ifdef Z80_PLACA_REINICIO
    Z80_PLACA_REINICIO(g) = 0;
#endif
    if (Z80_RARO(Z80_PLACA_DESPUES(g))) return 2;
#ifdef Z80_PLACA_REINICIO
    if (Z80_RARO(Z80_PLACA_REINICIO(g))) return 1;
#endif
    return 0;
}

#define Z80RC_CPU(g) (&(g)->cpu)
#define Z80RC_BEFORE(pc_) do { if (Z80_RARO(z80_por_atender(z))) return r; } while (0)
#define Z80RC_AFTER(pc0_, t_) do { const int r_ = z80_tras_instruccion(g, (t_)); if (Z80_RARO(r_)) return r_; } while (0)

/* Solo en las rutinas que el programa arma en RAM: el byte que hay hoy en esa dirección */
#define Z80RC_BYTE(a_) bus_z80_ver(g, (uint16_t)(a_))

/* Generado (dispatch.c): la función que tiene el PC, o 0. La segunda, si está en la RAM */
Z80RecompFn recomp_lookup(uint16_t pc);
Z80RecompFn recomp_copia(const struct Z80_HOST *g, uint16_t pc);

/* El despachador, para z80_correr: busca la función del PC y la corre. Devuelve 0 si no ejecutó nada: entonces el intérprete hace
 * una instrucción, y la métrica anota por qué */
static inline int z80_nativo(struct Z80_HOST *g)
{
    const uint16_t pc = g->cpu.pc;
    Z80RecompFn f = recomp_lookup(pc);
    if (!f) f = recomp_copia(g, pc);
    const int r = f ? f(g, 0) : 0;
    if (!r) metrica_motivo(g, z80_en_rom(pc) ? MOTIVO_FALTA : MOTIVO_RAM, pc);
    return r;
}

#endif
