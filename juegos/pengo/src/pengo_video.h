/*
 * El vídeo: la imagen de un fotograma, sacada de las memorias de la placa.
 */
#ifndef PENGO_VIDEO_H
#define PENGO_VIDEO_H

#include "pengo.h"

#define PENGO_ANCHO 288
#define PENGO_ALTO  224

/* Dibuja la imagen en rgb (PENGO_ANCHO * PENGO_ALTO * 3 bytes, fila a fila) */
void pengo_video_dibujar(const Pengo *g, u8 *rgb);

#endif
