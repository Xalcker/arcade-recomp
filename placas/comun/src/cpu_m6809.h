/*
 * El 6809 como CPU principal (ver cpu.h), sobre nucleos/m6809 y nucleos/m6809_placa. Lo que hace cada función está en cpu_familia6809.h, que
 * comparte con la CPU Konami.
 */
#ifndef CPU_M6809_H
#define CPU_M6809_H

#include <stdio.h>
#include <string.h>

#include "m6809_correr.h"

#ifdef M6809_ES_6309
#define CPU_NOMBRE "HD6309"
#else
#define CPU_NOMBRE "MC6809"
#endif

/* MAME da el reloj que entra al chip. El MC6809 y el HD6309 corren a la cuarta parte; los que acaban en E (MC6809E, HD6309E), a ese mismo, y
 * entonces el m6809_host.h de la placa define M6809_RELOJ_ENTRE como 1u */
#ifndef M6809_RELOJ_ENTRE
#define M6809_RELOJ_ENTRE 4u
#endif
#define CPU_RELOJ_ENTRE M6809_RELOJ_ENTRE

#define C6809(n) m6809_##n
#define C6809_TIPO M6809
#define C6809_K(n) M9_##n
#define C6809_ARRANQUE M9_ARRANQUE
#define C6809_PARADA(k) ((k)->espera != 0)
#define C6809_OTRO(x, y) ((x)->espera != (y)->espera || (x)->nmi_linea != (y)->nmi_linea)
#include "cpu_familia6809.h"

#endif
