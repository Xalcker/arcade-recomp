/*
 * Lo que el núcleo común del Z80 (nucleos/z80) toma de Neo Geo: el tipo de la placa que reciben z80_step y el bus (neogeo_sonido.c).
 * El Z80 habla con el YM2610 y con el 68000 por puertos, así que define Z80_IO_AT para saber en qué ciclo de la instrucción cae cada
 * acceso.
 */
#ifndef NEOGEO_Z80_HOST_H
#define NEOGEO_Z80_HOST_H

#define Z80_HOST Neogeo
#define Z80_IO_AT(g, t) neogeo_z80_instante((g), (t))

struct Neogeo;
void neogeo_z80_instante(struct Neogeo *g, int t);

#endif
