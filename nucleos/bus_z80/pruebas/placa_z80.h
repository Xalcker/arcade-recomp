/* Una placa con una memoria de cada clase, con los campos que piden nucleos/bus_z80 y nucleos/z80_placa */
#ifndef PLACA_Z80_H
#define PLACA_Z80_H

#include <stdint.h>

#include "z80.h"

typedef uint8_t  u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;

typedef struct Placa {
    Z80  cpu;
    u64  cyc;
    u32 *trace;
    u32  unmapped, ult_sin_dispositivo;
    u8   rom[0x9000];           /* 0000-0FFF y 8000-8FFF, cada byte en su dirección */
    u8   ram[0x800];
    u8   chica[0x48];
    u8   color[0x100];
} Placa;

#endif
