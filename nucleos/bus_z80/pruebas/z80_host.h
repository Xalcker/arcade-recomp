/* La placa de las pruebas de nucleos/bus_z80 y de nucleos/z80_gen, para nucleos/z80 */
#ifndef Z80_HOST_H
#define Z80_HOST_H

#define Z80_HOST        Placa
#define Z80_HOST_HEADER "placa_z80.h"

/* El byte del vector. Es una función porque z80.c no conoce la estructura de la placa */
struct Placa;
unsigned char placa_vector(const struct Placa *g);
#define Z80_INT_BUS(g) placa_vector(g)

#endif
