/* Una placa con una memoria de cada clase, con los campos que piden nucleos/m68k y nucleos/bus */
#ifndef PLACA_H
#define PLACA_H

#include <stdint.h>

#include "m68k.h"

typedef uint8_t  u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;

typedef struct Placa {
    M68k cpu;
    u64  cyc;
    u32  unmapped, ult_sin_dispositivo;
    u8   rom[0x3000];
    u8   rom2[0x1000];
    u8   ram[0x2000];
    u8   chica[0x180];
    u8   pal[0x1000];
    u8   tapada[0x1000];
    u8  *banco;
    u8   alta[0x2000];
} Placa;

#endif
