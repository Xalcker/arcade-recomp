/*
 * Lo que el código generado por nucleos/konami_gen necesita para correr en una placa. Es lo que z80_placa.h es para el Z80.
 *
 * Lo incluye el <prefijo>_recomp.h de la placa (en el chasis, por medio de planificador_recomp.h), después de definir:
 *
 *   KONAMI_PLACA_DESPUES(g)     lo que la placa hace tras cada instrucción, lo mismo que con el intérprete. Distinto de 0 al terminar el
 *                               cuadro. El PC ya es el de la instrucción que sigue;
 *   KONAMI_PLACA_REINICIO(g)    solo si la placa puede reiniciar la CPU ahí (su perro guardián): el campo que lo dice.
 *
 * El despachador, konami_nativo, es el de toda la familia del 6809 (nucleos/familia6809/familia6809_recomp.h).
 */
#ifndef KONAMI_PLACA_H
#define KONAMI_PLACA_H

#include "konami_correr.h"
#include "konami_ops.h"

#ifndef KONAMI_PLACA_DESPUES
#error "define KONAMI_PLACA_DESPUES(g) antes de incluir konami_placa.h"
#endif

#define F6809_R(n) konami_##n
#define F6809_R_FN KonamiRecompFn
#define F6809_R_HOST struct KONAMI_HOST
#define F6809_R_SIN_ROM KON_SIN_ROM
#define F6809_R_EMPIEZA(k) (!(k)->bloque)
#define F6809_R_SALE(k) 0
#define F6809_R_DESPUES(g) KONAMI_PLACA_DESPUES(g)
#ifdef KONAMI_PLACA_REINICIO
#define F6809_R_REINICIO(g) KONAMI_PLACA_REINICIO(g)
#endif
#include "../familia6809/familia6809_recomp.h"

/* Una instrucción generada: KONAMI_INI(largo, la que sigue), lo que hace y KONAMI_FIN */
#define KONAMI_INI(largo, sig) antes = g->cyc; k->pc = (sig); g->cyc += k->bloque ? 0u : (largo)
#define KONAMI_FIN do { const int r_ = konami_tras_instruccion(g, antes); if (__builtin_expect(r_, 0)) return r_; } while (0)

#endif
