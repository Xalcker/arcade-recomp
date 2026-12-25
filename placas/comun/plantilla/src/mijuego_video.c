/*
 * El vídeo (ver mijuego_video.h).
 */
#include <string.h>

#include "mijuego_video.h"

/* POR COMPLETAR (G4): paleta, planos y sprites. Hasta entonces, la pantalla en negro */
void mijuego_video_dibujar(const Mijuego *g, u8 *rgb)
{
    (void)g;
    memset(rgb, 0, MIJUEGO_ANCHO * MIJUEGO_ALTO * 3);
}
