/*
 * Guardado y carga del estado completo de la placa (68000, RAM, chips, Z80, YM2151, K053260, EEPROM y el audio
 * pendiente). No guarda las ROMs (programa, Z80 y muestras): el archivo trae el CRC-32 del programa y se rechaza si
 * es de otro set. El formato es el de la estructura Ss de esta misma compilación: el archivo trae su tamaño y una
 * versión, y se rechaza si no coinciden (no sirve entre versiones del emulador).
 */
#ifndef SS_ESTADO_H
#define SS_ESTADO_H

#include <stddef.h>

#include "ss.h"

/* Guarda el estado en `ruta`. 0 si va bien; si no, 1 y un mensaje en err. */
int ss_estado_guardar(const Ss *g, const char *ruta, char *err, size_t errn);

/* Carga el estado de `ruta` en g, que ya tiene que tener las ROMs del mismo set. No toca los punteros de g (vídeo,
 * traza, registro de sonido). Si falla, g queda como estaba. 0 si va bien; si no, 1 y un mensaje en err. */
int ss_estado_cargar(Ss *g, const char *ruta, char *err, size_t errn);

#endif
