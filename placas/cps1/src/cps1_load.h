/*
 * Carga de los sets de CPS1 con el cargador común (placas/comun/src/roms.h). La tabla de cada juego
 * (juegos/<id>/src/<id>_sets.c) se genera desde su ficha.md; cómo entra cada archivo en su región lo dice
 * placas/cps1/tools/regiones.py, y lo demás de cada set, su perfil (cps1_juego.h).
 */
#ifndef CPS1_LOAD_H
#define CPS1_LOAD_H

#include <stddef.h>
#include <stdint.h>

#include "cps1.h"
#include "cps1_juego.h"
#include "roms.h"

/* Un set lleva las voces del OKI o las del QSound; con estas, también la ROM de su DSP. De ahí sale qué placa de sonido tiene */
enum { CPS1_REG_PROG, CPS1_REG_GFX, CPS1_REG_Z80, CPS1_REG_OKI, CPS1_REG_VOCES, CPS1_REG_DSP, CPS1_REGIONES };

/* Carga un set en la placa (programa, Z80, muestras y gráficos). La memoria de gráficos y la RAM extra del set se
 * reservan aquí y las suelta cps1_liberar. Deja puestos el perfil y la máquina del set. 0 si va bien; si no, 1 y un mensaje en
 * err. */
int cps1_cargar_set(Cps1 *g, const Cps1Juego *j, const char *carpeta, const char *set, char *err, size_t errn);

/* El byte de ese banco de interruptores (ArcadeSets.bancos): encender la placa no lo mueve */
u8 *cps1_interruptor(Cps1 *g, int banco);

/* Una imagen cruda del programa del 68000 (roms_imagen), para las pruebas sin las ROM de ningún juego. 0 si va bien. */
int cps1_cargar_imagen(Cps1 *g, const char *ruta, char *err, size_t errn);

void cps1_liberar(Cps1 *g);

#endif
