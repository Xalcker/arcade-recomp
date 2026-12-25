/*
 * Carga de los sets de la placa konami-tmnt2 con el cargador común (placas/comun/src/roms.h). Los archivos son tuyos: no se
 * versionan. La tabla de cada juego (juegos/<id>/src/kt2_sets.c) se genera desde su ficha.md; cómo entra cada archivo en su
 * región lo dice placas/konami-tmnt2/tools/regiones.py.
 */
#ifndef KT2_LOAD_H
#define KT2_LOAD_H

#include <stddef.h>
#include <stdint.h>

#include "kt2.h"
#include "roms.h"

enum {
    KT2_REG_PROG,           /* 68000 */
    KT2_REG_Z80,
    KT2_REG_TILES,          /* K052109 */
    KT2_REG_SPRITES,        /* K053245 */
    KT2_REG_MUESTRAS,       /* K053260 */
    KT2_REG_EEPROM,         /* la de fábrica */
    KT2_REGIONES
};
#define KT2_EEPROM_TAM 128u

/* ArcadeSet.opciones: lo que el set tiene cableado */
#define KT2_CON_START 1u            /* cada jugador trae además un botón Start (bit 7 de su puerto) */

/* La máquina de la placa (kt2_maquina.c) y la tabla de sets de cada juego */
extern const ArcadeMaquina kt2_maquina;
extern const ArcadeSets kt2_roms;

/* Los controles del set según MAME (medidos en 0.289): cuántos jugadores tiene cableados y si hay Start. Sin Start, la
 * partida se arranca con el botón 1. En los sets de 2 jugadores, P3 y P4 y las monedas 3 y 4 no hacen nada. Devuelve 0, o 1
 * si el set no existe */
int kt2_controles_de_set(const char *set, int *jugadores, int *start);

/* Carga un set: el programa del 68000 (g->rom), el del Z80 (g->zrom), las muestras (g->kmuestras) y, si eeprom no es NULL,
 * la EEPROM de fábrica de MAME (el .nv del set). 0 si va bien; si no, 1, un mensaje en err y nada cambiado */
int kt2_cargar_set(Kt2 *g, const char *carpeta, const char *set, u8 eeprom[KT2_EEPROM_TAM], char *err, size_t errn);

/* Solo el programa del 68000 de un set (lo que necesita el recompilador) */
int kt2_cargar_programa(Kt2 *g, const char *carpeta, const char *set, char *err, size_t errn);

/* Una imagen cruda del programa del 68000 (roms_imagen, hasta KT2_ROM_DATOS bytes); el programa del Z80 y las muestras quedan
 * en cero. Es para probar el emulador y el recompilador sin las ROM de ningún juego */
int kt2_cargar_imagen(Kt2 *g, const char *ruta, char *err, size_t errn);

/* Los gráficos del set: los tiles del K052109 (KT2_TILES_TAM bytes) y los sprites del K053245 (KT2_SPRITES_TAM bytes; lo que
 * no llenan los archivos queda vacío, como en MAME). Con tiles y sprites NULL, solo comprueba los archivos. 0 si va bien */
int kt2_cargar_graficos(const char *carpeta, const char *set, u8 *tiles, u8 *sprites, char *err, size_t errn);

#endif
