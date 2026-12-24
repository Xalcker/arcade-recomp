/*
 * Konami K052109 + K051962: el chip de tiles (tres capas de 8x8: FIX, A y B). Es el núcleo común del repo; lo usan Simpsons,
 * la placa konami-tmnt2 (TMNT2 y Sunset Riders) y X-Men. Ver PROCEDENCIA.md.
 *
 * RAM del chip (por capa 0=FIX, 1=A, 2=B):
 *   0x0000 + capa*0x800  atributo y color
 *   0x2000 + capa*0x800  código (byte bajo)
 *   0x1800/0x3800        tablas de scroll Y por columna (A y B); 0x180C/0x380C, el Y global
 *   0x1A00/0x3A00        tablas de scroll X (16 bits, byte bajo primero)
 *   0x1C00 modo de color, 0x1C80 modo de scroll, 0x1D00 IRQ, 0x1D80 y 0x1F00 bancos, 0x1E00 sub-banco de lectura de ROM,
 *   0x1E80 volteo.
 *
 * Lo que cambia de un juego a otro (cómo se arma el código y el color de un tile) es una función que pone el juego, como el
 * tile_callback de MAME.
 */
#ifndef K052109_H
#define K052109_H

#include <stdint.h>

/* El scroll de las capas A y B tal como queda al leerlo de la RAM del chip */
typedef struct K052109Scroll {
    uint16_t rowx[2][256]; /* X por línea de pantalla (capas A y B) */
    uint8_t coly[2][64];   /* Y por columna */
    uint8_t mode_row[2];   /* 0 = sin, 1 = bandas de 8, 2 = por línea */
    uint8_t mode_col[2];
    uint8_t globy[2];
    uint16_t globx[2];
} K052109Scroll;

typedef struct K052109 {
    uint8_t ram[0x6000];
    uint8_t romsubbank;
    uint8_t bankreg[4];
    uint8_t rmrd;          /* la CPU lee la ROM de caracteres */
    uint8_t irq_enable;    /* bit 2 de 0x1D00 */
    K052109Scroll scroll;  /* latcheado al final del vblank */
    const uint8_t *rom;    /* ROM de tiles: 32 bytes por tile, el byte 0 de cada fila es el plano de menos peso */
    uint32_t rom_mask;
} K052109;

/* La función del juego: con la capa (0 FIX, 1 A, 2 B), el banco (los 2 bits altos del registro de banco), el color (con la
 * sustitución de banco ya hecha) y el byte bajo del código, da el código del tile y su número de color de 16 plumas (sin la
 * base que pone el K053251). */
typedef void (*K052109Tile)(int capa, int banco, int color, uint8_t codigo_bajo, uint32_t *codigo, int *colsel);

/* Borra la RAM y los registros; la ROM y la máscara se conservan */
void k052109_reset(K052109 *k);

/* Lectura de la CPU. Con la línea RMRD (rmrd) puesta lee la ROM de tiles; para eso hace falta la función del juego */
uint8_t k052109_read(const K052109 *k, uint16_t off, K052109Tile tile);
void k052109_write(K052109 *k, uint16_t off, uint8_t v);

/* Copia el estado de scroll de la RAM (al final del vblank en Simpsons y X-Men) */
void k052109_latch_scroll(K052109 *k);

/* Lee el scroll de una copia de la RAM del chip (0x4000 bytes o más) */
void k052109_leer_scroll(const uint8_t *ram, K052109Scroll *s);

/* Los cuatro registros de banco que hay escritos en la RAM del chip (0x1D80 y 0x1F00) */
void k052109_leer_bancos(const uint8_t *ram, uint8_t bankreg[4]);

/* De dónde dibuja: la RAM, los bancos y el scroll pueden ser copias tomadas en momentos distintos */
typedef struct K052109Vista {
    const uint8_t *ram;
    const uint8_t *bankreg;
    const K052109Scroll *scroll;
    const uint8_t *rom;
    uint32_t rom_mask;
    K052109Tile tile;
    int volteo;            /* volteo de la pantalla (bit 0 de 0x1E80) */
    const uint8_t *codigo_alto; /* X-Men: byte alto del código de cada tile (0x1800 bytes, desde 0x4000 de la RAM del chip),
                                   que se suma al que da la función del juego; NULL: el juego no tiene RAM extra */
} K052109Vista;

/*
 * Dibuja una capa (0=FIX, 1=A, 2=B) sobre el búfer de plumas.
 *   y0, y1      líneas a dibujar (la línea de pantalla es la fila del búfer)
 *   width       columnas a dibujar, desde pens[y*stride + 0]
 *   colorbase   base de color (en códigos de 16 plumas) que da el K053251
 *   pri         bit que se suma al búfer de prioridad en los píxeles opacos
 *   xshift      columnas extra a la izquierda del área original (pantalla ancha; 0 = original)
 *   valido      si no es NULL, 2048 bytes (uno por tile de la capa): fuera de las columnas [vx0, vx1) del búfer, los tiles con
 *               0 no se dibujan (restos de la escena anterior en la pantalla ancha de Simpsons)
 */
void k052109_dibujar(const K052109Vista *v, int layer, uint16_t *pens, uint8_t *prio, int stride, int y0, int y1, int width,
                     int colorbase, uint8_t pri, int xshift, const uint8_t *valido, int vx0, int vx1);

#endif
