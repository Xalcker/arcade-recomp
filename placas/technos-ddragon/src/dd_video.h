/*
 * Vídeo de la placa technos-ddragon: un fondo de 512x512 con scroll, los sprites y, delante de todo, una capa de texto fija. Medido contra las
 * capturas de MAME 0.289 (technos/ddragon.cpp).
 *
 * Cada línea se dibuja al terminar, con lo que hay en ese momento en la memoria: el juego cambia el scroll y los sprites a media pantalla. La
 * paleta, en cambio, se mira una sola vez, al empezar el vblank.
 */
#ifndef DD_VIDEO_H
#define DD_VIDEO_H

#include "dd.h"

typedef struct DdVideo {
    u16 color[DD_ALTO][DD_ANCHO];           /* la imagen que se está dibujando: un número de color por píxel */
    u8  rgb[DD_ALTO * DD_ANCHO * 3];        /* la última que se terminó */
} DdVideo;

/* La placa las llama si g->fijo.video no es NULL: al terminar cada línea visible, y al empezar el vblank */
void dd_video_linea(const Dd *g, int linea);
void dd_video_terminar(const Dd *g);

/* La imagen entera con lo que hay ahora. Para después de cargar un estado, que no la lleva */
void dd_video_dibujar(const Dd *g);

#endif
