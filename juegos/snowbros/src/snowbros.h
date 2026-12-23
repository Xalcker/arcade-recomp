/*
 * Snow Bros - Nick & Tom (Toaplan 1990, placa Kaneko): estado de la placa que ve el 68000. El núcleo común (nucleos/m68k)
 * lo toma por M68K_HOST_HEADER (m68k_host.h). Mapa medido en MAME 0.289 (kaneko/snowbros.cpp) con un script de Lua; está
 * resumido en la ficha (juegos/snowbros/ficha.md).
 *
 * G1 (CPU y ROM): la ROM del 68000, su RAM de trabajo y el bus; lo que no tiene dispositivo se lee como 0.
 */
#ifndef SNOWBROS_H
#define SNOWBROS_H

#include <stddef.h>
#include <stdint.h>

#include "m68k.h"
#include "metrica.h"

typedef uint8_t  u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;

/* Vectores de excepción del 68000 (índices en la tabla de 0x000000). El núcleo los usa, así que los define la placa. Este
 * arcade usa las IRQ autovector de nivel 2, 3 y 4 (líneas 240, 128 y 32 del cuadro). */
enum {
    VEC_SSP = 0, VEC_RESET = 1, VEC_BUS = 2, VEC_ADDRESS = 3, VEC_ILLEGAL = 4, VEC_ZERODIV = 5,
    VEC_CHK = 6, VEC_TRAPV = 7, VEC_PRIV = 8, VEC_TRACE = 9, VEC_LINEA = 10, VEC_LINEF = 11,
    VEC_SPURIOUS = 24, VEC_AUTO1 = 25,  /* nivel n: VEC_AUTO1 + n - 1 */
    VEC_TRAP0 = 32, VEC_COUNT = 64
};

/* Programa del 68000: 0x000000-0x03FFFF, dos archivos de 128 KB entrelazados por byte */
#define SB_ROM_TAM      0x40000u
/* RAM de trabajo: 0x100000-0x103FFF */
#define SB_RAM_BASE     0x100000u
#define SB_RAM_TAM      0x4000u
/* Programa del Z80 (sbros-4.29, 32 KB) y gráficos de sprites (sbros-1.41, 512 KB) */
#define SB_ZROM_TAM     0x8000u
#define SB_GFX_TAM      0x80000u

typedef struct Snowbros {
    M68k cpu;                   /* registros del 68000 */
    u64  cyc;                   /* ciclos del 68000 desde el reset */
    void *jb;                   /* jmp_buf del paso actual (el error de dirección vuelve ahí) */
    u32  exc_count[VEC_COUNT];  /* excepciones atendidas por vector (estadística) */
    u32 *trace;                 /* NULL: sin traza de código */
    u8   ram[SB_RAM_TAM];       /* RAM de trabajo */
    u32  unmapped;              /* accesos a direcciones sin dispositivo (se cuentan, no se atienden) */
    u32  ult_sin_dispositivo;   /* última dirección de esos accesos (para diagnóstico) */

    /* Las ROM van al final: el estado guardado copia lo que hay antes */
    u8   rom[SB_ROM_TAM];       /* programa, en el orden del bus (big-endian) */
    u8   zrom[SB_ZROM_TAM];     /* programa del Z80 */
    u8   gfx[SB_GFX_TAM];       /* gráficos de sprites (8x8x4 empaquetado, los lee el vídeo en G4) */
} Snowbros;

/* Las esperas no cambian nada: el bus ya cuenta sus 4 ciclos por acceso */
static inline void m68k_idle(Snowbros *g, uint32_t n) { g->cyc += n; }

#endif
