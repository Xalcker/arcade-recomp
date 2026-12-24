/*
 * Lo que el núcleo común del Z80 (nucleos/z80) toma de X-Men: el tipo de la placa que reciben z80_step y el bus
 * (xmen_sonido.c). El Z80 de X-Men no usa E/S (todo está mapeado en memoria), así que no define Z80_IO_AT.
 */
#ifndef XMEN_Z80_HOST_H
#define XMEN_Z80_HOST_H

#define Z80_HOST Xmen

#endif
