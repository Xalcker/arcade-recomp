/*
 * Carga de los sets de Snow Bros con el cargador común (placas/comun/src/roms.h). Los archivos son tuyos: no se versionan. La
 * tabla (snowbros_sets.c) se genera desde la ficha.md; cómo entra cada archivo en su región lo dice tools/regiones.py.
 */
#ifndef SNOWBROS_LOAD_H
#define SNOWBROS_LOAD_H

#include "roms.h"
#include "snowbros.h"

enum { SB_REG_PROG, SB_REG_Z80, SB_REG_GFX, SB_REGIONES };

/* ArcadeSet.opciones: el bit 0 de DSW1 no es la región, y de fábrica vale 1 */
#define SB_DSW1_SIN_REGION 1u

extern const ArcadeMaquina snowbros_maquina;
extern const ArcadeSets snowbros_roms;

/* Carga un set entero: el programa del 68000 (g->rom), el del Z80 (g->zrom) y los gráficos (g->gfx), y pone los interruptores
 * DIP de fábrica del set (g->dip_a, g->dip_b). 0 si va bien; si no, 1, un mensaje en err y nada cambiado. */
int snowbros_cargar_set(Snowbros *g, const char *carpeta, const char *set, char *err, size_t errn);

/* Una imagen cruda del programa del 68000 (roms_imagen), con los DIP de fábrica del padre; el programa del Z80 y los gráficos
 * quedan en cero. Es para probar el emulador y el recompilador sin las ROM de ningún juego. */
int snowbros_cargar_imagen(Snowbros *g, const char *ruta, char *err, size_t errn);

/* El byte de ese banco de interruptores (ArcadeSets.bancos): encender la placa no lo mueve */
u8 *snowbros_interruptor(Snowbros *g, int banco);

#endif
