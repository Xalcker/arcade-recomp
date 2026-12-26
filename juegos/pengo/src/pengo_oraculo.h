/*
 * Lo que este juego declara para el volcado del oráculo (placas/comun/src/oraculo.h). El de MAME, con las mismas regiones y los
 * mismos accesos, es mame/volcado_cuadros.lua.
 */
#ifndef PENGO_ORACULO_H
#define PENGO_ORACULO_H

#include "pengo.h"
#include "oraculo.h"

/* POR COMPLETAR (G2): la RAM se compara también sin las pilas, desde aquí hasta el final */
#define PENGO_PILA_DESDE (PENGO_RAM_BASE + PENGO_RAM_TAM - 0x200u)

/* Abre el volcado. maximo: cuántas entradas se anotan (0 = todas). 0 si va bien */
int pengo_oraculo_abrir(Pengo *g, const char *ruta, const char *set, u64 maximo);

/* Tras cada instrucción, con el volcado abierto */
void pengo_oraculo_despues(Pengo *g);

#endif
