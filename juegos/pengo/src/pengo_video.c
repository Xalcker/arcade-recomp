/*
 * El vídeo (ver pengo_video.h).
 */
#include <string.h>

#include "pengo_video.h"

/* POR COMPLETAR (G4): paleta, planos y sprites. Hasta entonces, la pantalla en negro */
void pengo_video_dibujar(const Pengo *g, u8 *rgb)
{
    (void)g;
    memset(rgb, 0, PENGO_ANCHO * PENGO_ALTO * 3);
}
