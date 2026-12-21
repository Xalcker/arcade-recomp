/*
 * Lo que el núcleo común del Z80 (nucleos/z80) toma de TMNT2: el tipo de la placa que reciben z80_step y el bus (tmnt2_sonido.c).
 * El Z80 del arcade no tiene E/S (MAME: ssriders_audio_map, que usa tmnt2, solo tiene memoria), así que no define Z80_IO_AT: el valor
 * por defecto de z80_ops.h basta. Mismo patrón que src/machine/z80_host.h de Sunset Riders.
 */
#ifndef TMNT2_Z80_HOST_H
#define TMNT2_Z80_HOST_H

#define Z80_HOST Tmnt2

#endif
