/*
 * El envoltorio de un estado guardado: un bloque de bytes (el que arme la placa, sin ROM ni punteros) comprimido por rachas de
 * ceros, con una cabecera que comprueba que el archivo es de esa placa, de esa versión y de ese programa. Es el formato del
 * estado guardado de TMNT2 (mismo titular), puesto en común para no tener otra copia. Lo usa placas/comun/src/estado_placa.c para
 * todas las placas con 68000; Sunset conserva su formato (juegos/ssriders/src/kt2_formato.c).
 *
 * Seis palabras de 32 bits little-endian (magia, versión, tamaño del bloque, CRC-32 del programa, CRC-32 del contenido y su
 * tamaño) y el contenido, por tandas [u32 n + n bytes tal cual][u32 ceros].
 */
#ifndef ESTADO_H
#define ESTADO_H

#include <stddef.h>
#include <stdint.h>

/* Lo máximo que ocupa el estado de un bloque de n bytes */
size_t estado_cota(size_t n);

/* Escribe en dst el estado de los n bytes de `datos`. Devuelve los bytes escritos, o 0 si cabe < estado_cota(n) */
size_t estado_empaquetar(uint8_t *dst, size_t cabe, uint32_t magia, uint32_t version, uint32_t crc_programa,
                         const void *datos, size_t n);

/* Comprueba un estado de `tam` bytes y deja su bloque en `datos` (n bytes). 0 si va bien; si no, 1 y un mensaje en err, y
 * `datos` puede haber quedado a medias: quien llama desempaqueta en una copia */
int estado_desempaquetar(void *datos, size_t n, const uint8_t *src, size_t tam, uint32_t magia, uint32_t version,
                         uint32_t crc_programa, char *err, size_t errn);

#endif
