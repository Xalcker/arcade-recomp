/*
 * Vídeo de Snow Bros (ver snowbros_video.h). El formato de la lista de sprites y de los gráficos se comprobó contra las
 * capturas de MAME 0.289 (ficha, «Vídeo»).
 *
 * Cada sprite ocupa 8 bytes de la RAM de sprites (la que guarda un byte por palabra del 68000):
 *   3  bit 0: bit 8 de X; bit 1: bit 8 de Y; bit 2: posición relativa al sprite anterior; bits 4-7: paleta
 *   4  X (bits 0-7)
 *   5  Y (bits 0-7)
 *   6  número de tile (bits 0-7)
 *   7  bits 0-5: número de tile (bits 8-13); bit 6: volteo vertical; bit 7: volteo horizontal
 * X e Y tienen signo (9 bits); la posición relativa se suma a la del sprite anterior.
 */
#include <string.h>

#include "snowbros_video.h"

#define SB_TILES    (SB_GFX_TAM / 128u)

/* Un tile de 16 x 16 a 4 bits: cuatro de 8 x 8 en orden de columnas (arriba izquierda, abajo izquierda, arriba derecha y abajo
 * derecha), dos píxeles por byte, el de la izquierda en los 4 bits altos */
static u8 pixel(const u8 *t, int x, int y)
{
    const u8 *p = t + ((y >> 3) * 2 + (x >> 3)) * 32 + (y & 7) * 4 + (x & 7) / 2;
    return (u8)(x & 1 ? *p & 0x0F : *p >> 4);
}

static void sprite(const Snowbros *g, u8 *plumas, u32 codigo, u8 color, int volteo_x, int volteo_y, int x, int y)
{
    if (!(g->volteo & 0x80)) {      /* la pantalla volteada: el bit 15 de lo que se escribe en 0x400000, en 0 */
        x = 240 - x;
        y = 240 - y;
        volteo_x = !volteo_x;
        volteo_y = !volteo_y;
    }
    const u8 *t = g->gfx + (codigo % SB_TILES) * 128u;
    for (int j = 0; j < 16; j++) {
        int py = y + j - SB_LINEA_VISIBLE;
        if (py < 0 || py >= SB_ALTO) continue;
        int ty = volteo_y ? 15 - j : j;
        for (int i = 0; i < 16; i++) {
            int px = x + i;
            if (px < 0 || px >= SB_ANCHO) continue;
            u8 c = pixel(t, volteo_x ? 15 - i : i, ty);
            if (c) plumas[py * SB_ANCHO + px] = (u8)(color << 4 | c);
        }
    }
}

/* xBGR de 5 bits por color, expandidos a 8. Una entrada que el juego no ha escrito todavía (la RAM lee 0) se ve en MAME con
 * su color inicial: los 3 bits bajos del índice como rojo, verde y azul. En la placa la RAM arranca con basura; se imita a MAME
 * para que las capturas del arranque sean las mismas (se ven sprites de la prueba de RAM) */
static void a_rgb(const Snowbros *g, u8 pluma, u8 *rgb)
{
    if (!g->pal_escrita[pluma]) {
        for (int i = 0; i < 3; i++) rgb[i] = (u8)(pluma >> i & 1 ? 0xFF : 0);
        return;
    }
    u16 v = (u16)(g->pal[pluma * 2] << 8 | g->pal[pluma * 2 + 1]);
    for (int i = 0; i < 3; i++) {
        unsigned c = v >> (5 * i) & 31u;
        rgb[i] = (u8)(c << 3 | c >> 2);
    }
}

void snowbros_video_dibujar(const Snowbros *g, u8 *rgb)
{
    u8 plumas[SB_ANCHO * SB_ALTO];
    memset(plumas, SB_PLUMA_DE_FONDO, sizeof plumas);
    int x = 0, y = 0;
    for (u32 i = 0; i + 8 <= SB_SPR_TAM; i += 8) {
        const u8 *s = g->spr_vblank + i;
        int dx = s[4] | (s[3] & 1) << 8, dy = s[5] | (s[3] & 2) << 7;
        if (dx >= 0x100) dx -= 0x200;
        if (dy >= 0x100) dy -= 0x200;
        if (s[3] & 4) {
            x += dx;
            y += dy;
        } else {
            x = dx;
            y = dy;
        }
        sprite(g, plumas, (u32)(s[7] & 0x3F) << 8 | s[6], (u8)(s[3] >> 4), s[7] & 0x80, s[7] & 0x40, ((x & 0x1FF) ^ 0x100) - 0x100, ((y & 0x1FF) ^ 0x100) - 0x100);
    }
    for (int i = 0; i < SB_ANCHO * SB_ALTO; i++) a_rgb(g, plumas[i], rgb + i * 3);
}
