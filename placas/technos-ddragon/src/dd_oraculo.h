/*
 * Lo que la placa technos-ddragon declara para el volcado del oráculo (placas/comun/src/oraculo.h). El de MAME es
 * placas/technos-ddragon/mame/volcado_cuadros.lua, con las mismas regiones y los mismos sucesos.
 *
 * Un cuadro es una entrada de la CPU principal a la NMI, la del vblank. Con el tiempo repartido como en MAME, las otras dos CPU van en la muestra
 * por donde van allá, así que su memoria se compara también.
 */
#ifndef DD_ORACULO_H
#define DD_ORACULO_H

#include "dd.h"
#include "oraculo.h"

/* Abre el volcado. maximo: 0 no limita. 0 si va bien */
int dd_oraculo_abrir(Dd *g, const char *ruta, const char *set, u64 maximo);
/* Las regiones de las otras dos CPU: las agrega cada juego, y sus sucesos los dice DD_OBSERVA */
void dd_oraculo_del_juego(OraculoForma *f, const Dd *g);
/* Tras cada instrucción (lo llama el planificador): si se atendió la NMI, toma la muestra */
void dd_oraculo_despues(Dd *g);

#endif
