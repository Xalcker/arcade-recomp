/*
 * Carga de los sets de Snow Bros: el programa del 68000 (dos archivos entrelazados por byte; MAME: ROM_LOAD16_BYTE), el del
 * Z80 y los gráficos de sprites. Los archivos son tuyos: no se versionan.
 *
 * Los 6 sets (el padre `snowbros` y 5 clones) comparten el programa del Z80 y los gráficos; cada uno cambia los dos archivos
 * del 68000. La carpeta es la del padre: los archivos de un clon se buscan en carpeta/<clon>/ y, si no están, en carpeta/.
 * La tabla de CRC-32 y SHA-1 es la de juegos/snowbros/ficha.md (la prueba comprueba que coinciden).
 */
#ifndef SNOWBROS_LOAD_H
#define SNOWBROS_LOAD_H

#include "snowbros.h"

/* Cuántos sets hay, y el nombre del i-ésimo (el padre, `snowbros`, es el 0), o NULL fuera de rango */
int snowbros_num_sets(void);
const char *snowbros_nombre_de_set(int i);

/* Entrelaza los dos archivos del 68000 (0x20000 bytes cada uno) en g->rom: el primero da los bytes pares y el segundo los
 * impares */
void snowbros_entrelazar(Snowbros *g, const u8 *par, const u8 *impar);

/* Carga un set entero: el programa del 68000 (g->rom), el del Z80 (g->zrom) y los gráficos (g->gfx), y pone los interruptores
 * DIP de fábrica del set (g->dip_a, g->dip_b). Todo se comprueba con tamaño, CRC-32 y SHA-1 de MAME. 0 si va bien; si no, 1
 * y un mensaje en err (y lo que se hubiera cargado de ese archivo no se toca). */
int snowbros_cargar_set(Snowbros *g, const char *carpeta, const char *set, char *err, size_t errn);

/* Carga una imagen cruda del programa del 68000 (en el orden del bus, de 8 bytes a SB_ROM_TAM) en g->rom, sin comprobar nada
 * más, y deja en cero el programa del Z80 y los gráficos. Es para probar el emulador y el recompilador sin las ROM de ningún
 * juego. 0 si va bien; si no, 1 y un mensaje en err. */
int snowbros_cargar_imagen(Snowbros *g, const char *ruta, char *err, size_t errn);

#endif
