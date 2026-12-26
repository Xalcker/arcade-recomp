/*
 * Los dos Z80 de Double Dragon II: el que mueve los sprites (ddragon2_segunda.c) y el del sonido (ddragon2_sonido.c). Corren en los mismos tramos que
 * en MAME y se quedan a media instrucción como allá (nucleos/z80_placa/z80_tramos.h).
 */
#ifndef DDRAGON2_Z80_H
#define DDRAGON2_Z80_H

#include "dd_placa.h"

/* Lo que ve cada uno: un acceso, en la hora g->rep.ahora */
u8   ddragon2_segunda_leer(Dd *g, u16 a);
void ddragon2_segunda_escribir(Dd *g, u16 a, u8 v);
u8   ddragon2_sonido_leer(Dd *g, u16 a);
void ddragon2_sonido_escribir(Dd *g, u16 a, u8 v);

/* Un acceso donde no hay nada: se cuenta, y se lee 0 */
u8   ddragon2_ajeno(DdZ80 *z, u16 a);

/* El encendido, que deja los registros como MAME, y el reset, que no los toca: empieza en los ciclos que esa CPU lleva */
void ddragon2_z80_encender(Dd *g, int cpu);
void ddragon2_z80_reiniciar(Dd *g, int cpu);
u32  ddragon2_z80_correr(Dd *g, int cpu, u32 ciclos);

#endif
