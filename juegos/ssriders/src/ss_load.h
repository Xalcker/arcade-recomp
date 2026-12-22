/*
 * Carga del programa del set ssriders: cuatro archivos de MAME entrelazados por byte en la ROM
 * del 68000 (MAME: ROM_LOAD16_BYTE en src/mame/konami/tmnt2.cpp). Los archivos son tuyos: no se
 * versionan (la carpeta ssriders/ está en .gitignore).
 */
#ifndef SS_LOAD_H
#define SS_LOAD_H

#include <stddef.h>
#include <stdint.h>

#include "ss.h"

/* CRC-32 estándar (polinomio 0xEDB88320) */
uint32_t ss_crc32(const void *datos, size_t n);

/* Entrelaza cuatro mitades ya leídas en g->rom: ac02/ac03 (pares e impares de 0x000000-0x07FFFF)
 * y ab04/ab05 (pares e impares de 0x080000-0x0BFFFF). Tamaños: 0x40000 y 0x20000 bytes. */
void ss_entrelazar(Ss *g, const u8 *ac02, const u8 *ac03, const u8 *ab04, const u8 *ab05);

/* Carga los cuatro archivos desde la carpeta del set, comprueba tamaño, CRC-32 y SHA-1 de MAME, y
 * los entrelaza en g->rom. Devuelve 0 si todo coincide; si no, 1 y un mensaje en err. */
int ss_cargar_programa(Ss *g, const char *carpeta, char *err, size_t errn);

/* Carga el programa del Z80 (064e01.2f, 64 KB; MAME: ROM_LOAD en audiocpu) desde la misma carpeta,
 * comprueba CRC-32 y SHA-1 de MAME y lo deja en g->zrom. Misma convención de retorno. */
int ss_cargar_sonido(Ss *g, const char *carpeta, char *err, size_t errn);

/* Los 13 sets de MAME (ssriders, ssriderseaa, ssridersebd, ...): nombre del i-ésimo, o NULL pasado el último */
const char *ss_nombre_de_set(int i);

/* Carga un set completo: el programa del 68000, el del Z80, las muestras y, si eeprom no es NULL, la EEPROM de
 * fábrica de MAME (el .nv del set). `carpeta` es la de ssriders; los archivos propios del set se buscan en
 * carpeta/<set>/ y, si no están, en carpeta/. Todo se comprueba con CRC-32 y SHA-1 de MAME. 0 si va bien. */
int ss_cargar_set(Ss *g, const char *carpeta, const char *set, u8 eeprom[128], char *err, size_t errn);

/* Solo el programa del 68000 de un set (lo que necesita el recompilador). Los mismos archivos que ss_cargar_set */
int ss_cargar_programa_de(Ss *g, const char *carpeta, const char *set, char *err, size_t errn);

/* Lo que el set tiene cableado (medido en MAME 0.289): 2 o 4 jugadores, cada uno con dos botones, y si hay Start. Sin Start
 * se mete moneda y se arranca con un botón. 0 si el set existe; 1 si no */
int ss_controles_de_set(const char *set, int *jugadores, int *start);

/* Imagen de fábrica de la EEPROM (128 bytes), calculada desde la ROM ya cargada: la tabla de valores por
 * defecto que lleva el programa, la firma que el juego comprueba y el checksum. Devuelve 0 si la ROM tiene
 * la firma esperada; si no, 1 (otra revisión del programa: no se inventa la imagen). */
int ss_eeprom_de_fabrica(const Ss *g, u8 out[128]);

#endif
