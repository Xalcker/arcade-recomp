/*
 * Lo que los núcleos del Z80 (nucleos/z80, bus_z80 y z80_placa) toman de este juego: el tipo de la placa, su cabecera y el byte que
 * hay en el bus cuando el Z80 atiende la interrupción.
 */
#ifndef PUCKMAN_Z80_HOST_H
#define PUCKMAN_Z80_HOST_H

#define Z80_HOST        Puckman
#define Z80_HOST_HEADER "puckman.h"

/* El vector, que el juego deja en el puerto 0. Es una función porque z80.c no conoce la estructura de la placa */
struct Puckman;
unsigned char puckman_vector(const struct Puckman *g);
#define Z80_INT_BUS(g) puckman_vector(g)

#endif
