/*
 * Lo que Neo Geo declara para el volcado del oráculo (placas/comun/src/oraculo.h). El de MAME es mame/volcado_cuadros.lua.
 *
 * Cuadro: cada entrada del 68000 a la IRQ de nivel 1 (vblank). Regiones: la RAM de trabajo, la VRAM, el banco de paleta que se ve, la
 * RAM del Z80 (llevado antes hasta ese instante) y la RAM sin la pila, en un tramo por cada lado.
 */
#ifndef NEOGEO_ORACULO_H
#define NEOGEO_ORACULO_H

#include "neogeo.h"
#include "oraculo.h"

/* La pila de supervisor, que la BIOS y los juegos ponen en 0x10F300 y crece hacia abajo. Encima quedan las variables de la BIOS */
#define NG_PILA_DESDE 0x10F200u
#define NG_PILA_HASTA 0x10F300u

/* Abre el volcado. maximo: cuántas entradas se anotan (0 = todas). 0 si va bien */
int neogeo_oraculo_abrir(Neogeo *g, const char *ruta, const char *set, u64 maximo);

/* Tras cada instrucción, con el volcado abierto */
void neogeo_oraculo_despues(Neogeo *g);
/* OUT del Z80 a un puerto */
void neogeo_oraculo_z80(Neogeo *g, u16 puerto, u8 v);

#endif
