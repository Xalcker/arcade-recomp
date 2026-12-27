/*
 * Carga de los sets con el cargador común (placas/comun/src/roms.h). La tabla (puckman_sets.c) se genera desde la ficha.md; cómo
 * entra cada archivo en su región lo dice tools/regiones.py.
 */
#ifndef PUCKMAN_LOAD_H
#define PUCKMAN_LOAD_H

#include "puckman.h"
#include "roms.h"

enum { PM_REG_PROG, PM_REG_GFX, PM_REG_PROMS, PM_REG_ONDAS, PM_REGIONES };

/* ArcadeSet.opciones: los interruptores de fábrica (DSW1) y, aparte, si es de la placa pirata: ahí el Z80 ve otra ROM en 0x8000,
 * las ROM tienen líneas cruzadas y un vector de la IRQ cambia */
#define PM_DSW1(opciones) ((u8)(opciones))
#define PM_PLACA_PIRATA 0x100u

extern const ArcadeMaquina puckman_maquina;
extern const ArcadeSets puckman_roms;

/* Carga un set entero y pone sus interruptores de fábrica. 0 si va bien; si no, 1, un mensaje en err y nada cambiado */
int puckman_cargar_set(Puckman *g, const char *carpeta, const char *set, char *err, size_t errn);

/* Una imagen cruda del programa del Z80 (roms_imagen), con las demás regiones en cero: es para probar el emulador y el recompilador
 * sin las ROM de ningún juego */
int puckman_cargar_imagen(Puckman *g, const char *ruta, char *err, size_t errn);

/* El byte de ese banco de interruptores (ArcadeSets.bancos): encender la placa no lo mueve */
u8 *puckman_interruptor(Puckman *g, int banco);

#endif
