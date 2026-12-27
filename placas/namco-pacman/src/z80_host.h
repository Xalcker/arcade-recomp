/*
 * Lo que los núcleos del Z80 (nucleos/z80, bus_z80 y z80_placa) toman de esta placa: el tipo de la placa, su cabecera y el byte que
 * hay en el bus cuando el Z80 atiende la interrupción.
 */
#ifndef PAC_Z80_HOST_H
#define PAC_Z80_HOST_H

#define Z80_HOST        Pac
#define Z80_HOST_HEADER "pac.h"

/* El vector, que el juego deja en el puerto 0. Es una función porque z80.c no conoce la estructura de la placa */
struct Pac;
unsigned char pac_vector(const struct Pac *g);
#define Z80_INT_BUS(g) pac_vector(g)

#endif
