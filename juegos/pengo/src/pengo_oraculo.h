/*
 * Lo que este juego declara para el volcado del oráculo (placas/comun/src/oraculo.h). El de MAME, con las mismas regiones y los
 * mismos accesos, es mame/volcado_cuadros.lua.
 */
#ifndef PENGO_ORACULO_H
#define PENGO_ORACULO_H

#include "oraculo.h"
#include "pengo.h"

/* Abre el volcado. maximo: cuántas entradas a la IRQ se anotan (0 = todas). 0 si va bien */
int pengo_oraculo_abrir(Pengo *g, const char *ruta, const char *set, u64 maximo);

/* Tras cada instrucción, con el volcado abierto */
void pengo_oraculo_despues(Pengo *g);

#endif
