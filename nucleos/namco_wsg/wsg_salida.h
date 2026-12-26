/*
 * El sonido entero de una placa con el generador de Namco (namco_wsg.h) y nada más, como Pac-Man y Pengo: el chip y su paso a los 48 kHz
 * de la salida. Es mono y se mezcla como en MAME: las muestras del chip se hacen hasta el instante de cada escritura y se pasan a la
 * frecuencia de la salida en bloques, 50 veces por segundo, con su remuestreador (nucleos/remuestreo).
 *
 * El `ciclo` es siempre el del reloj de la placa, el del Z80. La PROM de las formas de onda no va en el estado: se pasa cada vez.
 */
#ifndef WSG_SALIDA_H
#define WSG_SALIDA_H

#include <stddef.h>
#include <stdint.h>

#include "lofi.h"
#include "namco_wsg.h"

#define WSG_SALIDA_HZ     48000u
#define WSG_FLUJO_ANILLO  8192u         /* las muestras del chip que se guardan, y las de la salida sin leer (potencias de 2) */
#define WSG_SALIDA_ANILLO 16384u

typedef struct {
    NamcoWsg wsg;
    float    flujo[WSG_FLUJO_ANILLO];   /* sus muestras, 1 = fondo de escala */
    uint64_t n;                         /* las generadas */
    Lofi     rs;                        /* de su frecuencia a la de la salida */
    int16_t  salida[WSG_SALIDA_ANILLO]; /* mono */
    uint64_t hechas, leidas;
    uint64_t mezclas;                   /* la k-ésima es la del instante k / 50 s */
    uint32_t reloj;                     /* el de la placa, en Hz. El chip da una muestra cada 16 ciclos */
} WsgSalida;

void wsg_salida_iniciar(WsgSalida *s, uint32_t reloj);
/* La CPU escribe un registro del chip o cambia el bit que lo enciende; `ciclo`, el de la escritura */
void wsg_salida_escribir(WsgSalida *s, const uint8_t *ondas, unsigned reg, uint8_t dato, uint64_t ciclo);
void wsg_salida_encender(WsgSalida *s, const uint8_t *ondas, int encendido, uint64_t ciclo);
/* Mezcla lo que falte hasta ese ciclo */
void wsg_salida_hasta(WsgSalida *s, const uint8_t *ondas, uint64_t ciclo);
/* Saca hasta `max` muestras estéreo, con los dos lados iguales, y devuelve cuántas */
size_t wsg_salida_leer(WsgSalida *s, int16_t *muestras, size_t max);

#endif
