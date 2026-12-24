/*
 * Vídeo de X-Men: K052109 (tiles), K053246/K053247 (sprites) y K053251 (prioridad y bases de color), de nucleos/, mezclados
 * como hace la placa. La imagen es de 304 x 224: las columnas 8 a 311 y las líneas 16 a 239 de la trama.
 */
#ifndef XMEN_VIDEO_H
#define XMEN_VIDEO_H

#include "xmen.h"

#define XM_ANCHO 304
#define XM_ALTO  224

/* Dibuja la imagen del estado actual de la placa (se llama al empezar el vblank) en rgb: XM_ANCHO * XM_ALTO * 3 bytes */
void xmen_video_dibujar(const Xmen *g, u8 *rgb);

#endif
