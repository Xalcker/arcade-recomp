/* Una placa inventada con lo mínimo que pide el run común: 4 KB de ROM, 4 KB de RAM, un puerto y un perro guardián */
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

typedef struct Prueba {
    M68k cpu;
    u64  cyc, cuadros;
    void *jb;
    u32 *trace;
    u32  exc_count[VEC_COUNT];
    u32  unmapped, ult_sin_dispositivo;
    u16  mando;                 /* lo que se lee en 0x200000 */
    u8   nv[4];
    u8   interruptor;
    u8   atendida;              /* el nivel de la IRQ que la última instrucción empezó a atender */
    u64  aud_n, aud_leidas;     /* 100 muestras por cuadro */
    u8   rom[0x1000];
    u8   ram[0x1000];
} Prueba;

static inline void m68k_idle(Prueba *g, uint32_t n) { g->cyc += n; }

#endif
