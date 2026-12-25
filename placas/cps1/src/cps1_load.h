/*
 * Carga de los sets de CPS1 con el cargador común (placas/comun/src/roms.h). La tabla de cada juego
 * (juegos/<id>/src/<id>_sets.c) se genera desde su ficha.md; cómo entra cada archivo en su región lo dice
 * placas/cps1/tools/regiones.py.
 */
#ifndef CPS1_LOAD_H
#define CPS1_LOAD_H

#include <stddef.h>
#include <stdint.h>

#include "cps1.h"
#include "roms.h"

enum { CPS1_REG_PROG, CPS1_REG_GFX, CPS1_REG_Z80, CPS1_REG_OKI, CPS1_REGIONES };

/* RomSet.opciones: la placa del set tiene además la RAM de 0xE00000 y 0xFEFF00 */
#define CPS1_RAM_EXTRA 1u

typedef struct {
    RomJuego roms;
    uint32_t gfx_tam;       /* tamaño de la región de gráficos */
    int mhz;                /* reloj del 68000 */
} Cps1Juego;

/* El que define la tabla de cada juego */
extern const Cps1Juego cps1_juego;

/* Carga un set en la placa (programa, Z80, muestras y gráficos). La memoria de gráficos y la RAM extra del set se
 * reservan aquí y las suelta cps1_liberar. Deja puestos el perfil de E/S del set y el reloj. 0 si va bien; si no, 1 y un
 * mensaje en err. */
int cps1_cargar_set(Cps1 *g, const Cps1Juego *j, const char *carpeta, const char *set, char *err, size_t errn);

/* Una imagen cruda del programa del 68000 (roms_imagen), para las pruebas sin las ROM de ningún juego. 0 si va bien. */
int cps1_cargar_imagen(Cps1 *g, const char *ruta, char *err, size_t errn);

void cps1_liberar(Cps1 *g);

#endif
