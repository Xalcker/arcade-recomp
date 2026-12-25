/* Una placa inventada con lo mínimo que piden el planificador y el run común: 4 KB de ROM, 4 KB de RAM, un puerto y un perro
 * guardián. La usan placa.c (test_run.py) y test_planificador.c */
#ifndef PLACA_H
#define PLACA_H

#include <stdint.h>

#include "m68k.h"
#include "m68k_vectores.h"
#include "metrica.h"

typedef uint8_t  u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;

/* test_planificador.c se compila también con las dos opciones de planificador.h */
#ifdef PRUEBA_CON_OPCIONES
#define PLAN_SIN_TIEMPOS_DE_MAME
#define PLAN_TRAS_INSTRUCCION(g) prueba_tras_instruccion(g)
void prueba_tras_instruccion(struct Prueba *g);
#endif
#include "planificador.h"

typedef struct Prueba {
    M68k cpu;
    u64  cyc, cuadros;
    void *jb;
    u32 *trace;
    u32  exc_count[VEC_COUNT];
    u32  unmapped, ult_sin_dispositivo;
    Planificador plan;
#ifndef PRUEBA_CON_OPCIONES
    u64  ins_ini;               /* m68k_tiempo.h */
    u16  ins_op;
    u64  irq_hasta;
#endif
    u64  met_c0;                /* m68k_placa.h */
    u16  mando;                 /* lo que se lee en 0x200000 */
    u8   nv[4];
    u8   interruptor;
    u64  aud_n, aud_leidas;     /* 100 muestras por cuadro */
    void (*al_leer_vector)(struct Prueba *g, int nivel);
    u8   rom[0x1000];
    u8   ram[0x1000];
} Prueba;

static inline void m68k_idle(Prueba *g, uint32_t n) { g->cyc += n; }

#endif
