/*
 * Lo que el núcleo común del Z80 (nucleos/z80) toma de CPS1: el tipo de la placa que reciben z80_step y el bus
 * (cps1_sonido.c). El Z80 de CPS1 no usa E/S (todo está mapeado en memoria), así que no define Z80_IO_AT.
 */
#ifndef CPS1_Z80_HOST_H
#define CPS1_Z80_HOST_H

#define Z80_HOST Cps1

#endif
