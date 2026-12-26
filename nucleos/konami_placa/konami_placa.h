/*
 * Lo que el código generado por nucleos/konami_gen necesita para correr en una placa. Es lo que z80_placa.h es para el Z80.
 *
 * Lo incluye el <prefijo>_recomp.h de la placa (en el chasis, por medio de planificador_recomp.h), después de definir:
 *
 *   KONAMI_PLACA_DESPUES(g)     lo que la placa hace tras cada instrucción, lo mismo que con el intérprete. Distinto de 0 al terminar el
 *                               cuadro. El PC ya es el de la instrucción que sigue;
 *   KONAMI_PLACA_REINICIO(g)    solo si la placa puede reiniciar la CPU ahí (su perro guardián): el campo que lo dice.
 *
 * El código generado sale en cuanto hay una IRQ que atender: eso lo hace konami_correr, instrucción por instrucción y no por bloque, así
 * que las IRQ caen en la misma que con el intérprete.
 */
#ifndef KONAMI_PLACA_H
#define KONAMI_PLACA_H

#include "konami_correr.h"
#include "konami_ops.h"

#ifndef KONAMI_PLACA_DESPUES
#error "define KONAMI_PLACA_DESPUES(g) antes de incluir konami_placa.h"
#endif

/* Una función generada: corre desde cpu.pc. 1 si hay que volver al despachador, 2 si terminó el cuadro */
typedef int (*KonamiRecompFn)(struct KONAMI_HOST *g);

/* Tras una instrucción que empezó en el ciclo `antes`: la métrica, la placa al día y si hay que volver al despachador. 0: seguir */
static inline int konami_tras_instruccion(struct KONAMI_HOST *g, uint64_t antes)
{
    if ((const void *)g == metrica_de) {
        metrica.ins_nat += (unsigned)!g->cpu.bloque;
        metrica.nat += g->cyc - antes;
    }
#ifdef KONAMI_PLACA_REINICIO
    KONAMI_PLACA_REINICIO(g) = 0;
#endif
    if (KON_RARO(KONAMI_PLACA_DESPUES(g))) return 2;
#ifdef KONAMI_PLACA_REINICIO
    if (KON_RARO(KONAMI_PLACA_REINICIO(g))) return 1;
#endif
    return KON_RARO(konami_por_atender(&g->cpu));
}

/* Una instrucción generada: KONAMI_INI(largo, la que sigue), lo que hace y KONAMI_FIN */
#define KONAMI_INI(largo, sig) antes = g->cyc; k->pc = (sig); g->cyc += k->bloque ? 0u : (largo)
#define KONAMI_FIN do { const int r_ = konami_tras_instruccion(g, antes); if (KON_RARO(r_)) return r_; } while (0)

/* ¿Hay que saltarse la instrucción que está en ese lugar de la ROM? Es para los trucos de un juego (vidas, energía). El código generado
 * solo pregunta en los lugares que diga la placa (KonamiGenPlaca, ganchos) y ella define la función si dice alguno; konami_correr
 * pregunta en todos si la placa define KONAMI_OMITIR en su konami_host.h */
int konami_omitir(struct KONAMI_HOST *g, uint32_t donde);

/* Generado (dispatch.c): la función que tiene ese lugar de la ROM, o 0 */
KonamiRecompFn recomp_lookup(uint32_t donde);

/* El despachador, para konami_correr: busca la función del PC y la corre. Devuelve 0 si no ejecutó nada: entonces el intérprete hace una
 * instrucción, y la métrica anota por qué */
static inline int konami_nativo(struct KONAMI_HOST *g)
{
    const uint32_t donde = konami_en_rom(g, g->cpu.pc);
    const KonamiRecompFn f = donde != KON_SIN_ROM ? recomp_lookup(donde) : 0;
    if (f) return f(g);
    metrica_motivo(g, donde != KON_SIN_ROM ? MOTIVO_FALTA : MOTIVO_RAM, donde != KON_SIN_ROM ? donde : g->cpu.pc);
    return 0;
}

#endif
