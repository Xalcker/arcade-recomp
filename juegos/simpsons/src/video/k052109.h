/* Konami K052109 + K051962: tres capas de tiles 8x8 (FIX, A, B). */
#ifndef K052109_H
#define K052109_H

#include <stdint.h>

typedef struct K052109 {
    uint8_t ram[0x6000];
    uint8_t romsubbank;
    uint8_t bankreg[4];
    uint8_t rmrd;          /* la CPU lee la ROM de caracteres */
    uint8_t irq_enable;    /* bit 2 de 0x1D00 */
    /* scroll latcheado al final del vblank */
    uint16_t rowx[2][256]; /* X por línea de pantalla (capas A y B) */
    uint8_t coly[2][64];   /* Y por columna */
    uint8_t mode_row[2];   /* 0 = sin, 1 = bandas de 8, 2 = por línea */
    uint8_t mode_col[2];
    uint8_t globy[2];
    uint16_t globx[2];
    const uint8_t *rom;    /* ROM de tiles (1 MB) */
    uint32_t rom_mask;
} K052109;

extern K052109 g_k052109;

void k052109_reset(void);
uint8_t k052109_read(uint16_t off);
void k052109_write(uint16_t off, uint8_t v);
void k052109_latch_scroll(void);

/* Sombra de escrituras de la pantalla ancha (solo presentación, fuera del estado de la máquina).
 * Se llama sin información de la escena: arranque o estado cargado; deja todo como válido. */
void k052109_shadow_reset(void);

/* Dibuja la capa (0=FIX, 1=A, 2=B) sobre el búfer de plumas.
 * colorbase: base de color (en códigos de 16 colores) que da el K053251.
 * pri: bit que se suma al búfer de prioridad en los píxeles opacos.
 * xshift: columnas extra a la izquierda del área original (pantalla ancha; 0 = original). */
void k052109_draw(int layer, uint16_t *pens, uint8_t *prio, int stride,
                  int y0, int y1, int width, int colorbase, uint8_t pri, int xshift);

#endif
