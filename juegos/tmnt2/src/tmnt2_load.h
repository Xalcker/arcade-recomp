/*
 * Carga de los sets de TMNT2: el programa del 68000 (cuatro archivos de MAME entrelazados por byte; MAME: ROM_LOAD16_BYTE en
 * src/mame/konami/tmnt2.cpp), el del Z80, las muestras del K053260 y la EEPROM de fábrica. Los archivos son tuyos: no se
 * versionan.
 *
 * Los 7 sets (el padre `tmnt2` y 6 clones) comparten los gráficos, el programa del Z80 y las muestras; cada uno cambia los
 * cuatro archivos del 68000 y la EEPROM. La carpeta es la del padre: los archivos de un clon se buscan en carpeta/<clon>/ y,
 * si no están, en carpeta/. La tabla de CRC-32 y SHA-1 es la de juegos/tmnt2/ficha.md (la prueba comprueba que coinciden).
 */
#ifndef TMNT2_LOAD_H
#define TMNT2_LOAD_H

#include <stddef.h>
#include <stdint.h>

#include "tmnt2.h"

/* CRC-32 estándar (polinomio 0xEDB88320) */
uint32_t tmnt2_crc32(const void *datos, size_t n);

/* Entrelaza los cuatro archivos del 68000 en g->rom: 02 y 03 (pares e impares de 0x000000-0x03FFFF) y 04 y 05 (pares e
 * impares de 0x040000-0x07FFFF), de 0x20000 bytes cada uno. El resto de la ventana de ROM (0x080000-0x0FFFFF) queda en 0. */
void tmnt2_entrelazar(Tmnt2 *g, const u8 *a02, const u8 *a03, const u8 *a04, const u8 *a05);

/* Cuántos sets hay, y el nombre del i-ésimo (el padre, `tmnt2`, es el 0), o NULL fuera de rango */
int tmnt2_num_sets(void);
const char *tmnt2_nombre_de_set(int i);

/* Los controles del set según MAME (los puertos `ssridr4p`, `ssrid4ps` o `ssriders`): cuántos jugadores tiene cableados (2 o 4) y si
 * cada uno trae además un botón Start (bit 7 de su puerto). Sin Start, la partida se arranca con el botón 1. En los sets de 2
 * jugadores, P3 y P4 y las monedas 3 y 4 no hacen nada. Devuelve 0, o 1 si el set no existe. */
int tmnt2_controles_de_set(const char *set, int *jugadores, int *start);

/* Carga un set: el programa del 68000 (g->rom), el del Z80 (g->zrom), las muestras (g->kmuestras) y, si eeprom no es NULL,
 * la EEPROM de fábrica de MAME (el .nv del set). Todo se comprueba con tamaño, CRC-32 y SHA-1 de MAME. 0 si va bien; si
 * no, 1 y un mensaje en err (y lo que se hubiera cargado de ese archivo no se toca). */
int tmnt2_cargar_set(Tmnt2 *g, const char *carpeta, const char *set, u8 eeprom[128], char *err, size_t errn);

/* Carga una imagen cruda del programa del 68000 (en el orden del bus, de 8 bytes a TMNT2_ROM_DATOS) en g->rom, sin comprobar
 * nada más, y deja en cero el programa del Z80 y las muestras. Es para probar el emulador y el recompilador sin las ROM de ningún
 * juego (la integración continua). 0 si va bien; si no, 1 y un mensaje en err. */
int tmnt2_cargar_imagen(Tmnt2 *g, const char *ruta, char *err, size_t errn);

/* Comprueba (tamaño, CRC-32 y SHA-1) los seis archivos de gráficos del set, sin guardarlos: los chips de vídeo los cargarán
 * en G4. 0 si todo coincide. */
int tmnt2_verificar_graficos(const char *carpeta, const char *set, char *err, size_t errn);

/* Regiones de gráficos como las deja MAME (ROM_LOAD32_WORD): los tiles del K052109 (TMNT2_TILES_TAM bytes: 063b12.16k en las
 * posiciones 0-1 de cada 4 bytes y 063b11.12k en las 2-3) y los sprites del K053245 (TMNT2_SPRITES_TAM bytes: 063b09.7l y 063b07.3l
 * en los primeros 2 MB, 063b10.7k y 063b08.3k en el siguiente, y la última mitad vacía). Los seis archivos se comprueban con
 * tamaño, CRC-32 y SHA-1. 0 si todo coincide; si no, 1 y un mensaje en err. */
#define TMNT2_TILES_TAM    0x100000u
#define TMNT2_SPRITES_TAM  0x400000u
int tmnt2_cargar_graficos(const char *carpeta, const char *set, u8 *tiles, u8 *sprites, char *err, size_t errn);

#endif
