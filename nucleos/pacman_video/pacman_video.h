/*
 * El circuito de vídeo de Pac-Man, que llevan también otras placas de la época (Pengo): un plano de 36x28 losetas de 8x8 y 8 sprites de
 * 16x16. Cada píxel es un número de 2 bits que, con la paleta de su loseta o su sprite, da un color de la PROM. Escrito a partir de lo
 * medido en MAME 0.289 (ver PROCEDENCIA.md).
 *
 * La imagen sale como la dibuja el circuito, acostada: el monitor del mueble va girado 90 grados.
 */
#ifndef PACMAN_VIDEO_H
#define PACMAN_VIDEO_H

#include <stdint.h>

#define PACV_ANCHO 288
#define PACV_ALTO  224

/* Los bancos: cada uno tiene 256 losetas y 64 sprites, 4 KB de cada cosa. Pac-Man solo tiene el 0 de todo */
#define PACV_GFX_BANCO 0x1000u
enum {
    PACV_VOLTEO   = 1,          /* las losetas, de cabeza. Los sprites los mueve el juego */
    PACV_GRAFICOS = 2,          /* el segundo banco de losetas y de sprites */
    PACV_TABLA    = 4,          /* las paletas 32 a 63 */
    PACV_COLORES  = 8           /* los colores 16 a 31 */
};

/* Lo que se ve de la placa, seguido, para decir dónde cae una escritura */
enum {
    PACV_LOSETAS = 0x000,       /* 1 KB: la loseta de cada sitio */
    PACV_PALETAS = 0x400,       /* 1 KB: su paleta */
    PACV_FORMAS  = 0x800,       /* 16 bytes: la forma (y sus dos espejos) y la paleta de cada sprite */
    PACV_LUGARES = 0x810,       /* 16 bytes: dónde va cada uno */
    PACV_CONTROL = 0x820,       /* PACV_VOLTEO y los bancos */
    PACV_VISTA   = 0x821
};

/* Lo que se escribió ya cortado el cuadro: MAME lo corta a media instrucción, y lo que se escribe después no sale en su imagen. Va en el
 * estado de la placa y se vacía (tardes = 0) al empezar el cuadro */
typedef struct {
    uint8_t tardes;
    struct { uint16_t donde; uint8_t antes; } tarde[2];
} PacmanCorte;

/* El Z80 escribe en `donde` (PACV_*), donde está `antes`, en ese ciclo; el cuadro se corta en `fin` */
static inline void pacv_escribir(PacmanCorte *c, unsigned donde, uint8_t antes, uint64_t ciclo, uint64_t fin)
{
    if (ciclo < fin || c->tardes == 2) return;
    c->tarde[c->tardes].donde = (uint16_t)donde;
    c->tarde[c->tardes++].antes = antes;
}

typedef struct {
    const uint8_t *losetas, *paletas, *formas, *lugares;        /* las memorias de la placa */
    uint8_t control;
    const uint8_t *gfx_losetas, *gfx_sprites;   /* sus dibujos: PACV_GFX_BANCO de cada uno por banco, seguidos */
    const uint8_t *proms;       /* 32 bytes de colores y los de la tabla de paletas: 4 por paleta */
    int corridos;               /* cuántos de los primeros sprites salen un píxel más allá: 3 en Pac-Man */
    int girados;                /* 1: los sprites van girados 180 grados, ellos y su posición, como en la placa de Birdiy */
} PacmanVideo;

/* Dibuja la imagen en rgb (PACV_ANCHO * PACV_ALTO * 3 bytes, fila a fila) */
void pacv_dibujar(const PacmanVideo *p, const PacmanCorte *corte, uint8_t *rgb);

#endif
