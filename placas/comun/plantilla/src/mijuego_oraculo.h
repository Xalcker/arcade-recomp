/*
 * Lo que este juego declara para el volcado del oráculo (placas/comun/src/oraculo.h). El de MAME, con las mismas regiones y los
 * mismos accesos, es mame/volcado_cuadros.lua.
 */
#ifndef MIJUEGO_ORACULO_H
#define MIJUEGO_ORACULO_H

#include "mijuego.h"
#include "oraculo.h"

/* POR COMPLETAR (G2): la RAM se compara también sin las pilas, desde aquí hasta el final */
#define MIJUEGO_PILA_DESDE (MIJUEGO_RAM_BASE + MIJUEGO_RAM_TAM - 0x200u)

/* Abre el volcado. maximo: cuántas entradas se anotan (0 = todas). 0 si va bien */
int mijuego_oraculo_abrir(Mijuego *g, const char *ruta, const char *set, u64 maximo);

/* Tras cada instrucción, con el volcado abierto */
void mijuego_oraculo_despues(Mijuego *g);

#endif
