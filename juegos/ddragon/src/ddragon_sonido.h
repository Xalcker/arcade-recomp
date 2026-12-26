/*
 * El sonido de Double Dragon por dentro: lo que se dicen su CPU (ddragon_sonido_cpu.c) y sus chips (ddragon_sonido.c).
 */
#ifndef DDRAGON_SONIDO_H
#define DDRAGON_SONIDO_H

#include "dd_placa.h"

/* Lo que ve la CPU: un acceso, en la hora g->rep.ahora, y lo mismo sin tocar nada */
u8   ddragon_sonido_leer(Dd *g, u16 a);
void ddragon_sonido_escribir(Dd *g, u16 a, u8 v);
u8   ddragon_sonido_ver(const Dd *g, u16 a);

/* El reset de la CPU, que empieza después de los ciclos que lleva */
void ddragon_sonido_cpu_reiniciar(Dd *g);
/* La CPU le cambia algo a alguien en el acceso que está haciendo: su tramo termina ahí */
void ddragon_sonido_cortar(Dd *g);

#endif
