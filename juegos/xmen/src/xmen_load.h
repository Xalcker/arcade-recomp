/*
 * Carga de los sets de X-Men con el cargador común (placas/comun/src/roms.h). Los archivos son tuyos: no se versionan. La tabla
 * (xmen_sets.c) se genera desde la ficha.md; cómo entra cada archivo en su región lo dice tools/regiones.py.
 */
#ifndef XMEN_LOAD_H
#define XMEN_LOAD_H

#include "roms.h"
#include "xmen.h"

enum { XM_REG_PROG, XM_REG_Z80, XM_REG_TILES, XM_REG_SPRITES, XM_REG_PCM, XM_REG_EEPROM, XM_REGIONES };

extern const ArcadeMaquina xmen_maquina;
extern const ArcadeSets xmen_roms;

/* Carga el set en g: ROM del 68000 y del Z80, gráficos, muestras y EEPROM de fábrica. 0 si va bien; si no, 1, un mensaje en
 * err y nada cambiado. */
int xmen_cargar_set(Xmen *g, const char *carpeta, const char *set, char *err, size_t errn);

/* Para las pruebas sin ROM: una imagen cruda del programa del 68000 (roms_imagen), con la EEPROM borrada; lo demás queda en 0 */
int xmen_cargar_imagen(Xmen *g, const char *ruta, char *err, size_t errn);

#endif
