/*
 * Carga de los sets de X-Men desde las ROM del usuario, con comprobación de tamaño, CRC-32 y SHA-1. La tabla de sets es la de
 * juegos/xmen/ficha.md (las pruebas la comparan).
 */
#ifndef XMEN_LOAD_H
#define XMEN_LOAD_H

#include "xmen.h"

int xmen_num_sets(void);
const char *xmen_nombre_de_set(int i);      /* NULL fuera de rango */

/* Carga el set en g (ROM del 68000 y del Z80, gráficos, muestras y EEPROM de fábrica). `carpeta` es la del set padre (xmen);
 * los archivos propios de un clon están en carpeta/<clon>/ y los que comparte con el padre, en carpeta. Devuelve 0, o 1 con un
 * mensaje en err. */
int xmen_cargar_set(Xmen *g, const char *carpeta, const char *set, char *err, size_t errn);

/* Para las pruebas sin ROM: una imagen del programa del 68000 (de 8 bytes a 1 MB); lo demás queda en 0 */
int xmen_cargar_imagen(Xmen *g, const char *ruta, char *err, size_t errn);

/* Los archivos del programa del 68000: entrelaza dos mitades por byte a partir de `desp` (el primero, los bytes pares) */
void xmen_entrelazar(u8 *destino, const u8 *par, const u8 *impar, size_t tam);
/* Las regiones de gráficos: cada archivo aporta palabras de 2 bytes en el grupo de `paso` bytes, desde `desp` */
void xmen_entrelazar_palabras(u8 *destino, const u8 *archivo, size_t tam, size_t paso, size_t desp);

#endif
