/*
 * CPS1 (Capcom, 1988): la placa que comparten sf2, sf2ce, sf2hf y sfzch (CPS Changer). Aquí está lo que ve el 68000; el
 * núcleo común (nucleos/m68k) lo toma por M68K_HOST_HEADER (m68k_host.h). Mapa según MAME 0.289 (cps1.cpp, main_map):
 *
 *   0x000000-0x3FFFFF  ROM de programa (lo que no tiene chip se lee como 0)
 *   0x800000-0x8001FF  E/S, CPS-A, CPS-B y latches de sonido (G2)
 *   0x900000-0x92FFFF  RAM de vídeo (192 KiB)
 *   0xFF0000-0xFFFFFF  RAM de trabajo (64 KiB)
 *
 * Dos piratas (sf2m10 y sf2ceupl) tienen además RAM en 0xE00000-0xEFFFFF y en 0xFEFF00-0xFEFFFF, sin espejos (medido
 * en MAME).
 *
 * G1 (CPU y ROM): la ROM, la RAM y el bus. La E/S todavía no tiene lógica: se lee 0 y se cuenta como acceso sin
 * dispositivo.
 */
#ifndef CPS1_H
#define CPS1_H

#include <stddef.h>
#include <stdint.h>

#include "m68k.h"
#include "metrica.h"

typedef uint8_t  u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;

/* Vectores de excepción del 68000 (índices en la tabla de 0x000000). Los usa el núcleo, así que los define la placa. En
 * CPS1 la IRQ de vblank es la de nivel 2 (VEC_AUTO1 + 1). */
enum {
    VEC_SSP = 0, VEC_RESET = 1, VEC_BUS = 2, VEC_ADDRESS = 3, VEC_ILLEGAL = 4, VEC_ZERODIV = 5,
    VEC_CHK = 6, VEC_TRAPV = 7, VEC_PRIV = 8, VEC_TRACE = 9, VEC_LINEA = 10, VEC_LINEF = 11,
    VEC_SPURIOUS = 24, VEC_AUTO1 = 25,  /* nivel n: VEC_AUTO1 + n - 1 */
    VEC_TRAP0 = 32, VEC_COUNT = 64
};

/* Regiones de ROM con los tamaños de MAME. La de gráficos depende del juego (6 MiB en los SF2, 8 MiB en sfzch): se
 * reserva al cargar. */
#define CPS1_PROG_TAM     0x400000u
#define CPS1_Z80_TAM      0x18000u     /* 32 KiB fijos en 0 y los otros 32 KiB en 0x10000 (ROM_CONTINUE) */
#define CPS1_OKI_TAM      0x40000u

#define CPS1_RAM_BASE     0xFF0000u
#define CPS1_RAM_TAM      0x10000u
#define CPS1_VRAM_BASE    0x900000u
#define CPS1_VRAM_TAM     0x30000u
/* La RAM extra de algunos piratas, en un solo bloque: primero la de 0xE00000 y detrás la de 0xFEFF00 */
#define CPS1_EXT_BASE     0xE00000u
#define CPS1_EXT_TAM      0x100000u
#define CPS1_EXT2_BASE    0xFEFF00u
#define CPS1_EXT2_TAM     0x100u

typedef struct Cps1 {
    M68k cpu;                   /* registros del 68000 */
    u64  cyc;                   /* ciclos del 68000 desde el reset */
    void *jb;                   /* jmp_buf del paso actual (el error de dirección vuelve ahí) */
    u32  exc_count[VEC_COUNT];  /* excepciones atendidas por vector (estadística) */
    u32 *trace;                 /* NULL: sin traza de código */

    u8   rom[CPS1_PROG_TAM];    /* programa, en el orden del bus (big-endian) */
    u8   ram[CPS1_RAM_TAM];     /* RAM de trabajo */
    u8   vram[CPS1_VRAM_TAM];   /* RAM de vídeo */
    u8   zrom[CPS1_Z80_TAM];    /* programa del Z80 */
    u8   oki[CPS1_OKI_TAM];     /* muestras del OKI MSM6295 */
    u8  *gfx;                   /* gráficos (lo reserva el cargador; cps1_liberar lo suelta) */
    u32  gfx_tam;
    u8  *ext;                   /* RAM extra, o NULL si la placa del set no la tiene (también la reserva el cargador) */

    u32  unmapped;              /* accesos a direcciones sin dispositivo (se cuentan, no se atienden) */
    u32  ult_sin_dispositivo;   /* última dirección de esos accesos (para diagnóstico) */
} Cps1;

static inline void m68k_idle(Cps1 *g, uint32_t n) { g->cyc += n; }

#endif
