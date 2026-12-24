/*
 * Carga de los sets de la placa konami-tmnt2: el programa del 68000 (cuatro archivos de MAME entrelazados por byte; MAME:
 * ROM_LOAD16_BYTE en src/mame/konami/tmnt2.cpp), el del Z80, las muestras del K053260, la EEPROM de fábrica y los gráficos
 * (ROM_LOAD32_WORD). Los archivos son tuyos: no se versionan. Las tablas de cada juego, con los CRC-32 y SHA-1 de MAME,
 * están en juegos/<id>/src/kt2_sets.c.
 *
 * La carpeta es la del set padre: los archivos de un clon se buscan en carpeta/<clon>/ y, si no están, en carpeta/.
 */
#ifndef KT2_LOAD_H
#define KT2_LOAD_H

#include <stddef.h>
#include <stdint.h>

#include "kt2.h"

typedef struct {
    const char *nombre;     /* archivo en la carpeta del set */
    size_t tam;
    uint32_t crc;           /* CRC-32 de MAME */
    const char *sha1;       /* SHA-1 de MAME */
} Kt2Archivo;

/* Un set: los cuatro archivos del 68000 ([0] y [1] desde 0, pares e impares; [2] y [3] justo después) y la EEPROM de fábrica */
typedef struct {
    const char *set;
    Kt2Archivo prog[4];
    Kt2Archivo nv;
} Kt2Set;

/* Lo que un set tiene cableado: 2 o 4 jugadores y si cada uno trae además un botón Start (bit 7 de su puerto) */
typedef struct {
    const char *set;
    int jugadores, start;
} Kt2Controles;

/* Lo que pone cada juego */
typedef struct {
    const Kt2Set *sets;                 /* el 0 es el padre */
    const Kt2Controles *controles;      /* uno por set */
    int num_sets;
    const Kt2Archivo *(*audio)(int set);/* el programa del Z80 del set i-ésimo */
    const Kt2Archivo *muestras;         /* K053260 */
    const Kt2Archivo *tiles;            /* 2 archivos */
    const Kt2Archivo *sprites;          /* n_sprites archivos, por parejas, una detrás de otra */
    int n_sprites;                      /* 2 o 4 */
} Kt2Tablas;

extern const Kt2Tablas kt2_tablas;

/* Entrelaza los cuatro archivos del 68000 en g->rom: a y b (pares e impares) desde 0, y c y d justo después, con los tamaños
 * de los archivos del set padre. El resto de la ventana de ROM queda en 0 */
void kt2_entrelazar(Kt2 *g, const u8 *a, const u8 *b, const u8 *c, const u8 *d);

/* Cuántos sets hay, y el nombre del i-ésimo (el padre es el 0), o NULL fuera de rango */
int kt2_num_sets(void);
const char *kt2_nombre_de_set(int i);

/* Los controles del set según MAME (medidos en 0.289): cuántos jugadores tiene cableados y si hay Start. Sin Start, la
 * partida se arranca con el botón 1. En los sets de 2 jugadores, P3 y P4 y las monedas 3 y 4 no hacen nada. Devuelve 0, o 1
 * si el set no existe */
int kt2_controles_de_set(const char *set, int *jugadores, int *start);

/* Carga un set: el programa del 68000 (g->rom), el del Z80 (g->zrom), las muestras (g->kmuestras) y, si eeprom no es NULL,
 * la EEPROM de fábrica de MAME (el .nv del set). Todo se comprueba con tamaño, CRC-32 y SHA-1. 0 si va bien; si no, 1 y un
 * mensaje en err (y lo que se hubiera cargado de ese archivo no se toca) */
int kt2_cargar_set(Kt2 *g, const char *carpeta, const char *set, u8 eeprom[128], char *err, size_t errn);

/* Solo el programa del 68000 de un set (lo que necesita el recompilador), o el del set padre */
int kt2_cargar_programa_de(Kt2 *g, const char *carpeta, const char *set, char *err, size_t errn);
int kt2_cargar_programa(Kt2 *g, const char *carpeta, char *err, size_t errn);

/* Solo el programa del Z80 y las muestras del set padre */
int kt2_cargar_sonido(Kt2 *g, const char *carpeta, char *err, size_t errn);

/* Carga una imagen cruda del programa del 68000 (en el orden del bus, de 8 bytes a KT2_ROM_DATOS) en g->rom, sin comprobar
 * nada más, y deja en cero el programa del Z80 y las muestras. Es para probar el emulador y el recompilador sin las ROM de
 * ningún juego. 0 si va bien; si no, 1 y un mensaje en err */
int kt2_cargar_imagen(Kt2 *g, const char *ruta, char *err, size_t errn);

/* Comprueba (tamaño, CRC-32 y SHA-1) los archivos de gráficos del set, sin guardarlos. 0 si todo coincide */
int kt2_verificar_graficos(const char *carpeta, const char *set, char *err, size_t errn);

/* Regiones de gráficos como las deja MAME (ROM_LOAD32_WORD): los tiles del K052109 (KT2_TILES_TAM bytes) y los sprites del
 * K053245 (KT2_SPRITES_TAM bytes; lo que no llenan los archivos queda vacío). Con set NULL, los archivos de la carpeta. 0 si
 * todo coincide; si no, 1 y un mensaje en err */
int kt2_cargar_graficos(const char *carpeta, const char *set, u8 *tiles, u8 *sprites, char *err, size_t errn);

#endif
