/*
 * El vídeo (ver pengo_video.h). El circuito es nucleos/pacman_video: aquí solo se dice de dónde sale cada cosa.
 */
#include "pengo_video.h"

u8 pengo_video_control(const Pengo *g)
{
    static const struct { u8 salida, control; } BITS[] = {
        { PENGO_L_VOLTEO, PACV_VOLTEO }, { PENGO_L_GRAFICOS, PACV_GRAFICOS }, { PENGO_L_TABLA, PACV_TABLA }, { PENGO_L_COLORES, PACV_COLORES },
    };
    u8 c = 0;
    for (size_t i = 0; i < sizeof BITS / sizeof BITS[0]; i++) if (g->latch >> BITS[i].salida & 1) c |= BITS[i].control;
    return c;
}

void pengo_video_dibujar(const Pengo *g, u8 *rgb)
{
    const PacmanVideo p = {
        .losetas = g->ram + PENGO_VIDEO, .paletas = g->ram + PENGO_COLOR, .formas = g->ram + PENGO_SPRITES, .lugares = g->sprites_xy,
        .control = pengo_video_control(g), .gfx_losetas = g->gfx, .gfx_sprites = g->gfx + 2 * PACV_GFX_BANCO, .proms = g->proms,
    };
    pacv_dibujar(&p, &g->corte, rgb);
}
