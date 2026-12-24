/* Una placa de 64 KB de memoria y nada más, con los campos que piden nucleos/m68k y nucleos/m68k_placa */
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

typedef struct Placa {
    M68k cpu;
    u64  cyc;
    void *jb;
    u32  exc_count[VEC_COUNT];
    u32 *trace;
    u64  ins_ini;               /* m68k_tiempo.h */
    u16  ins_op;
    u64  irq_hasta;
    u64  met_c0;                /* m68k_placa.h */
    int  reinicio;
    u8   mem[0x10000];
} Placa;

static inline void m68k_idle(Placa *g, uint32_t n) { g->cyc += n; }

#endif
