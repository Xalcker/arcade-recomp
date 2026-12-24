/*
 * Konami K053246 + K053247: sprites con zoom. Núcleo común del repo (Simpsons y X-Men). Ver PROCEDENCIA.md.
 *
 * Lo que cambia de un juego a otro (la máscara de prioridad y el color que salen del atributo) es una función que pone el
 * juego, como el sprite_callback de MAME.
 */
#ifndef K053247_H
#define K053247_H

#include <stdint.h>

typedef struct K053247 {
    uint8_t regs[8];        /* K053246 */
    uint16_t objram[0x800]; /* RAM interna de objetos (256 x 8 palabras) */
    uint8_t objcha;         /* línea OBJCHA (lectura de ROM) */
    uint8_t muestreo_mame;  /* cómo se toma el píxel de un sprite con zoom: 1, como MAME (X-Men); 0, como venía de
                               Simpsons (ver PROCEDENCIA.md). Ocupa un hueco de relleno: el tamaño del estado no cambia */
    const uint8_t *rom;     /* ROM de sprites (ya intercalada) */
    uint32_t rom_mask;
    int dx, dy;
} K053247;

/* La función del juego: con el contexto que pone el juego y el atributo del sprite (palabra 6), da la máscara de prioridad
 * (un bit por cada valor del búfer de prioridad que tapa al sprite) y el color de 16 plumas. */
typedef void (*K053247Sprite)(const void *ctx, int attr, uint32_t *pmask, int *color);

/* Bit que marca una pluma como sombreada en el búfer de plumas */
#define PEN_SHADOW 0x8000

/* Borra registros y RAM de objetos; la ROM, la máscara, los desplazamientos y el muestreo se conservan */
void k053247_reset(K053247 *k);
void k053246_write(K053247 *k, int off, uint8_t v);
/* Lectura de la ROM de sprites (con objcha puesta); 0 si no */
uint8_t k053246_read(const K053247 *k, int off);
int k053246_irq_enabled(const K053247 *k);
/* DMA de la RAM de sprites del juego (bytes big-endian, 256 sprites de 16 bytes) a la RAM interna */
void k053247_dma(K053247 *k, const uint8_t *spriteram);

/*
 * Dibuja la lista de sprites sobre el búfer de plumas, recortando a [clip_x0, clip_x1) x [clip_y0, clip_y1).
 *   xshift   columnas extra a la izquierda del área original (pantalla ancha; 0 = original)
 */
void k053247_draw(const K053247 *k, uint16_t *pens, uint8_t *prio, int stride, int clip_x0, int clip_x1, int clip_y0,
                  int clip_y1, K053247Sprite sprite, const void *ctx, int xshift);

#endif
