/*
 * Chip de protección 053990 de TMNT2 (0x1C0800-0x1C081F, solo escritura). El juego le deja 16 palabras de parámetros y, al escribir
 * la palabra 12 (0x1C0818) con el byte alto, el chip arma un sprite en la RAM de sprites a partir de una entrada de la ROM (código,
 * atributos y posición local) y de las variables del objeto que tiene en la RAM (banderas, posición global y zoom). El
 * comportamiento es el que describe MAME (tmnt2_state::tmnt2_prot_w, en src/mame/konami/tmnt2.cpp): su curva de zoom es una
 * aproximación de la del chip real (MAME lo dice), así que lo que se puede comprobar es que sale lo mismo que en MAME.
 */
#ifndef TMNT2_PROT_H
#define TMNT2_PROT_H

#include "kt2.h"

/* La escritura al chip es kt2_prot_escribir (kt2_io.h): guarda el dato de la palabra 0-15, (dirección - 0x1C0800) / 2, según
 * los bytes válidos y, si es el disparo, arma el sprite. */

/* Una palabra de lo que el chip lee: la ROM del programa, la RAM principal o la RAM de sprites, por dirección de palabra (la
 * dirección del bus entre 2). Fuera de esas tres, 0. */
u16 tmnt2_prot_leer_palabra(const Kt2 *g, u32 dir_palabra);

#endif
