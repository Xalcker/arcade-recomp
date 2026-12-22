/*
 * Lo que el núcleo común del Z80 (nucleos/z80 del monorepo: la de retrorecomp/shared, sin cambios) toma
 * de Simpsons: el tipo de la placa que reciben z80_step y el bus (src/machine/simpsons.c). El Z80 del arcade no usa E/S
 * (MAME: z80_map solo tiene memoria), así que no define Z80_IO_AT: el valor por defecto de z80_ops.h basta.
 */
#ifndef SIMPSONS_Z80_HOST_H
#define SIMPSONS_Z80_HOST_H

#define Z80_HOST Machine

#endif
