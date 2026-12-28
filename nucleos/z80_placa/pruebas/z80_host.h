/*
 * Anfitrión mínimo para compilar el núcleo común del Z80 en test_z80_tramos.c. Como el de nucleos/z80/pruebas, pero con Z80_IO_AT, para
 * probar los tramos con accesos de E/S.
 */
#ifndef Z80_HOST_H
#define Z80_HOST_H

#define Z80_HOST Placa
#define Z80_IO_AT(g, t) prueba_es_en((g), (t))

struct Placa;
void prueba_es_en(struct Placa *p, int t);

#endif
