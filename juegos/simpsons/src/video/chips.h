/*
 * Los chips de vídeo de The Simpsons (los núcleos de nucleos/) y lo que es de este juego: las funciones de tiles y de sprites
 * y la sombra de escrituras de la pantalla ancha.
 */
#ifndef SIMPSONS_CHIPS_H
#define SIMPSONS_CHIPS_H

#include <stdint.h>

#include "k052109.h"
#include "k053247.h"
#include "k053251.h"

extern K052109 g_k052109;
extern K053247 g_k053247;
extern K053251 g_k053251;

/* Contexto de la función de sprites */
typedef struct SpriteCtx {
    int colorbase;   /* base de color (CI1) */
    int layerpri[3]; /* prioridades de las capas ya ordenadas */
} SpriteCtx;

void simpsons_tile(int capa, int banco, int color, uint8_t codigo_bajo, uint32_t *codigo, int *colsel);
void simpsons_sprite(const void *ctx, int attr, uint32_t *pmask, int *color);

/* El K052109 con la sombra de la pantalla ancha */
void simpsons_k052109_reset(void);
void simpsons_k052109_write(uint16_t off, uint8_t v);
void simpsons_k052109_latch(void);

/* Sombra de escrituras de la pantalla ancha (solo presentación, fuera del estado de la máquina). Se llama sin información de
 * la escena (arranque o estado cargado) y deja todo como válido. */
void k052109_shadow_reset(void);

/* Para dibujar: los 2048 tiles de la capa A o B (1 o 2) que se escribieron en esta escena */
const uint8_t *simpsons_sombra(int layer);

#endif
