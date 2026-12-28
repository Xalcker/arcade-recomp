/*
 * Carga de los sets de Neo Geo con el cargador común (placas/comun/src/roms.h). Los archivos son tuyos: no se versionan. La tabla
 * (<id>_sets.c) se genera desde la ficha.md de cada juego; cómo entra cada archivo en su región lo dice tools/regiones.py.
 *
 * Los de la BIOS del sistema (sp-s2.sp1, sfix.sfix, sm1.sm1 y 000-lo.lo) se buscan también en neogeo.zip, junto a la carpeta del juego.
 */
#ifndef NEOGEO_LOAD_H
#define NEOGEO_LOAD_H

#include "neogeo.h"
#include "roms.h"

enum {
    NG_REG_PROG, NG_REG_BIOS, NG_REG_FIJA_BIOS, NG_REG_FIJA, NG_REG_ZOOM, NG_REG_SM1, NG_REG_M1, NG_REG_ADPCM_A, NG_REG_ADPCM_B,
    NG_REG_SPRITES, NG_REGIONES
};

extern const ArcadeMaquina neogeo_maquina;
extern const ArcadeSets neogeo_roms;

/* Carga un set entero y pone los interruptores de fábrica. 0 si va bien; si no, 1, un mensaje en err y nada cambiado */
int neogeo_cargar_set(Neogeo *g, const char *carpeta, const char *set, char *err, size_t errn);

/* Una imagen cruda del programa del cartucho (roms_imagen), sin BIOS ni nada más: la placa arranca con los vectores de la imagen. Es para
 * probar el emulador y el recompilador sin las ROM de ningún juego */
int neogeo_cargar_imagen(Neogeo *g, const char *ruta, char *err, size_t errn);

/* 1 si lo último que se cargó fue una imagen */
int neogeo_es_imagen(const Neogeo *g);

/* Libera lo que reservó la carga. La placa queda sin gráficos ni muestras */
void neogeo_descargar(Neogeo *g);

/* El byte de ese banco de interruptores (ArcadeSets.bancos): encender la placa no lo mueve */
u8 *neogeo_interruptor(Neogeo *g, int banco);

#endif
