/*
 * Texto y rectángulos sobre una capa de píxeles, sin SDL: lo usan el menú del juego y la lista del programa `arcade`. El texto es
 * UTF-8 y se dibuja con la fuente de 8x8 de fuente8x8.h; las letras con acento se componen sobre la letra sin él.
 */
#ifndef ARCADE_DIBUJO_H
#define ARCADE_DIBUJO_H

#include <stdint.h>

typedef struct {
    uint32_t *pixel;        /* ARGB8888, ancho x alto */
    int ancho, alto;
} Lienzo;

#define COL_PANEL   0xF00E1430u
#define COL_BORDE   0xFF6F8CFFu
#define COL_TEXTO   0xFFE4E4E4u
#define COL_BLANCO  0xFFFFFFFFu
#define COL_ELEGIDA 0xFF2850B8u
#define COL_VALOR   0xFF9CDCFFu
#define COL_MENSAJE 0xFFA6FFA6u
#define COL_PISTA   0xFF8C94B0u

/* Lo que se salga de la capa no se dibuja */
void dibujo_rectangulo(const Lienzo *l, int x, int y, int w, int h, uint32_t color);
void dibujo_marco(const Lienzo *l, int x, int y, int w, int h, uint32_t color);     /* solo el borde, de un píxel */
int dibujo_largo(const char *s);                                                    /* en píxeles: 8 por letra */
void dibujo_texto(const Lienzo *l, int x, int y, const char *s, uint32_t color);
void dibujo_centrado(const Lienzo *l, int y, const char *s, uint32_t color);

#endif
