/*
 * E/S de TMNT2 en el bus del 68000 (mapa de MAME, tmnt2_main_map). Ver tmnt2_io.c.
 */
#ifndef TMNT2_IO_H
#define TMNT2_IO_H

#include "tmnt2.h"

/* Bytes válidos de un acceso, como las líneas del 68000: byte par (UDS) en 0xFF00, byte impar (LDS) en 0x00FF, palabra en
 * 0xFFFF. El dato de un byte va en su lado: el par en el byte alto. */
#define T2_LANE_PAR      0xFF00u
#define T2_LANE_IMPAR    0x00FFu
#define T2_LANE_PALABRA  0xFFFFu

/* 1 si la dirección (24 bits) cae en una región de E/S, aunque solo se escriba (lo demás, salvo la ROM y la RAM, no tiene
 * dispositivo) */
int tmnt2_io_mapeada(u32 a);

/* Lectura y escritura de la palabra alineada en `a`; lanes dice qué bytes cuentan */
u16  tmnt2_io_rd(Tmnt2 *g, u32 a, u16 lanes);
void tmnt2_io_wr(Tmnt2 *g, u32 a, u16 dato, u16 lanes);

/* NULL, o quien se entera de cada toque al watchdog (la medida de ciclos de G2.2 contra MAME, en tmnt2run) */
extern void (*tmnt2_gancho_watchdog)(Tmnt2 *g);

/* NULL, o quien se entera de cada escritura del 68000 a la E/S (a alineada a palabra, como en tmnt2_io_wr): la medida del arranque
 * de G4 contra MAME, en tmnt2run */
extern void (*tmnt2_gancho_escritura)(Tmnt2 *g, u32 a, u16 dato, u16 lanes);
/* NULL, o quien se entera de cada interrupción que atiende el 68000 (al empezar la entrada, con `cyc` en ese ciclo) */
extern void (*tmnt2_gancho_irq)(Tmnt2 *g, int level);

/* Pulsar (1) o soltar (0) botones: mascara con los bits del puerto (P1-P4: bits 0-7; monedas: bits 0-3 monedas, 4-7 servicios) */
void tmnt2_pulsar(Tmnt2 *g, int jugador, u8 mascara, int pulsado);
void tmnt2_pulsar_monedas(Tmnt2 *g, u8 mascara, int pulsado);

#endif
