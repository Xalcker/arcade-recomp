/*
 * Volcado por cuadro en el formato v1 del oráculo (docs/ORACULO.md): el mismo que escribe mame/volcado_cuadros.lua de cada
 * juego. Un cuadro es una entrada del 68000 a la IRQ de nivel 4 (la del K052109): la muestra se toma con el contexto ya
 * apilado y antes de la primera instrucción del manejador, que es justo lo que ve kt2_despues tras la interrupción. Lo que
 * declara la cabecera:
 *   H cuadro ram spr pal zram <tramos de RAM sin contexto>
 *                                    Adler-32 de la RAM principal (0x104000-0x107FFF), la RAM de sprites (0x180000-0x183FFF),
 *                                    la paleta (0x140000-0x140FFF), la RAM del Z80 (0xF000-0xF7FF, la del instante del vblank:
 *                                    ver abajo) y los tramos de la RAM principal sin el contexto de la CPU interrumpida (las
 *                                    pilas y, en TMNT2, los registros que guarda el manejador; KT2_ORACULO_REGIONES).
 *                                    Los dependientes del punto exacto donde llega la IRQ hacen que `ram` difiera en casi
 *                                    todos los cuadros.
 *   W cuadro main ... v              escrituras del 68000 que declara el juego (KT2_ORACULO_OBSERVA): el K053260 y el disparo
 *                                    de la IRQ del Z80; en TMNT2, además la EEPROM y el control
 *   W cuadro audio f800-f801 v       escrituras del Z80 al YM2151
 *   W cuadro audio fa00-fa2f v       ... al K053260
 *   W cuadro audio fc00 v            ... al aviso que rearma el NMI
 *   R cuadro main 1c0100-1c0103 v    solo TMNT2: las 64 primeras lecturas de las monedas y la EEPROM
 * La RAM del Z80 (zram) es la del instante del vblank, no la de la entrada a la IRQ: MAME avanza el Z80 solo hasta el límite de
 * cada franja de tiempo, y el vblank (el temporizador que levanta la IRQ) es uno de esos límites; cuando el 68000 lee el
 * vector, unos µs después, el Z80 sigue donde estaba al empezar el vblank (docs/ORACULO.md). kt2_despues lleva el Z80 hasta el
 * ciclo del vblank, guarda su RAM (kt2_oraculo_vblank) y sigue.
 * Hay un solo volcado abierto a la vez, de la placa que se pase a kt2_oraculo_abrir; las demás no escriben nada.
 */
#ifndef KT2_ORACULO_H
#define KT2_ORACULO_H

#include <stdio.h>

#include "kt2.h"

/* 1 con un volcado abierto: los ganchos de la placa miran esto antes de llamar a las funciones de abajo */
extern int kt2_oraculo_activo;

/* Abre `ruta` y escribe la cabecera. set = nombre del set de MAME; max_cuadros = 0 no limita. 0 si va bien */
int  kt2_oraculo_abrir(Kt2 *g, const char *ruta, const char *set, uint64_t max_cuadros);
/* Escribe el pie y cierra */
void kt2_oraculo_cerrar(void);
/* 1 cuando ya se tomaron los cuadros pedidos: no se anota nada más */
int  kt2_oraculo_hecho(void);

/* La cabecera del volcado, de cada juego (juegos/<id>/src/kt2_formato.c) */
void kt2_oraculo_cabecera(FILE *f, const Kt2 *g, const char *set);

/* Además del volcado, escribe en `carpeta` cuadro_NNNNN.bin en cada muestra: la RAM principal, la de sprites, la paleta y la
 * RAM del Z80 (la del vblank), con el mismo formato que MAME_BINARIOS=1 de mame/volcado_cuadros.lua. Sirve para ver qué bytes
 * de la RAM se separan de MAME. La carpeta tiene que existir. NULL lo apaga. */
void kt2_oraculo_binarios(const char *carpeta);

/* El 68000 atiende una interrupción (lo llama m68k_int_ack) */
void kt2_oraculo_irq(Kt2 *g, int nivel);
/* Tras cada instrucción (lo llama kt2_despues): si se atendió la IRQ, toma la muestra */
void kt2_oraculo_despues(Kt2 *g);
/* El vblank empezó (el Z80 ya está al día hasta ese ciclo): guarda su RAM para el volcado de la IRQ siguiente */
void kt2_oraculo_vblank(Kt2 *g);
/* Escritura del 68000 en la E/S: `a` alineada a palabra y `lanes`, los bytes que cuentan (BUS_PAR, BUS_IMPAR o
 * BUS_PALABRA) */
void kt2_oraculo_w68k(Kt2 *g, u32 a, u16 dato, u16 lanes);
/* Escritura del Z80: solo anota las que declara la cabecera (YM2151, K053260 y 0xFC00) */
void kt2_oraculo_wz80(Kt2 *g, u16 a, u8 v);
#ifdef KT2_ORACULO_LECTURAS
/* Lectura del 68000: `a` es la dirección del acceso (par si es de palabra) y `bytes` su ancho (1 o 2) */
void kt2_oraculo_r68k(Kt2 *g, u32 a, u16 valor, int bytes);
#endif

#endif
