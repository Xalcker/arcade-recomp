/*
 * E/S de la placa konami-tmnt2 en el bus del 68000 (mapas de MAME, tmnt2_main_map y ssriders_main_map). Ver kt2_io.c.
 */
#ifndef KT2_IO_H
#define KT2_IO_H

#include "kt2.h"

/* Bytes válidos de un acceso, como las líneas del 68000: byte par (UDS) en 0xFF00, byte impar (LDS) en 0x00FF, palabra en
 * 0xFFFF. El dato de un byte va en su lado: el par en el byte alto. */
#define KT2_LANE_PAR      0xFF00u
#define KT2_LANE_IMPAR    0x00FFu
#define KT2_LANE_PALABRA  0xFFFFu

/* 1 si la dirección (24 bits) cae en una región de E/S, aunque solo se escriba (lo demás, salvo la ROM y la RAM, no tiene
 * dispositivo) */
int kt2_io_mapeada(u32 a);

/* Lectura y escritura de la palabra alineada en `a`; lanes dice qué bytes cuentan */
u16  kt2_io_rd(Kt2 *g, u32 a, u16 lanes);
void kt2_io_wr(Kt2 *g, u32 a, u16 dato, u16 lanes);

/* NULL, o quien se entera de cada toque al watchdog (la medida de ciclos contra MAME, en tmnt2run) */
extern void (*kt2_gancho_watchdog)(Kt2 *g);

/* NULL, o quien se entera de cada escritura del 68000 a la E/S (a alineada a palabra, como en kt2_io_wr): la medida del
 * arranque contra MAME, en tmnt2run */
extern void (*kt2_gancho_escritura)(Kt2 *g, u32 a, u16 dato, u16 lanes);
/* NULL, o quien se entera de cada interrupción que atiende el 68000 (al empezar la entrada, con `cyc` en ese ciclo) */
extern void (*kt2_gancho_irq)(Kt2 *g, int level);

/* Pulsar (1) o soltar (0) botones: máscara con los bits del puerto (P1-P4: bits 0-7; monedas: bits 0-3 monedas, 4-7
 * servicios) */
void kt2_pulsar(Kt2 *g, int jugador, u8 mascara, int pulsado);
void kt2_pulsar_monedas(Kt2 *g, u8 mascara, int pulsado);

/* El chip de protección de cada juego, en 0x1C0800 (juegos/<id>/src/<juego>_prot.c). Leer: 1 y el valor en *v si el chip
 * contesta en `a` (dirección de palabra); 0 si ahí no hay nada que leer. Escribir: `palabra` = (a - 0x1C0800) / 2 */
int  kt2_prot_leer(Kt2 *g, u32 a, u16 *v);
void kt2_prot_escribir(Kt2 *g, u32 palabra, u16 dato, u16 lanes);

#endif
