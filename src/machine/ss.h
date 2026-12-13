/*
 * Sunset Riders: estado de la placa que ve el 68000. El núcleo (src/cpu/m68k) lo toma por
 * M68K_HOST_HEADER (m68k_host.h). Mapa según MAME (ssriders_main_map, src/mame/konami/tmnt2.cpp).
 * En F1 solo está la ROM y la RAM principal; E/S, protección y vídeo llegan en F2 y F4.
 */
#ifndef SS_H
#define SS_H

#include <stddef.h>
#include <stdint.h>

#include "m68k.h"
#include "metrica.h"

typedef uint8_t  u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;

/* Vectores de excepción del 68000 (índices en la tabla de 0x000000). El núcleo los usa, así que los
 * define la placa, como en GENRecomp (gen/src/runtime/gen.h). En el arcade, VEC_AUTO1 + 3 es el nivel 4. */
enum {
    VEC_SSP = 0, VEC_RESET = 1, VEC_BUS = 2, VEC_ADDRESS = 3, VEC_ILLEGAL = 4, VEC_ZERODIV = 5,
    VEC_CHK = 6, VEC_TRAPV = 7, VEC_PRIV = 8, VEC_TRACE = 9, VEC_LINEA = 10, VEC_LINEF = 11,
    VEC_SPURIOUS = 24, VEC_AUTO1 = 25,  /* nivel n: VEC_AUTO1 + n - 1 */
    VEC_TRAP0 = 32, VEC_COUNT = 64
};

/* Programa del 68000: 0x000000-0x0BFFFF (768 KB, cuatro archivos entrelazados por byte) */
#define SS_ROM_SIZE 0xC0000u
/* RAM principal: 0x104000-0x107FFF */
#define SS_RAM_BASE 0x104000u
#define SS_RAM_SIZE 0x4000u

typedef struct Ss {
    M68k cpu;                   /* registros del 68000 */
    u64  cyc;                   /* ciclos del 68000 desde el reset */
    void *jb;                   /* jmp_buf del paso actual (el error de dirección vuelve ahí) */
    u32  exc_count[64];         /* excepciones atendidas por vector (estadística) */
    u32 *trace;                 /* NULL, o por palabra de ROM: 0 = no ejecutada; si no, $80000000 | dirección */
    u8   rom[SS_ROM_SIZE];      /* programa, en el orden del bus (big-endian) */
    u8   ram[SS_RAM_SIZE];      /* RAM principal */
    u32  unmapped;              /* accesos a direcciones sin dispositivo (en F1 se cuentan, no se atienden) */
} Ss;

/* Las esperas no cambian nada en F1: el bus ya cuenta sus 4 ciclos por acceso */
static inline void m68k_idle(Ss *g, uint32_t n) { g->cyc += n; }

/* Reset de la placa: el núcleo lee SSP y PC de los vectores 0 y 1 por el bus */
void ss_reset(Ss *g);

#endif
