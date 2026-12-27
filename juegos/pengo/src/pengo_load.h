/*
 * Carga de los sets con el cargador común (placas/comun/src/roms.h). La tabla (pengo_sets.c) se genera desde la ficha.md; cómo
 * entra cada archivo en su región lo dice tools/regiones.py.
 */
#ifndef PENGO_LOAD_H
#define PENGO_LOAD_H

#include "pengo.h"
#include "roms.h"

enum { PENGO_REG_PROG, PENGO_REG_GFX, PENGO_REG_PROMS, PENGO_REG_ONDAS, PENGO_REGIONES };

extern const ArcadeMaquina pengo_maquina;
extern const ArcadeSets pengo_roms;

/* Carga un set entero y pone sus interruptores de fábrica. 0 si va bien; si no, 1, un mensaje en err y nada cambiado */
int pengo_cargar_set(Pengo *g, const char *carpeta, const char *set, char *err, size_t errn);

/* Una imagen cruda del programa del Z80 (roms_imagen), con las demás regiones en cero: es para probar el emulador y el
 * recompilador sin las ROM de ningún juego */
int pengo_cargar_imagen(Pengo *g, const char *ruta, char *err, size_t errn);

/* El byte de ese banco de interruptores (ArcadeSets.bancos): encender la placa no lo mueve */
u8 *pengo_interruptor(Pengo *g, int banco);

#endif
