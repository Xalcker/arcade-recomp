/*
 * Vídeo de The Simpsons: K052109 (tres capas de tiles), K053246 y K053247 (sprites con zoom), K053251 (prioridad y bases de color) y la
 * paleta xBGR555 de 2048 colores con sombras. Los chips son los de nucleos/; aquí está cómo los mezcla la placa, según MAME 0.289
 * (konami/simpsons.cpp) y comprobado contra sus capturas.
 *
 * La imagen se dibuja entera al terminar el vblank, con lo que hay en ese momento, como en MAME (VIDEO_UPDATE_AFTER_VBLANK): lo que el
 * juego escriba después se ve en el cuadro siguiente. Los sprites son los que el K053246 copió al empezar ese vblank.
 */
#ifndef SIMPSONS_VIDEO_H
#define SIMPSONS_VIDEO_H

#include "simpsons.h"

#define SI_ANCHO 320
#define SI_ALTO  224

typedef struct SimpsonsVideo {
    u16 pen[SI_ANCHO * 256];    /* los números de color de cada línea de la trama */
    u8  pri[SI_ANCHO * 256];
    u16 pal[0x800];             /* la paleta de esa imagen; el bit 15, los colores sin escribir */
} SimpsonsVideo;

/* La placa la llama al terminar el vblank si g->fijo.video no es NULL. También sirve para ver la imagen después de cargar un estado, que
 * no la lleva */
void simpsons_video_dibujar(Simpsons *g);

/* La última imagen, en rgb: SI_ANCHO * SI_ALTO * 3 bytes */
void simpsons_video_imagen(const SimpsonsVideo *v, u8 *rgb);

#endif
