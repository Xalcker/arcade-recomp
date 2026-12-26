/*
 * Lo que el código generado por nucleos/m6809_gen necesita para correr en una placa. Es lo que z80_placa.h es para el Z80.
 *
 * Lo incluye el <prefijo>_recomp.h de la placa (en el chasis, por medio de planificador_recomp.h), después de definir:
 *
 *   M6809_PLACA_DESPUES(g)      lo que la placa hace tras cada instrucción, lo mismo que con el intérprete. Distinto de 0 al terminar el
 *                               cuadro. El PC ya es el de la instrucción que sigue;
 *   M6809_PLACA_REINICIO(g)     solo si la placa puede reiniciar la CPU ahí (su perro guardián): el campo que lo dice.
 *
 * El despachador, m6809_nativo, es el de toda la familia (nucleos/familia6809/familia6809_recomp.h). El código generado vuelve a él si hay algo
 * que atender, si la CPU se paró (SYNC, CWAI) y si la placa dijo en cpu.cambio que la instrucción cambió el banco.
 */
#ifndef M6809_PLACA_H
#define M6809_PLACA_H

#include "m6809_correr.h"
#include "m6809_ops.h"

#ifndef M6809_PLACA_DESPUES
#error "define M6809_PLACA_DESPUES(g) antes de incluir m6809_placa.h"
#endif

/* ¿Hay que volver al despachador? El cambio de banco se olvida aquí */
static inline int m6809_sale(M6809 *k)
{
    const int cambio = k->cambio;
    k->cambio = 0;
    return cambio | k->espera;
}

#define F6809_R(n) m6809_##n
#define F6809_R_FN M6809RecompFn
#define F6809_R_HOST struct M6809_HOST
#define F6809_R_SIN_ROM M9_SIN_ROM
#define F6809_R_EMPIEZA(k) 1
#define F6809_R_SALE(k) m6809_sale(k)
#define F6809_R_DESPUES(g) M6809_PLACA_DESPUES(g)
#ifdef M6809_PLACA_REINICIO
#define F6809_R_REINICIO(g) M6809_PLACA_REINICIO(g)
#endif
#include "../familia6809/familia6809_recomp.h"

/* Una instrucción generada: M6809_INI(largo, la que sigue), lo que hace y M6809_FIN */
#define M6809_INI(largo, sig) antes = g->cyc; k->pc = (sig); g->cyc += (largo)
#define M6809_FIN do { const int r_ = m6809_tras_instruccion(g, antes); if (__builtin_expect(r_, 0)) return r_; } while (0)

#endif
