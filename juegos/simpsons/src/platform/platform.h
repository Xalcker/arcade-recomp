/*
 * Capa de plataforma: ventana, video, audio, teclado y mandos.
 * Lo único que hay que reescribir para portar el juego a otro sistema
 * (ver platform_win32.c). El resto del código es C99 portable.
 */
#ifndef PLATFORM_H
#define PLATFORM_H

#include <stdint.h>

/* Códigos de tecla portables. Letras y dígitos usan su ASCII en mayúscula
 * ('A'..'Z', '0'..'9'); el resto empieza en 0x100. */
enum {
    PK_NONE = 0,
    PK_ESCAPE = 0x100, PK_ENTER, PK_SPACE, PK_TAB, PK_BACKSPACE,
    PK_LEFT, PK_RIGHT, PK_UP, PK_DOWN,
    PK_LSHIFT, PK_RSHIFT, PK_LCTRL, PK_RCTRL, PK_LALT, PK_RALT,
    PK_INSERT, PK_DELETE, PK_HOME, PK_END, PK_PAGEUP, PK_PAGEDOWN,
    PK_F1, PK_F2, PK_F3, PK_F4, PK_F5, PK_F6, PK_F7, PK_F8, PK_F9, PK_F10, PK_F11, PK_F12,
    PK_KP0, PK_KP1, PK_KP2, PK_KP3, PK_KP4, PK_KP5, PK_KP6, PK_KP7, PK_KP8, PK_KP9,
    PK_KP_PLUS, PK_KP_MINUS, PK_KP_MUL, PK_KP_DIV, PK_KP_DOT, PK_KP_ENTER,
    PK_COUNT
};

/* Botones de mando (estilo XInput) */
enum {
    PAD_UP = 0x0001, PAD_DOWN = 0x0002, PAD_LEFT = 0x0004, PAD_RIGHT = 0x0008,
    PAD_START = 0x0010, PAD_BACK = 0x0020,
    PAD_LB = 0x0100, PAD_RB = 0x0200,
    PAD_A = 0x1000, PAD_B = 0x2000, PAD_X = 0x4000, PAD_Y = 0x8000
};
#define PLAT_MAX_PADS 4

/* Video: abre la ventana del juego para un búfer de w x h píxeles XRGB8888
 * que se muestra con la relación de aspecto de plat_video_set_aspect (4:3 si no
 * se cambia). */
void plat_video_set_aspect(int num, int den);
int plat_video_open(const char *title, int w, int h, int scale, int fullscreen, int smooth);
void plat_video_close(void);
void plat_video_present(const uint32_t *px, int w, int h);
void plat_video_set_fullscreen(int on);
int plat_video_fullscreen(void);
void plat_video_set_title(const char *title);

/* Audio estéreo de 16 bits con cola de reproducción. */
int plat_audio_open(int rate);
void plat_audio_close(void);
void plat_audio_write(const int16_t *stereo, int frames);
int plat_audio_queued(void); /* cuadros de audio pendientes de reproducir */

/* Eventos y entrada. plat_pump_events devuelve 0 si se cerró la ventana. */
int plat_pump_events(void);
int plat_key_down(int key);
int plat_key_pressed(int key); /* flanco de bajada desde el último pump */
uint32_t plat_pad_buttons(int index);

/* Tiempo y utilidades */
double plat_time(void);
void plat_sleep(double seconds);
void plat_message(const char *title, const char *text, int is_error);
int plat_exe_dir(char *buf, int len); /* sin separador final */
int plat_make_dir(const char *path);
const char *plat_path_sep(void);

/* Punto de entrada portable; la plataforma lo llama con argumentos en UTF-8. */
int app_main(int argc, char **argv);

#endif
