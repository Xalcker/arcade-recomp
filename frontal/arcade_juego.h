/*
 * El contrato entre `frontal` (lo común a todos los juegos: ventana, audio, controles, estados) y cada juego (docs/ESTANDAR.md).
 * Cada juego define `arcade_juego` en juegos/<id>/driver.c y `frontal` pone el main.
 *
 * El driver y la placa no abren ventanas, no llaman a SDL ni al sistema, no definen teclas ni guardan archivos: eso es de
 * `frontal`. Todo se llama desde un solo hilo.
 */
#ifndef ARCADE_JUEGO_H
#define ARCADE_JUEGO_H

#include <stddef.h>
#include <stdint.h>

#define ARCADE_JUGADORES 4

/* Los controles de un jugador, un bit cada uno. El driver ignora los que su placa o su set no tengan */
enum {
    ARCADE_IZQ = 1, ARCADE_DER = 2, ARCADE_ARR = 4, ARCADE_ABA = 8,
    ARCADE_B1 = 16, ARCADE_B2 = 32, ARCADE_B3 = 64, ARCADE_B4 = 128,
    ARCADE_START = 256
};

typedef struct {
    uint16_t jugador[ARCADE_JUGADORES];
    uint8_t monedas;            /* bit j: la moneda del jugador j está entrando */
} ArcadeEntradas;

typedef struct ArcadeJuego {
    const char *id;             /* el de juegos/<id> */
    const char *set;            /* el set que se abre si no se pide otro: el preparado al compilar */
    int ancho, alto;            /* píxeles de la imagen; se muestra en 4:3 */
    double cuadros_por_segundo;
    int frecuencia_audio;       /* muestras por segundo de lo que entrega audio() */

    /* Carga las ROM del set. `interprete` != 0 pide no usar el código recompilado. NULL y un mensaje en err si falla */
    void *(*abrir)(const char *roms, const char *set, int interprete, char *err, size_t errn);
    void (*cerrar)(void *m);
    int (*recompilado)(const void *m);              /* 1 si corre código recompilado */
    /* Enciende la placa con la memoria no volátil guardada (n bytes). Si nv es NULL o n no es su tamaño, con la de fábrica */
    void (*encender)(void *m, const uint8_t *nv, size_t n);
    void (*reiniciar)(void *m);
    void (*cuadro)(void *m, const ArcadeEntradas *e);
    const uint32_t *(*imagen)(void *m);             /* XRGB8888, ancho x alto, filas de arriba abajo */
    /* Saca hasta `max` muestras estéreo (izquierda, derecha) pendientes y devuelve cuántas. Se llama hasta que dé 0 */
    size_t (*audio)(void *m, int16_t *dst, size_t max);
    /* El estado completo, entre dos cuadros. estado_tam: lo máximo que puede ocupar. estado_guardar: los bytes escritos, o 0 si
     * falla. estado_cargar: 0 si va bien; si no, 1, un mensaje en err y la placa queda como estaba */
    size_t (*estado_tam)(const void *m);
    size_t (*estado_guardar)(const void *m, uint8_t *dst, size_t n);
    int (*estado_cargar)(void *m, const uint8_t *src, size_t n, char *err, size_t errn);
    size_t (*nv)(const void *m, uint8_t *dst, size_t max);   /* la memoria no volátil actual; devuelve los bytes */
    void (*resumen)(const void *m, char *dst, size_t n);     /* una línea que se escribe al salir; puede ser NULL */
} ArcadeJuego;

extern const ArcadeJuego arcade_juego;

#endif
