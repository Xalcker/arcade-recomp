/*
 * Guardado y carga del estado completo de la placa (G7): el 68000, la RAM, los chips, el Z80, el YM2151, el K053260, la EEPROM,
 * los contadores y el audio pendiente.
 *
 * No guarda las ROM (programa, Z80 y muestras) ni los punteros: el archivo trae el CRC-32 del programa y se rechaza si es de
 * otro set. El contenido es la estructura Kt2 del juego tal como está en esta compilación: el archivo trae su tamaño y una
 * versión, y se rechaza si no coinciden (no sirve entre versiones del programa). El renderizador (kt2_video.h) no forma parte:
 * toma sus fotos otra vez en el cuadro siguiente a la carga. La cabecera y la compresión son de cada juego
 * (juegos/<id>/src/kt2_formato.c).
 *
 * El estado se guarda y se carga entre dos cuadros (después de kt2_cuadro o kt2_cuadro_nativo), no a mitad de uno.
 */
#ifndef KT2_ESTADO_H
#define KT2_ESTADO_H

#include <stddef.h>

#include "kt2.h"

/* Lo mismo que se escribe en el archivo, en memoria. kt2_estado_tam: lo máximo que puede ocupar. kt2_estado_escribir devuelve
 * los bytes escritos en buf, o 0 si no cabe o falta memoria (cabe tiene que ser al menos kt2_estado_tam). kt2_estado_leer
 * sigue las reglas de kt2_estado_cargar. */
size_t kt2_estado_tam(void);
size_t kt2_estado_escribir(const Kt2 *g, u8 *buf, size_t cabe);
int kt2_estado_leer(Kt2 *g, const u8 *buf, size_t tam, char *err, size_t errn);

/* Guarda el estado en `ruta`. 0 si va bien; si no, 1 y un mensaje en err. */
int kt2_estado_guardar(const Kt2 *g, const char *ruta, char *err, size_t errn);

/* Carga el estado de `ruta` en g, que ya tiene que tener las ROM del mismo set. No toca las ROM ni los punteros de g (vídeo,
 * traza). Si falla, g queda como estaba. 0 si va bien; si no, 1 y un mensaje en err. */
int kt2_estado_cargar(Kt2 *g, const char *ruta, char *err, size_t errn);

/* --- El formato, de cada juego --- */

/* Escribe en dst la cabecera y el contenido de los n bytes de `datos` (la estructura sin ROM ni punteros). Devuelve los bytes
 * escritos, o 0 si no caben */
size_t kt2_formato_escribir(u8 *dst, size_t cabe, u32 crc_programa, const u8 *datos, size_t n);

/* Comprueba un estado de `tam` bytes y deja su contenido en `datos` (n bytes). 0 si va bien; si no, 1 y un mensaje en err, y
 * `datos` puede haber quedado a medias */
int kt2_formato_leer(u8 *datos, size_t n, const u8 *src, size_t tam, u32 crc_programa, char *err, size_t errn);

#endif
