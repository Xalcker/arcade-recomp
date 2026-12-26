/* Una placa inventada con lo mínimo que piden el planificador y el run común: 4 KB de ROM, 4 KB de RAM, un puerto y un perro
 * guardián. La usan placa.c (test_run.py) y las pruebas del planificador (test_planificador*.c). Lleva un 68000 o, con PLACA_CPU_Z80,
 * PLACA_CPU_KONAMI o PLACA_CPU_M6809, una de esas */
#ifndef PLACA_H
#define PLACA_H

#include <stdint.h>

#include "cpu.h"
#include "metrica.h"

typedef uint8_t  u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;

#include "planificador.h"

#if !defined(PLACA_CPU_Z80) && !defined(PLACA_CPU_KONAMI) && !defined(PLACA_CPU_M6809)
#define CON_68000
#include "m68k_vectores.h"
#endif

typedef struct Prueba {
#if defined(PLACA_CPU_KONAMI)
    Konami cpu;
#elif defined(PLACA_CPU_M6809)
    M6809 cpu;
#elif defined(PLACA_CPU_Z80)
    Z80  cpu;
    u8   vector;                /* el byte del bus al atender la INT */
#else
    M68k cpu;
    void *jb;
    u32  exc_count[VEC_COUNT];
    u64  ins_ini;               /* m68k_tiempo.h */
    u16  ins_op;
    u64  irq_hasta;
    u64  met_c0;                /* m68k_placa.h */
#endif
    u64  cyc, cuadros;
    u32 *trace;
    u32  unmapped, ult_sin_dispositivo;
    Planificador plan;
    u16  mando;                 /* lo que se lee en el puerto */
    u8   nv[4];
    u8   interruptor;
    u64  aud_n, aud_leidas;     /* 100 muestras por cuadro */
    void (*al_leer_vector)(struct Prueba *g, int nivel);
    u8   rom[0x1000];
    u8   ram[0x1000];
} Prueba;

#ifdef CON_68000
static inline void m68k_idle(Prueba *g, uint32_t n) { g->cyc += n; }
#endif

#endif
