/*
 * Carga de los sets con el cargador común (placas/comun/src/roms.h). La tabla de cada juego
 * (juegos/<id>/src/<id>_sets.c) se genera desde su ficha.md; cómo entra cada archivo en su región lo dice tools/regiones.py.
 */
#ifndef PAC_LOAD_H
#define PAC_LOAD_H

#include "pac.h"
#include "roms.h"

enum { PAC_REG_PROG, PAC_REG_GFX, PAC_REG_PROMS, PAC_REG_ONDAS, PAC_REGIONES };

/* La máquina, según cómo va el monitor (pac_maquina.c), y la tabla de sets del juego */
extern const ArcadeMaquina pac_maquina, pac_maquina_0, pac_maquina_270;
extern const ArcadeSets pac_roms;

/* Carga un set entero y pone sus interruptores de fábrica. 0 si va bien; si no, 1, un mensaje en err y nada cambiado */
int pac_cargar_set(Pac *g, const char *carpeta, const char *set, char *err, size_t errn);

/* Una imagen cruda del programa del Z80 (roms_imagen), con las demás regiones en cero: es para probar el emulador y el recompilador
 * sin las ROM de ningún juego */
int pac_cargar_imagen(Pac *g, const char *ruta, char *err, size_t errn);

/* El byte de ese banco de interruptores (ArcadeSets.bancos): encender la placa no lo mueve */
u8 *pac_interruptor(Pac *g, int banco);

#endif
