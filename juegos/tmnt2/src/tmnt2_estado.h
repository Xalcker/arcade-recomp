/*
 * Guardado y carga del estado completo de la placa (G7): el 68000, la RAM, los chips, el Z80, el YM2151, el K053260, la EEPROM,
 * los contadores y el audio pendiente. Mismo modelo que ss_estado.c de Sunset Riders.
 *
 * No guarda las ROM (programa, Z80 y muestras) ni los punteros: el archivo trae el CRC-32 del programa y se rechaza si es de otro
 * set. El contenido es la estructura Tmnt2 de esta misma compilación: el archivo trae su tamaño y una versión, y se rechaza si no
 * coinciden (no sirve entre versiones del emulador). El renderizador (tmnt2_video.h) no forma parte: toma sus fotos otra vez en el
 * cuadro siguiente a la carga.
 *
 * El estado se guarda y se carga entre dos cuadros (después de tmnt2_cuadro o tmnt2_cuadro_nativo), no a mitad de uno.
 */
#ifndef TMNT2_ESTADO_H
#define TMNT2_ESTADO_H

#include <stddef.h>

#include "tmnt2.h"

/* Guarda el estado en `ruta`. 0 si va bien; si no, 1 y un mensaje en err. */
int tmnt2_estado_guardar(const Tmnt2 *g, const char *ruta, char *err, size_t errn);

/* Carga el estado de `ruta` en g, que ya tiene que tener las ROM del mismo set. No toca las ROM ni los punteros de g (vídeo,
 * traza). Si falla, g queda como estaba. 0 si va bien; si no, 1 y un mensaje en err. */
int tmnt2_estado_cargar(Tmnt2 *g, const char *ruta, char *err, size_t errn);

#endif
