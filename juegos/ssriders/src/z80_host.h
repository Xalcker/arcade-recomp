/*
 * Lo que el núcleo común del Z80 (src/nucleos/z80: copia de arcade-recomp, que a su vez es la de retrorecomp/shared, sin cambios) toma de
 * Sunset Riders: el tipo de la placa que reciben z80_step y el bus (ss_sonido.c). El Z80 del arcade
 * no tiene E/S (MAME: ssriders_audio_map solo tiene memoria), así que no define Z80_IO_AT: el valor por
 * defecto de z80_ops.h basta.
 */
#ifndef SS_Z80_HOST_H
#define SS_Z80_HOST_H

#define Z80_HOST Ss

#endif
