/*
 * Control de la placa de Snow Bros: reset, cuadro, IRQ y perro guardián. Los números se midieron en MAME 0.289 (ver
 * juegos/snowbros/ficha.md): el cuadro dura 1/57,5 s (262 líneas), empieza en el vblank (línea 240) y las IRQ de nivel 2, 4
 * y 3 se piden en las líneas 240, 32 y 128. Cada línea queda pedida hasta que el juego la reconoce.
 */
#ifndef SNOWBROS_PLACA_H
#define SNOWBROS_PLACA_H

#include "snowbros.h"

#define SB_RELOJ            8000000u
#define SB_LINEAS           262u
#define SB_LINEAS_POR_SEG   15065u          /* 57,5 cuadros de 262 líneas */
#define SB_CICLOS_WATCHDOG  24000000u       /* 3 s */

/* Ciclo del 68000 en que empieza la línea n (contada desde el vblank) del fotograma k (contado desde el reset). Hacia abajo:
 * MAME corre la CPU hasta el ciclo entero anterior a la hora de la línea y ahí la interrupción ya está puesta (medido: con el
 * redondeo hacia arriba, algunas IRQ se aceptan una instrucción más tarde que en MAME) */
static inline u64 snowbros_ciclo_de(u64 k, u32 n)
{
    return (k * SB_LINEAS + n) * (u64)SB_RELOJ / SB_LINEAS_POR_SEG;
}

/* Enciende la placa: memorias a cero, entradas sueltas y el reset del 68000. No toca las ROM ni los DIP (los pone el cargador) */
void snowbros_encender(Snowbros *g);

/* El reinicio de la placa (el del perro guardián y el del menú de la ventana): la CPU y los chips vuelven a empezar; las
 * memorias y los latches no cambian */
void snowbros_reiniciar(Snowbros *g);

/* Los mandos, las monedas y los start (activos altos), ver snowbros.h */
void snowbros_entradas(Snowbros *g, u8 p1, u8 p2, u8 monedas, u8 start);

/* Corre un fotograma de vídeo entero */
void snowbros_cuadro(Snowbros *g);

/* Lo que snowbros_cuadro hace antes de correr el 68000 (quien corre el 68000 por su cuenta lo llama y luego cuenta el cuadro) */
void snowbros_cuadro_inicio(Snowbros *g);

/* Se llama tras cada instrucción del 68000 (lo pasa m68k_run): pide las IRQ del cuadro, decide cuál ve el 68000, toma la
 * muestra del oráculo y mira el perro guardián. Devuelve 1 al terminar el fotograma */
int snowbros_despues(Snowbros *g);

/* La E/S que necesita el bus: el toque al perro guardián y el reconocimiento de una IRQ */
void snowbros_perro(Snowbros *g);
void snowbros_irq_reconocer(Snowbros *g, int nivel);

#endif
