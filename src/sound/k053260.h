/* Konami K053260: 4 voces PCM/ADPCM + latches de comunicación. */
#ifndef K053260_H
#define K053260_H

#include <stdint.h>

typedef struct K053260Voice {
    uint32_t start, length, position, counter;
    uint16_t pitch;
    uint8_t volume, pan, loop, kadpcm, reverse, playing;
    int8_t output;
} K053260Voice;

typedef struct K053260 {
    uint8_t portdata[4];
    uint8_t keyon, mode;
    K053260Voice v[4];
    const uint8_t *rom;
    uint32_t rom_size;
} K053260;

extern K053260 g_k053260;

void k053260_reset(void);
void k053260_main_write(int off, uint8_t v);
uint8_t k053260_main_read(int off);
void k053260_write(int off, uint8_t v);
uint8_t k053260_read(int off);
/* Genera una muestra estéreo (frecuencia = reloj/64). */
void k053260_sample(int32_t *l, int32_t *r);

#endif
