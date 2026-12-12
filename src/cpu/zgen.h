/* Interfaz del código Z80 generado por simpsons-recomp (zgen.c). */
#ifndef ZGEN_H
#define ZGEN_H

#include "z80_ops.h"

typedef void (*ZFn)(Z80 *z);

/* Una entrada por cada dirección de instrucción recompilada: la función que
 * la contiene (la función salta a la etiqueta correspondiente con un switch). */
typedef struct ZEntry {
    uint16_t pc;
    ZFn fn;
} ZEntry;

extern const ZEntry z_block_table[];
extern const int z_block_count;

/* Condición de salida tras cada instrucción: se acabó el tiempo asignado o
 * toca un NMI programado. Así el código recompilado se detiene exactamente
 * donde lo haría el intérprete. */
#define ZSTOP(z) ((z)->cycles <= 0 || ((z)->nmi_at && (z)->total_cycles >= (z)->nmi_at))
#define ZCY(z, n) do { (z)->cycles -= (n); (z)->total_cycles += (uint64_t)(n); (z)->insns++; } while (0)

#endif
