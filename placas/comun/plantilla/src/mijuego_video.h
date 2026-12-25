/*
 * El vídeo: la imagen de un fotograma, sacada de las memorias de la placa.
 */
#ifndef MIJUEGO_VIDEO_H
#define MIJUEGO_VIDEO_H

#include "mijuego.h"

#define MIJUEGO_ANCHO @ANCHO@
#define MIJUEGO_ALTO  @ALTO@

/* Dibuja la imagen en rgb (MIJUEGO_ANCHO * MIJUEGO_ALTO * 3 bytes, fila a fila) */
void mijuego_video_dibujar(const Mijuego *g, u8 *rgb);

#endif
