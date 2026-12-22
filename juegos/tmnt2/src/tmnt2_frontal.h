/*
 * Lo que necesita el programa de juego (tools/tmnt2play.c) y no depende de Windows: qué tecla mueve qué, cuáles se conectan en
 * cada set y el paso del audio de la placa (55930 Hz) a la frecuencia de la tarjeta. Así se prueba en cualquier sistema.
 *
 * Los códigos de tecla son los «virtual-key» de Windows (las letras y los números de la fila de arriba son su ASCII).
 */
#ifndef TMNT2_FRONTAL_H
#define TMNT2_FRONTAL_H

#include <stddef.h>

#include "tmnt2.h"

enum {
    T2_VK_ESC = 0x1B, T2_VK_IZQ = 0x25, T2_VK_ARR = 0x26, T2_VK_DER = 0x27, T2_VK_ABA = 0x28,
    T2_VK_NUM0 = 0x60, T2_VK_NUM4 = 0x64, T2_VK_NUM5 = 0x65, T2_VK_NUM6 = 0x66, T2_VK_NUM8 = 0x68,
    T2_VK_NUM_POR = 0x6A, T2_VK_NUM_PUNTO = 0x6E, T2_VK_F3 = 0x72, T2_VK_F5 = 0x74, T2_VK_F7 = 0x76, T2_VK_F8 = 0x77
};

/* ¿Está pulsada la tecla vk? */
typedef int (*Tmnt2TeclaFn)(void *ctx, int vk);

/* Las teclas de juego: jugador 0-3 y el bit de su puerto (0x01 izquierda, 0x02 derecha, 0x04 arriba, 0x08 abajo, 0x10 y 0x20 los
 * dos botones y 0x80 Start), o jugador -1 y el bit de la moneda. Acaba en una entrada con vk = 0 */
typedef struct {
    int jugador;
    u8  bit;
    int vk;
} Tmnt2Tecla;
extern const Tmnt2Tecla tmnt2_teclas[];

/* Pone las entradas de la placa según el teclado. Solo se conectan los `jugadores` del set (y sus monedas), y Start solo si el set
 * lo tiene (tmnt2_controles_de_set): lo demás queda suelto aunque se pulse */
void tmnt2_teclado_aplicar(Tmnt2 *g, int jugadores, int start, Tmnt2TeclaFn pulsada, void *ctx);

/* Las órdenes del programa, de una sola pulsación */
enum { T2_SALIR, T2_GUARDAR, T2_CARGAR, T2_REINICIAR, T2_PAUSA, T2_SILENCIO, T2_ORDENES };
extern const int tmnt2_orden_tecla[T2_ORDENES];

/* Las órdenes cuya tecla se acaba de pulsar (un bit por orden). `antes` guarda cómo estaban y empieza en cero */
unsigned tmnt2_teclado_ordenes(u8 antes[T2_ORDENES], Tmnt2TeclaFn pulsada, void *ctx);

/* Remuestreo lineal del audio estéreo. Se meten las muestras de la placa y se sacan las de la tarjeta; lo que no llega a dar una
 * muestra entera se queda para la siguiente vez, así que meter en trozos da lo mismo que meter de golpe */
#define T2_REM_CAP 16384u
typedef struct {
    int16_t cola[2 * T2_REM_CAP];
    size_t  n;          /* muestras en la cola */
    double  pos;        /* posición (en muestras de la cola) de la siguiente muestra de salida */
    double  razon;      /* muestras de entrada por muestra de salida */
} Tmnt2Remuestreo;

void tmnt2_remuestreo_iniciar(Tmnt2Remuestreo *r, u32 frec_entrada, u32 frec_salida);
/* Si no caben, se descarta lo que había (quien usa esto saca cada cuadro y no llega a llenarla) */
void tmnt2_remuestreo_meter(Tmnt2Remuestreo *r, const int16_t *muestras, size_t n);
/* Entrega hasta `max` muestras estéreo; devuelve cuántas */
size_t tmnt2_remuestreo_sacar(Tmnt2Remuestreo *r, int16_t *dst, size_t max);

#endif
