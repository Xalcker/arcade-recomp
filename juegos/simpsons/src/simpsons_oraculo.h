/*
 * Lo que The Simpsons declara para el volcado del oráculo (placas/comun/src/oraculo.h). El de MAME es mame/volcado_cuadros.lua.
 *
 * Cuadro: cada entrada de la CPU principal a la IRQ (la del K052109, en el vblank). Regiones: la RAM de trabajo, la paleta, la de sprites,
 * la del Z80 y la de trabajo sin la pila. La del Z80 es la que MAME tiene en ese momento: la del final de su última franja de tiempo
 * (nucleos/konami_sonido, ks_foto).
 */
#ifndef SIMPSONS_ORACULO_H
#define SIMPSONS_ORACULO_H

#include "oraculo.h"
#include "simpsons.h"

/* La pila está al final de la RAM de trabajo: se deja fuera desde aquí */
#define SI_PILA_DESDE 0x5DB0u

/* Abre el volcado. maximo: cuántas entradas se anotan (0 = todas). 0 si va bien */
int simpsons_oraculo_abrir(Simpsons *g, const char *ruta, const char *set, u64 maximo);

/* Tras cada instrucción, con el volcado abierto */
void simpsons_oraculo_despues(Simpsons *g);

#endif
