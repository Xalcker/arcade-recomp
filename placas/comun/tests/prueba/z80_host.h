/* La placa inventada con un Z80 como CPU principal (PLACA_CPU_Z80), para nucleos/z80 y nucleos/bus_z80 */
#ifndef Z80_HOST_H
#define Z80_HOST_H

#define Z80_HOST        Prueba
#define Z80_HOST_HEADER "placa.h"

/* El byte del vector: lo pone el programa por el puerto 0. Es una función porque z80.c no conoce la estructura de la placa */
struct Prueba;
unsigned char prueba_vector(const struct Prueba *g);
#define Z80_INT_BUS(g) prueba_vector(g)

#endif
