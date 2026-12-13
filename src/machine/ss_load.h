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

#endif
