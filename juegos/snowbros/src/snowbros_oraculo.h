/*
 * Lo que Snow Bros declara para el volcado del oráculo (placas/comun/src/oraculo.h). El de MAME es mame/volcado_cuadros.lua.
 *
 * Cuadro: cada entrada del 68000 a la IRQ de nivel 4 (línea 32). Regiones: la RAM de trabajo, la paleta, la RAM de sprites (con
 * cada byte duplicado, como la ve el 68000), la RAM del Z80 (llevado antes hasta ese instante) y la RAM sin las pilas.
 */
#ifndef SNOWBROS_ORACULO_H
#define SNOWBROS_ORACULO_H

#include "oraculo.h"
#include "snowbros.h"

/* La RAM sin las pilas: se deja fuera desde aquí hasta el final de la RAM (la de supervisor nace en 0x103FFE) */
#define SB_PILA_DESDE 0x103E00u

/* Abre el volcado. maximo: cuántas entradas se anotan (0 = todas). 0 si va bien */
int snowbros_oraculo_abrir(Snowbros *g, const char *ruta, const char *set, u64 maximo);

/* Tras cada instrucción, con el volcado abierto */
void snowbros_oraculo_despues(Snowbros *g);
/* OUT del Z80 al YM3812 o al latch, en el ciclo T `t` */
void snowbros_oraculo_z80(Snowbros *g, u16 puerto, u8 v, u64 t);

#endif
