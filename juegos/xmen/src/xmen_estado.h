/*
 * Guardado y carga del estado completo de la placa (G7): el 68000, las memorias, la E/S, la EEPROM, las IRQ, el perro
 * guardián, el Z80, el YM2151, el K054539, el K054321, los chips de vídeo y el audio pendiente, en el formato de
 * nucleos/estado.
 *
 * Todo lo que cambia vive en la estructura Xmen, sin variables de archivo en la placa ni en los núcleos (solo tablas que se
 * calculan una vez), así que el estado es la estructura sin las ROM, que van al final, ni los punteros. El archivo trae el
 * CRC-32 del programa del 68000 y se rechaza si es de otro set, y el tamaño de la estructura, así que no sirve entre versiones
 * del emulador. El interruptor de prueba es del gabinete: cargar un estado no lo mueve.
 *
 * El estado se guarda y se carga entre dos cuadros, no a mitad de uno.
 */
#ifndef XMEN_ESTADO_H
#define XMEN_ESTADO_H

#include <stddef.h>

#include "xmen.h"

/* Lo máximo que ocupa un estado */
size_t xmen_estado_tam(void);
/* Escribe el estado en dst. Devuelve los bytes escritos, o 0 si cabe < xmen_estado_tam() o falta memoria */
size_t xmen_estado_escribir(const Xmen *g, u8 *dst, size_t cabe);
/* Carga el estado en g, que ya tiene las ROM de su set. No toca las ROM ni los punteros. 0 si va bien; si no, 1, un mensaje en
 * err y g queda como estaba */
int xmen_estado_leer(Xmen *g, const u8 *src, size_t tam, char *err, size_t errn);

#endif
