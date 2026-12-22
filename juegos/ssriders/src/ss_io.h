/*
 * E/S de Sunset Riders en el bus del 68000 (mapa de MAME, ssriders_main_map). Ver ss_io.c.
 */
#ifndef SS_IO_H
#define SS_IO_H

#include "ss.h"

/* Bytes válidos de un acceso, como las líneas del 68000: byte par (UDS) en 0xFF00, byte impar (LDS)
 * en 0x00FF, palabra en 0xFFFF. El dato de un byte va en su lado: el par en el byte alto. */
#define SS_LANE_PAR      0xFF00u
#define SS_LANE_IMPAR    0x00FFu
#define SS_LANE_PALABRA  0xFFFFu

/* 1 si la dirección (24 bits) cae en una región de E/S, aunque no tenga lógica en F2 */
int ss_io_mapeada(u32 a);

/* Lectura y escritura de la palabra alineada en `a`; lanes dice qué bytes cuentan */
u16  ss_io_rd(Ss *g, u32 a, u16 lanes);
void ss_io_wr(Ss *g, u32 a, u16 dato, u16 lanes);

/* Pulsar (1) o soltar (0) botones: mascara con los bits del puerto (P1-P4: bits 0-7; monedas: ver ss.h) */
void ss_pulsar(Ss *g, int jugador, u8 mascara, int pulsado);
void ss_pulsar_monedas(Ss *g, u8 mascara, int pulsado);

#endif
