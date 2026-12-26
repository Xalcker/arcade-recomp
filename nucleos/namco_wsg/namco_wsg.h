/*
 * El generador de sonido de Namco (WSG) de tres voces, el de Pac-Man. Cada voz recorre una de las 8 formas de onda de 32 muestras de
 * 4 bits que hay en una PROM, a la velocidad de su frecuencia y con su volumen. Escrito a partir de lo medido en MAME 0.289 (ver
 * PROCEDENCIA.md).
 *
 * Son 32 registros de 4 bits, y solo se escriben:
 *
 *   0x05, 0x0A, 0x0F      la forma de onda de las voces 0, 1 y 2 (bits 0 a 2)
 *   0x10-0x14             la frecuencia de la voz 0, de la cifra baja a la alta: 20 bits
 *   0x16-0x19, 0x1B-0x1E  las de las voces 1 y 2, sin su cifra más baja, que es 0
 *   0x15, 0x1A, 0x1F      los volúmenes
 *   los demás             los contadores del circuito: escribirlos no cambia nada
 *
 * El chip da una muestra cada 32 ciclos del reloj de la placa, y su contador suma la frecuencia en cada una. MAME saca dos, con el
 * contador a la mitad de velocidad; aquí también, y por eso lleva un bit más: una muestra cada 16 ciclos.
 *
 * Quien lo usa pide las muestras hasta el instante de cada escritura y después escribe. El encendido es la excepción: ver
 * wsg_encender.
 */
#ifndef NAMCO_WSG_H
#define NAMCO_WSG_H

#include <stdint.h>

#define WSG_VOCES     3
#define WSG_REGISTROS 32
#define WSG_ONDAS     0x100u            /* los bytes de la PROM que se usan: la mitad baja de cada uno es una muestra */

typedef struct {
    uint8_t  reg[WSG_REGISTROS];
    uint32_t cuenta[WSG_VOCES];         /* los bits 16 a 20 dicen por dónde va en su onda */
    uint8_t  encendido;
} NamcoWsg;

void wsg_iniciar(NamcoWsg *w);

/* ¿Cambia algo esa escritura? Si no, MAME ni pone el chip al día, y eso se nota al apagarlo (wsg_encender) */
int wsg_cambia(const NamcoWsg *w, unsigned reg, uint8_t dato);
void wsg_escribir(NamcoWsg *w, unsigned reg, uint8_t dato);

/* Apagado, da silencio y los contadores se paran. Como en MAME, se cambia sin pedir antes las muestras que falten: valen con el
 * estado nuevo todas las que van desde la última puesta al día */
void wsg_encender(NamcoWsg *w, int encendido);

/* La muestra que sigue, con 1 = fondo de escala. Cada voz da de -120 a 105, y su fondo es 128: entre las tres no pasan de 360/384.
 * Se suman ya divididas, como en MAME; si se divide la suma, una de cada cien sale distinta en el último bit */
float wsg_muestra(NamcoWsg *w, const uint8_t ondas[WSG_ONDAS]);

#endif
