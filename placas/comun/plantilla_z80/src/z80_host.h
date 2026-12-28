/*
 * Lo que los núcleos del Z80 (nucleos/z80, bus_z80 y z80_placa) toman de este juego: el tipo de la placa y su cabecera.
 *
 * POR COMPLETAR (G2): si el juego usa IM 2, el byte que la placa pone en el bus al atender la interrupción, con una función y
 * #define Z80_INT_BUS(g) mijuego_vector(g). placas/namco-pacman/src/z80_host.h es el ejemplo. Sin eso, el bus vale 0xFF, que
 * es lo que hay en IM 1.
 */
#ifndef MIJUEGO_Z80_HOST_H
#define MIJUEGO_Z80_HOST_H

#define Z80_HOST        Mijuego
#define Z80_HOST_HEADER "mijuego.h"

#endif
