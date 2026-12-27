/*
 * Carga de los sets de la placa technos-ddragon con el cargador común (placas/comun/src/roms.h). Los archivos son tuyos: no se versionan. La
 * tabla de cada juego (juegos/<id>/src/dd_sets.c) se genera desde su ficha.md; cómo entra cada archivo en su región lo dice
 * placas/technos-ddragon/tools/regiones.py.
 */
#ifndef DD_LOAD_H
#define DD_LOAD_H

#include "dd.h"
#include "roms.h"

enum {
    DD_REG_PROG,                /* la CPU principal */
    DD_REG_SEGUNDA,
    DD_REG_SONIDO,
    DD_REG_CHARS, DD_REG_SPRITES, DD_REG_TILES,
    DD_REG_MUESTRAS_1, DD_REG_MUESTRAS_2,
    DD_REGIONES
};

/* La máquina (dd_maquina.c) y la tabla de sets del juego */
extern const ArcadeMaquina dd_maquina;
extern const ArcadeSets dd_roms;

/* Carga las ROM de un set. 0 si va bien; si no, 1, un mensaje en err y nada cambiado */
int dd_cargar_set(Dd *g, const char *carpeta, const char *set, char *err, size_t errn);

/* Una imagen cruda del programa de la CPU principal (los bancos y la parte fija), con lo demás en cero. Es para probar el emulador y el
 * recompilador sin las ROM de ningún juego */
int dd_cargar_imagen(Dd *g, const char *ruta, char *err, size_t errn);

/* El byte de ese banco de interruptores (ArcadeSets.bancos): encender la placa no lo mueve */
uint8_t *dd_interruptor(Dd *g, int banco);

#endif
