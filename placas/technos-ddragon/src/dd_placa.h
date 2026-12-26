/*
 * Control de la placa technos-ddragon: el encendido, el reset, las líneas entre las tres CPU y lo que pasa en cada línea de la pantalla. El
 * cuadro lo lleva el planificador (placas/comun/src/planificador.h) y el tiempo de las CPU, el reparto (reparto.h), que las corre en los mismos
 * tramos que MAME: la principal mira a cada rato si la segunda ya se detuvo, y de eso depende qué lee de la RAM común.
 */
#ifndef DD_PLACA_H
#define DD_PLACA_H

#include "dd.h"

/* Las CPU, en el orden en que MAME las corre, y por qué está detenida una */
enum { DD_PRINCIPAL, DD_SEGUNDA, DD_DEL_SONIDO, DD_CPUS };
enum { DD_EN_RESET = 1, DD_EN_HALT = 2 };

/* Lo que pasa por el reparto: líneas, relojes y avisos. Los de cada juego empiezan donde terminan los de la placa */
enum { DD_L_NMI, DD_L_FIRQ, DD_L_IRQ, DD_L_SEGUNDA_RESET, DD_L_SEGUNDA_HALT, DD_L_SEGUNDA_AVISO, DD_L_JUEGO };
enum { DD_R_LINEA, DD_R_MEZCLA, DD_R_JUEGO };
enum { DD_A_PESTILLO, DD_A_JUEGO };

/* Encendido: deja la placa como al darle corriente. Las ROM y los interruptores no se tocan */
void dd_encender(Dd *g);

/* Reset de la placa entera. La memoria se conserva */
void dd_reiniciar(Dd *g);

/* Le dice al planificador dónde termina el tramo de la principal, que cambia cada vez que ella pide algo */
void dd_poner_alarma(Dd *g);

/* --- Lo que pone cada juego --- */

/* La segunda CPU: lo que hacen con ella el encendido y el reset de la placa, su propio reset, los ciclos que corre de verdad y la línea con que
 * la principal la avisa */
void dd_segunda_encender(Dd *g);
void dd_segunda_reiniciar(Dd *g);
u32  dd_segunda_correr(Dd *g, u32 ciclos);
void dd_segunda_linea(Dd *g, int estado);

/* La del sonido y sus chips. dd_sonido_aviso recibe también lo que la principal deja en el pestillo (DD_A_PESTILLO), y dd_sonido_reloj, el de las
 * mezclas (DD_R_MEZCLA), que no tiene que volver a poner */
void dd_sonido_encender(Dd *g);
void dd_sonido_reiniciar(Dd *g);
u32  dd_sonido_correr(Dd *g, u32 ciclos);
void dd_sonido_linea(Dd *g, int linea, int estado);
void dd_sonido_reloj(Dd *g, int reloj, u64 hora);
void dd_sonido_aviso(Dd *g, int que, int32_t dato);
/* Entrega hasta `max` muestras estéreo que no se habían leído; devuelve cuántas */
size_t dd_sonido_audio(Dd *g, int16_t *dst, size_t max);

#endif
