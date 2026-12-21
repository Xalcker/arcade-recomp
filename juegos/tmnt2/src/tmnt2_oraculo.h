/*
 * Volcado por cuadro en el formato v1 del oráculo (docs/ORACULO.md): el mismo que escribe mame/volcado_cuadros.lua. Un cuadro es
 * una entrada del 68000 a la IRQ de nivel 4 (la del K052109): la muestra se toma con el contexto ya apilado y antes de la
 * primera instrucción del manejador, que es justo lo que ve tmnt2_despues tras la interrupción. Lo que declara la cabecera:
 *   H cuadro ram spr pal zram baja media alta
 *                                    Adler-32 de la RAM principal (0x104000-0x107FFF), la RAM de sprites (0x180000-0x183FFF), la
 *                                    paleta (0x140000-0x140FFF), la RAM del Z80 (0xF000-0xF7FF, la del instante del vblank: ver
 *                                    abajo) y la RAM principal sin el contexto de la CPU interrumpida (las pilas y los registros que
 *                                    guarda el manejador): ram_baja_, ram_media_ y ram_alta_sin_pila; ver tmnt2_oraculo.c
 *   W cuadro main 5c0600-5c0605 v    escrituras del 68000 al K053260 y al disparo de la IRQ del Z80 (byte o palabra)
 *   W cuadro main 1c0200 v           ... a la EEPROM y al control de vídeo
 *   W cuadro main 1c0300 v           ... a las monedas y el control
 *   W cuadro audio f800-f801 v       escrituras del Z80 al YM2151 (G5)
 *   W cuadro audio fa00-fa2f v       ... al K053260
 *   W cuadro audio fc00 v            ... al aviso que rearma el NMI
 *   R cuadro main 1c0100-1c0103 v    las 64 primeras lecturas de las monedas y la EEPROM
 * La RAM de sprites (G4) es lo que arma la protección 053990: que coincida con la de MAME prueba la protección.
 * La RAM del Z80 (G5) es la del instante del vblank, no la de la entrada a la IRQ: en MAME el 68000 corre antes que el Z80 en cada franja
 * de tiempo y la lectura del vector, unos µs después del vblank, ve al Z80 donde estaba cuando empezó el vblank (docs/ORACULO.md).
 * tmnt2_despues lleva el Z80 hasta el ciclo del vblank, guarda su RAM (tmnt2_oraculo_vblank) y sigue.
 * Hay un solo volcado abierto a la vez, de la placa que se pase a tmnt2_oraculo_abrir; las demás no escriben nada.
 */
#ifndef TMNT2_ORACULO_H
#define TMNT2_ORACULO_H

#include "tmnt2.h"

/* 1 con un volcado abierto: los ganchos de la placa miran esto antes de llamar a las funciones de abajo */
extern int tmnt2_oraculo_activo;

/* Abre `ruta` y escribe la cabecera. set = nombre del set de MAME; max_cuadros = 0 no limita. 0 si va bien */
int  tmnt2_oraculo_abrir(Tmnt2 *g, const char *ruta, const char *set, uint64_t max_cuadros);
/* Escribe el pie y cierra */
void tmnt2_oraculo_cerrar(void);
/* 1 cuando ya se tomaron los cuadros pedidos: no se anota nada más */
int  tmnt2_oraculo_hecho(void);

/* Además del volcado, escribe en `carpeta` cuadro_NNNNN.bin en cada muestra: la RAM principal, la de sprites, la paleta y la RAM del
 * Z80 (la del vblank), con el mismo formato que MAME_BINARIOS=1 de mame/volcado_cuadros.lua. Sirve para ver qué bytes de la RAM se
 * separan de MAME. La carpeta tiene que existir. NULL lo apaga. */
void tmnt2_oraculo_binarios(const char *carpeta);

/* El 68000 atiende una interrupción (lo llama m68k_int_ack) */
void tmnt2_oraculo_irq(Tmnt2 *g, int nivel);
/* Tras cada instrucción (lo llama tmnt2_despues): si se atendió la IRQ, toma la muestra */
void tmnt2_oraculo_despues(Tmnt2 *g);
/* El vblank empezó (el Z80 ya está al día hasta ese ciclo): guarda su RAM para el volcado de la IRQ siguiente */
void tmnt2_oraculo_vblank(Tmnt2 *g);
/* Escritura del 68000 en la E/S: `a` alineada a palabra y `lanes` como en tmnt2_io_wr */
void tmnt2_oraculo_w68k(Tmnt2 *g, u32 a, u16 dato, u16 lanes);
/* Escritura del Z80: solo anota las que declara la cabecera (YM2151, K053260 y 0xFC00) */
void tmnt2_oraculo_wz80(Tmnt2 *g, u16 a, u8 v);
/* Lectura del 68000: `a` es la dirección del acceso (par si es de palabra) y `bytes` su ancho (1 o 2) */
void tmnt2_oraculo_r68k(Tmnt2 *g, u32 a, u16 valor, int bytes);

#endif
