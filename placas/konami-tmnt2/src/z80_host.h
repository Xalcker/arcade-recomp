/*
 * Lo que el núcleo común del Z80 (nucleos/z80) toma de la placa konami-tmnt2: el tipo de la placa que reciben z80_step y el
 * bus (kt2_sonido.c). El Z80 del arcade no tiene E/S (MAME: ssriders_audio_map, que usan los dos juegos, solo tiene
 * memoria), así que no define Z80_IO_AT: el valor por defecto de z80_ops.h basta.
 */
#ifndef KT2_Z80_HOST_H
#define KT2_Z80_HOST_H

#define Z80_HOST Kt2

#endif
