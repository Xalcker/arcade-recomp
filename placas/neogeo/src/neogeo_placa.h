/*
 * Control de la placa Neo Geo MVS: el encendido, el reinicio, las entradas, las tres interrupciones con sus temporizadores y el reparto del
 * tiempo entre el 68000 y el Z80 como lo hace MAME. El cuadro y el perro guardián los lleva el planificador (placas/comun) con la tabla de
 * neogeo_maquina.c.
 *
 * El ciclo 0 es el encendido, que cae al empezar el vblank (línea 240 de MAME).
 */
#ifndef NEOGEO_PLACA_H
#define NEOGEO_PLACA_H

#include "neogeo.h"

/* Las IRQ, por su nivel */
#define NG_IRQ_VBLANK    1
#define NG_IRQ_POSICION  2
#define NG_IRQ_ENCENDIDO 3

/* El registro de control del temporizador de la posición de pantalla (bits 4 a 7 del registro 0x3C0006) */
#define NG_IRQ2_HABILITA     0x10u
#define NG_IRQ2_AL_ESCRIBIR  0x20u
#define NG_IRQ2_EN_VBLANK    0x40u
#define NG_IRQ2_REPITE       0x80u

/* Enciende la placa: memorias a cero (la RAM con pila no: es la NVRAM), entradas sueltas, el reloj en esa hora y el reset del 68000. No
 * toca las ROM ni los DIP */
void neogeo_encender(Neogeo *g, const Upd4990aHora *hora);

/* El reinicio de la placa (el del perro guardián y el del menú de la ventana) */
void neogeo_reiniciar(Neogeo *g);

/* Los mandos, los start, las monedas y el botón de prueba (activos altos), ver neogeo.h */
void neogeo_entradas(Neogeo *g, u8 p1, u8 p2, u8 monedas, u8 start);

/* Lo que escriben el juego y la BIOS en los registros 0x3C0008-0x3C000C, en el ciclo del acceso */
void neogeo_contador_alto(Neogeo *g, u16 dato);
void neogeo_contador_bajo(Neogeo *g, u64 ciclo, u16 dato);
void neogeo_irq_reconocer(Neogeo *g, u64 ciclo, u16 dato);

/* Antes de cada acceso del 68000 a algo que dependa del reparto del tiempo */
void neogeo_al_dia(Neogeo *g);
/* Lo mismo, para la lectura del vector de una IRQ */
void neogeo_al_dia_vector(Neogeo *g);

/* El 68000 deja un byte para el Z80, o escribe las líneas del reloj, en el ciclo del acceso */
void neogeo_latch_escribir(Neogeo *g, u64 ciclo, u8 v);
void neogeo_reloj_escribir(Neogeo *g, u64 ciclo, int dato, int reloj, int stb);

#endif
