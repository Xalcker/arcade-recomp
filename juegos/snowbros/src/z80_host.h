/*
 * Lo que el núcleo común del Z80 (nucleos/z80) toma de Snow Bros: el tipo de la placa que reciben z80_step y el bus
 * (snowbros_sonido.c). El Z80 de este arcade habla con el YM3812 y con el 68000 por puertos, así que define Z80_IO_AT para
 * saber en qué ciclo de la instrucción cae cada acceso.
 */
#ifndef SNOWBROS_Z80_HOST_H
#define SNOWBROS_Z80_HOST_H

#define Z80_HOST Snowbros
#define Z80_IO_AT(g, t) snowbros_z80_instante((g), (t))

struct Snowbros;
void snowbros_z80_instante(struct Snowbros *g, int t);

#endif
