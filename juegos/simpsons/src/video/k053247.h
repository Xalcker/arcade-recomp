/* Konami K053246/K053247 (sprites) y K053251 (prioridades/paletas). */
#ifndef K053247_H
#define K053247_H

#include <stdint.h>

typedef struct K053247 {
    uint8_t regs[8];        /* K053246 */
    uint16_t objram[0x800]; /* RAM interna de objetos (256 x 8 palabras) */
    uint8_t objcha;         /* línea OBJCHA (lectura de ROM) */
    const uint8_t *rom;     /* ROM de sprites (4 MB, ya intercalada) */
    uint32_t rom_mask;
    int dx, dy;
} K053247;

typedef struct K053251 {
    uint8_t regs[16];
    int palidx[5];
} K053251;

extern K053247 g_k053247;
extern K053251 g_k053251;

void k053247_reset(void);
void k053246_write(int off, uint8_t v);
uint8_t k053246_read(int off);
int k053246_irq_enabled(void);
/* DMA de la RAM de sprites del juego (bytes big-endian) a la RAM interna. */
void k053247_dma(const uint8_t *spriteram);

typedef struct SpriteCtx {
    int colorbase;   /* base de color (CI1) */
    int layerpri[3]; /* prioridades de las capas ya ordenadas */
} SpriteCtx;

/* xshift: columnas extra a la izquierda del área original (pantalla ancha; 0 = original). */
void k053247_draw(uint16_t *pens, uint8_t *prio, int stride, int clip_x0, int clip_x1,
                  int clip_y0, int clip_y1, const SpriteCtx *ctx, int xshift);

void k053251_reset(void);
void k053251_write(int off, uint8_t v);

/* Bit que marca una pluma como sombreada en el búfer de plumas. */
#define PEN_SHADOW 0x8000

#endif
