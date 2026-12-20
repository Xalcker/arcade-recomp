/*
 * TMNT2 (Teenage Mutant Ninja Turtles: Turtles in Time, Konami 1991): estado de la placa que ve el 68000. El núcleo común
 * (nucleos/m68k) lo toma por M68K_HOST_HEADER (m68k_host.h). Mapa según MAME 0.289 (tmnt2_main_map, en
 * src/mame/konami/tmnt2.cpp); está resumido en la ficha (juegos/tmnt2/ficha.md).
 *
 * G1 (CPU y ROM): la ROM del 68000, su RAM de trabajo y el bus. Lo demás del mapa (paleta, sprites, entradas, EEPROM,
 * perro guardián, el chip de protección, el sonido y el vídeo) es de G2 en adelante: hoy esas direcciones no tienen
 * dispositivo y se cuentan en `unmapped`.
 */
#ifndef TMNT2_H
#define TMNT2_H

#include <stddef.h>
#include <stdint.h>

#include "m68k.h"
#include "metrica.h"

typedef uint8_t  u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;

/* Vectores de excepción del 68000 (índices en la tabla de 0x000000). El núcleo los usa, así que los define la placa. En
 * este arcade, VEC_AUTO1 + 3 es el nivel 4: la IRQ del K052109 (MAME: irq_handler -> M68K_IRQ_4). */
enum {
    VEC_SSP = 0, VEC_RESET = 1, VEC_BUS = 2, VEC_ADDRESS = 3, VEC_ILLEGAL = 4, VEC_ZERODIV = 5,
    VEC_CHK = 6, VEC_TRAPV = 7, VEC_PRIV = 8, VEC_TRACE = 9, VEC_LINEA = 10, VEC_LINEF = 11,
    VEC_SPURIOUS = 24, VEC_AUTO1 = 25,  /* nivel n: VEC_AUTO1 + n - 1 */
    VEC_TRAP0 = 32, VEC_COUNT = 64
};

/* Programa del 68000: la ventana de ROM es 0x000000-0x0FFFFF (MAME: map(0x000000, 0x0fffff).rom() y ROM_REGION de
 * 0x100000), pero los cuatro archivos de 128 KB solo llenan 0x000000-0x07FFFF; el resto se lee como 0 (medido en MAME). */
#define TMNT2_ROM_TAM    0x100000u
#define TMNT2_ROM_DATOS  0x080000u
/* RAM principal: 0x104000-0x107FFF */
#define TMNT2_RAM_BASE   0x104000u
#define TMNT2_RAM_TAM    0x4000u
/* Programa del Z80 (063b01.2f, 64 KB) y muestras del K053260 (063b06.1d, 2 MB) */
#define TMNT2_ZROM_TAM       0x10000u
#define TMNT2_KMUESTRAS_TAM  0x200000u

/* Tiempo del arcade (MAME: 68000 a 32 MHz / 2 = 16 MHz; pantalla de 384 x 264 píxeles a 6 MHz) */
#define TMNT2_RELOJ_68000  16000000u

typedef struct Tmnt2 {
    M68k cpu;                   /* registros del 68000 */
    u64  cyc;                   /* ciclos del 68000 desde el reset */
    void *jb;                   /* jmp_buf del paso actual (el error de dirección vuelve ahí) */
    u32  exc_count[VEC_COUNT];  /* excepciones atendidas por vector (estadística) */
    u32 *trace;                 /* NULL: sin traza de código */
    u8   rom[TMNT2_ROM_TAM];    /* programa, en el orden del bus (big-endian) */
    u8   ram[TMNT2_RAM_TAM];    /* RAM principal */
    u8   zrom[TMNT2_ZROM_TAM];  /* programa del Z80 (G5) */
    u8   kmuestras[TMNT2_KMUESTRAS_TAM];   /* muestras del K053260 (G5) */
    u32  unmapped;              /* accesos a direcciones sin dispositivo (se cuentan, no se atienden) */
    u32  ult_sin_dispositivo;   /* última dirección de esos accesos (para diagnóstico) */
} Tmnt2;

/* Las esperas no cambian nada: el bus ya cuenta sus 4 ciclos por acceso */
static inline void m68k_idle(Tmnt2 *g, uint32_t n) { g->cyc += n; }

/* Encendido: deja la placa en limpio (la ROM, el sonido y las muestras ya cargados no se tocan) y hace el reset del 68000 */
void tmnt2_encender(Tmnt2 *g);

#endif
