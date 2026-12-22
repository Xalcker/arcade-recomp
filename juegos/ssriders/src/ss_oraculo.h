/*
 * Volcado por cuadro en el formato v1 del oráculo (arcade-recomp, docs/ORACULO.md): el mismo que escribe
 * tools/mame/volcado_cuadros.lua. Un cuadro es una entrada del 68000 a la IRQ de nivel 4 (la del K052109): la muestra se
 * toma con el contexto ya apilado y antes de la primera instrucción del manejador, que es justo lo que ve ss_despues
 * tras la interrupción. Eventos observados (los mismos que declara la cabecera):
 *   H cuadro ram spr pal zram baja alta
 *                                    Adler-32 de la RAM principal, la de sprites, la paleta, la RAM del Z80 y la RAM principal
 *                                    sin las pilas: ram_baja_sin_pila (0x104000-0x1049FF) y ram_alta_sin_pila (0x104E00-0x107FFF).
 *                                    Las dos pilas (USP en 0x104C00 y SSP en 0x104E00, con 0x200 bytes cada una) dependen del
 *                                    punto exacto donde llega la IRQ, así que `ram` difiere en casi todos los cuadros.
 *                                    La RAM del Z80 (zram) es la de la hora del vblank, no la de la entrada a la IRQ: MAME avanza
 *                                    el Z80 solo hasta el límite de cada franja de tiempo, y el vblank (el temporizador que
 *                                    levanta la IRQ) es uno de esos límites; cuando el 68000 lee el vector, unos 2 a 5 µs después,
 *                                    el Z80 sigue donde estaba al empezar el vblank.
 *   W cuadro main 5c0600-5c0605 v    escrituras del 68000 al K053260 y al disparo de la IRQ del Z80 (byte o palabra)
 *   W cuadro audio f800-f801 v       escrituras del Z80 al YM2151
 *   W cuadro audio fa00-fa2f v       ... al K053260
 *   W cuadro audio fc00 v            ... al rearme del NMI
 * Hay un solo volcado abierto a la vez, de la placa que se pase a ss_oraculo_abrir; las demás no escriben nada.
 */
#ifndef SS_ORACULO_H
#define SS_ORACULO_H

#include "ss.h"

/* 1 con un volcado abierto: los ganchos de la placa miran esto antes de llamar a las funciones de abajo */
extern int ss_oraculo_activo;

/* Abre `ruta` y escribe la cabecera. set = nombre del set de MAME; max_cuadros = 0 no limita. 0 si va bien */
int  ss_oraculo_abrir(Ss *g, const char *ruta, const char *set, uint64_t max_cuadros);
/* Escribe el pie y cierra */
void ss_oraculo_cerrar(void);
/* 1 cuando ya se tomaron los cuadros pedidos: no se anota nada más */
int  ss_oraculo_hecho(void);

/* Empieza el vblank, con el Z80 ya llevado hasta ese ciclo: guarda su RAM para el cuadro que toma la IRQ */
void ss_oraculo_vblank(Ss *g);
/* El 68000 atiende una interrupción (lo llama m68k_int_ack) */
void ss_oraculo_irq(Ss *g, int nivel);
/* Tras cada instrucción (lo llama ss_despues): si se atendió la IRQ, toma la muestra */
void ss_oraculo_despues(Ss *g);
/* Escritura del 68000 en la E/S: `a` alineada a palabra y `lanes` como en ss_io_wr */
void ss_oraculo_w68k(Ss *g, u32 a, u16 dato, u16 lanes);
/* Escritura del Z80 */
void ss_oraculo_wz80(Ss *g, u16 a, u8 v);

#endif
