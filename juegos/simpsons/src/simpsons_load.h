/*
 * Carga de los sets de The Simpsons con el cargador común (placas/comun/src/roms.h). Los archivos son tuyos: no se versionan. La tabla
 * (simpsons_sets.c) se genera desde la ficha.md; cómo entra cada archivo en su región lo dice tools/regiones.py.
 */
#ifndef SIMPSONS_LOAD_H
#define SIMPSONS_LOAD_H

#include "roms.h"
#include "simpsons.h"

enum { SI_REG_PROG, SI_REG_Z80, SI_REG_TILES, SI_REG_SPRITES, SI_REG_PCM, SI_REG_EEPROM, SI_REGIONES };

extern const ArcadeMaquina simpsons_maquina;
extern const ArcadeSets simpsons_roms;

/* Carga el set en g: las ROM y la EEPROM de fábrica, y de cuántos jugadores es. 0 si va bien; si no, 1, un mensaje en err y nada
 * cambiado */
int simpsons_cargar_set(Simpsons *g, const char *carpeta, const char *set, char *err, size_t errn);

/* Para las pruebas sin ROM: una imagen cruda del programa (roms_imagen), con la EEPROM borrada; lo demás queda en 0 */
int simpsons_cargar_imagen(Simpsons *g, const char *ruta, char *err, size_t errn);

#endif
