/*
 * Carga de los sets con el cargador común (placas/comun/src/roms.h). La tabla (mijuego_sets.c) se genera desde la ficha.md; cómo
 * entra cada archivo en su región lo dice tools/regiones.py.
 */
#ifndef MIJUEGO_LOAD_H
#define MIJUEGO_LOAD_H

#include "mijuego.h"
#include "roms.h"

enum { @REGIONES_ENUM@, MIJUEGO_REGIONES };

extern const ArcadeMaquina mijuego_maquina;
extern const ArcadeSets mijuego_roms;

/* Carga un set entero. 0 si va bien; si no, 1, un mensaje en err y nada cambiado */
int mijuego_cargar_set(Mijuego *g, const char *carpeta, const char *set, char *err, size_t errn);

/* Una imagen cruda del programa del 68000 (roms_imagen), con las demás regiones en cero: es para probar el emulador y el
 * recompilador sin las ROM de ningún juego */
int mijuego_cargar_imagen(Mijuego *g, const char *ruta, char *err, size_t errn);

#endif
