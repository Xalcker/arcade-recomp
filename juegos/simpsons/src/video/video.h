/* Composición de la pantalla (capas + sprites + paleta). */
#ifndef VIDEO_H
#define VIDEO_H

#include <stdint.h>

#define SCREEN_W 288 /* área visible (MAME: columnas 112-399) */
#define SCREEN_X0 16 /* primera columna visible dentro del búfer interno de 320 */
#define SCREEN_H 224
#define SCREEN_Y0 16 /* primera línea visible */

/* Dibuja un cuadro completo en 'out' (SCREEN_W x SCREEN_H, XRGB8888). */
void video_render(uint32_t *out, const uint8_t *palette_ram);

/* Pantalla ancha: igual que video_render pero con 'extra' columnas más a cada lado
 * (0..VIDEO_WIDE_MAX); 'out' mide (SCREEN_W + 2*extra) x SCREEN_H. Con extra = 0 es
 * exactamente video_render. La imagen original se ve a 4:3 (píxeles no cuadrados), así
 * que VIDEO_WIDE_16_9 = 48 da 384x224, que se ve a 16:9. */
#define VIDEO_WIDE_MAX 64
#define VIDEO_WIDE_16_9 48
void video_render_wide(uint32_t *out, const uint8_t *palette_ram, int extra);

/* Lo que usa la máquina en cada vblank. Con g_video_wide == 0 es video_render. Con
 * g_video_wide = E > 0 además deja el cuadro ancho en g_video_wide_frame
 * ((SCREEN_W + 2E) x SCREEN_H); 'frame' recibe sus columnas centrales, que son
 * idénticas al cuadro original. Es un ajuste de presentación: no es estado. */
extern int g_video_wide;
extern uint32_t g_video_wide_frame[];
void video_render_frame(uint32_t *frame, const uint8_t *palette_ram);

/* Gancho opcional (NULL por omisión): se llama al empezar a componer cada cuadro,
 * con el estado de video exacto de ese instante. Lo usa simpsons-sprites. */
extern void (*g_video_hook)(const uint8_t *palette_ram);

#endif
