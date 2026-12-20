/*
 * Chip de protección 053990 de TMNT2 (0x1C0800-0x1C081F, solo escritura). El juego le deja 16 palabras de parámetros y, al escribir
 * la palabra 12 (0x1C0818) con el byte alto, el chip arma un sprite en la RAM de sprites a partir de una entrada de la ROM (código,
 * atributos y posición local) y de las variables del objeto que tiene en la RAM (banderas, posición global y zoom). El
 * comportamiento es el que describe MAME (tmnt2_state::tmnt2_prot_w, en src/mame/konami/tmnt2.cpp): su curva de zoom es una
 * aproximación de la del chip real (MAME lo dice), así que lo que se puede comprobar es que sale lo mismo que en MAME.
 */
#ifndef TMNT2_PROT_H
#define TMNT2_PROT_H

#include "tmnt2.h"

/* Escritura en la palabra `palabra` (0-15, (dirección - 0x1C0800) / 2) del chip: guarda el dato según los bytes válidos (`lanes`,
 * como en tmnt2_io.h) y, si es el disparo, arma el sprite. */
void tmnt2_prot_escribir(Tmnt2 *g, u32 palabra, u16 dato, u16 lanes);

/* Una palabra de lo que el chip lee: la ROM del programa, la RAM principal o la RAM de sprites, por dirección de palabra (la
 * dirección del bus entre 2). Fuera de esas tres, 0. */
u16 tmnt2_prot_leer_palabra(const Tmnt2 *g, u32 dir_palabra);

#endif
