/*
 * Anfitrión mínimo para compilar el núcleo común del Z80 en las pruebas de nucleos/z80 (test_z80.c): cada placa pone el
 * suyo (Sunset lo tiene en src/machine/z80_host.h) y define Z80_HOST, el tipo de la placa que reciben z80_step y el bus.
 * No forma parte del núcleo: el núcleo es z80.c, z80.h y z80_ops.h.
 */
#ifndef Z80_HOST_H
#define Z80_HOST_H

#define Z80_HOST Placa

#endif
