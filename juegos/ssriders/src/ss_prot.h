/*
 * Protección de Sunset Riders en 0x1C0800 (simulación de MAME: ssriders_protection_r/w en tmnt2.cpp).
 */
#ifndef SS_PROT_H
#define SS_PROT_H

#include "kt2.h"

/* Lectura de 0x1C0800: devuelve el dato según el comando que el juego deja en la RAM 0x1058FC */
u16 ss_prot_rd(Kt2 *g);

/* Escritura en 0x1C0800-0x1C0803. indice = (dirección - 0x1C0800) / 2 (como el offset de MAME).
 * Solo el índice 1 hace algo en MAME: la prioridad de sprites (F4). */
void ss_prot_wr(Kt2 *g, u32 indice);

#endif
