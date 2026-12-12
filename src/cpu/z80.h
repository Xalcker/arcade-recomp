/* Zilog Z80 (CPU de sonido). Intérprete portable. */
#ifndef Z80_H
#define Z80_H

#include <stdint.h>

typedef struct Z80 {
    uint8_t a, f, b, c, d, e, h, l;
    uint8_t a2, f2, b2, c2, d2, e2, h2, l2;
    uint16_t ix, iy, sp, pc;
    uint8_t i, r, iff1, iff2, im, halted;
    uint8_t ei_delay;     /* EI habilita interrupciones tras la siguiente instrucción */
    uint8_t irq_line;     /* nivel de INT (HOLD_LINE: se limpia al aceptarla) */
    uint8_t irq_hold;
    uint8_t nmi_pending;  /* flanco de NMI pendiente */
    int32_t cycles;
    uint64_t total_cycles; /* se actualiza en cada instrucción */
    uint64_t nmi_at;       /* ciclo en que se dispara un NMI programado (0 = ninguno) */
    uint64_t insns;        /* instrucciones ejecutadas (para la validación) */
} Z80;

/* Bus: los implementa la máquina. */
uint8_t z80_rd(uint16_t a);
void z80_wr(uint16_t a, uint8_t v);
uint8_t z80_in(uint16_t port);
void z80_out(uint16_t port, uint8_t v);

void z80_reset(Z80 *z);
/* Ejecuta al menos 'cycles' ciclos con código recompilado (o el intérprete,
 * según el modo); devuelve los ciclos realmente ejecutados. Está en zruntime.c. */
int z80_run(Z80 *z, int cycles);

/* Intérprete de referencia (z80.c). Ambos actualizan cycles y total_cycles. */
int z80_take_irq(Z80 *z); /* acepta NMI/IRQ si corresponde; devuelve los ciclos o 0 */
int z80_exec(Z80 *z);     /* ejecuta una instrucción; devuelve los ciclos */
extern const uint8_t z80_cyc_main[256];

#endif
