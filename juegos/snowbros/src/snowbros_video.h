/*
 * Vídeo de Snow Bros: el Kaneko Pandora dibuja toda la pantalla con sprites de 16 x 16. La imagen de un fotograma sale de la
 * RAM de sprites que había al empezar su vblank (g->spr_vblank) y de la paleta del final del fotograma.
 */
#ifndef SNOWBROS_VIDEO_H
#define SNOWBROS_VIDEO_H

#include "snowbros.h"

#define SB_ANCHO            256
#define SB_ALTO             224
#define SB_LINEA_VISIBLE    16          /* la primera línea visible, contada como la cuenta el hardware */
#define SB_PLUMA_DE_FONDO   0xF0        /* el color de lo que ningún sprite tapa */

/* Dibuja la imagen en rgb (SB_ANCHO * SB_ALTO * 3 bytes, fila a fila) */
void snowbros_video_dibujar(const Snowbros *g, u8 *rgb);

#endif
