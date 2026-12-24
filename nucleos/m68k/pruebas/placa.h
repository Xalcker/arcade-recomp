/*
 * La «placa» más pequeña que el núcleo común del 68000 acepta (lo que hacen kt2.h en placas/konami-tmnt2 y gen.h en GENRecomp): los tipos
 * cortos, los vectores de excepción, el estado con los campos que usa el núcleo (cpu, cyc, jb, exc_count y trace) y
 * m68k_idle en línea. El bus (m68k_fetch, m68k_rd8...) lo pone cada programa de prueba.
 * No forma parte del núcleo.
 */
#ifndef PLACA_H
#define PLACA_H

#include <stdint.h>

#include "m68k.h"
#include "metrica.h"

typedef uint8_t  u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;

/* Vectores de excepción (índices en la tabla de 0x000000); los define la placa porque el núcleo los usa */
enum {
    VEC_SSP = 0, VEC_RESET = 1, VEC_BUS = 2, VEC_ADDRESS = 3, VEC_ILLEGAL = 4, VEC_ZERODIV = 5,
    VEC_CHK = 6, VEC_TRAPV = 7, VEC_PRIV = 8, VEC_TRACE = 9, VEC_LINEA = 10, VEC_LINEF = 11,
    VEC_SPURIOUS = 24, VEC_AUTO1 = 25,  /* nivel n: VEC_AUTO1 + n - 1 */
    VEC_TRAP0 = 32, VEC_COUNT = 64
};

typedef struct Placa {
    M68k cpu;                   /* registros del 68000 */
    u64  cyc;                   /* ciclos del 68000 desde el reset */
    void *jb;                   /* jmp_buf del paso actual (el error de dirección vuelve ahí) */
    u32  exc_count[VEC_COUNT];  /* excepciones atendidas por vector */
    u32 *trace;                 /* NULL: sin traza de código */
} Placa;

/* Las esperas no cambian nada del bus: cada acceso ya cuenta sus 4 ciclos */
static inline void m68k_idle(Placa *g, uint32_t n) { g->cyc += n; }

#endif
