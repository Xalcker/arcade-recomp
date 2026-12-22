/*
 * Menú superpuesto del juego (se abre con Esc durante la partida).
 * Portable: no usa nada de la plataforma. El bucle del juego traduce teclas y
 * botones a bits MI_*, llama a menu_input y ejecuta la acción que devuelve;
 * menu_draw dibuja el menú sobre una copia del cuadro de video.
 */
#ifndef MENU_H
#define MENU_H

#include <stddef.h>
#include <stdint.h>

/* Entradas del menú (un bit por pulsación, ya con repetición si aplica). */
enum {
    MI_UP = 1, MI_DOWN = 2, MI_LEFT = 4, MI_RIGHT = 8, MI_ACCEPT = 16, MI_BACK = 32
};

typedef enum MenuAction {
    MENU_NONE = 0,
    MENU_CLOSE,       /* cerrar el menú y seguir jugando */
    MENU_SLOT,        /* cambió la ranura (m->slot) */
    MENU_SAVE,        /* guardar estado en m->slot */
    MENU_LOAD,        /* cargar estado de m->slot */
    MENU_RESET,       /* reiniciar la partida */
    MENU_VOLUME,      /* cambió el volumen (m->volume, 0..100) */
    MENU_FULLSCREEN,  /* alternar pantalla completa */
    MENU_LAUNCHER,    /* volver al launcher (suspende la partida) */
    MENU_QUIT,        /* salir del juego */
    MENU_SETTINGS_APPLY, /* «Guardar y reiniciar» con ajustes distintos a los de la EEPROM (m->cfg) */
    MENU_MODS           /* cambió un mod (m->mods, m->mod_stage); se aplica al instante */
} MenuAction;

#define MENU_SLOTS 10
#define MENU_SETTINGS 8 /* debe coincidir con SETTINGS_COUNT (settings.h) */

typedef struct Menu {
    int open;
    int sel;
    int page;            /* 0 menú principal, 1 ajustes del juego, 2 mods */
    int msel;            /* fila elegida en la página de mods */
    uint32_t mods;       /* MOD_* (src/mods/mods_flags.h) */
    int mod_stage;       /* 1..8; 1 = empezar normal */
    int mods_off;        /* 1 = esta versión del juego no admite mods (ver menu_set_mods_off) */
    int ssel;            /* fila elegida en la página de ajustes */
    uint8_t cfg[MENU_SETTINGS];  /* índice de valor de cada ajuste (settings_get) */
    uint8_t cfg0[MENU_SETTINGS]; /* los de la EEPROM al abrir la página, para detectar cambios */
    int slot;            /* 0..MENU_SLOTS-1 */
    int volume;          /* 0..100 */
    int fullscreen;
    uint32_t used;       /* máscara de ranuras ocupadas */
    char message[96];    /* mensaje de resultado (UTF-8) */
} Menu;

/* Construye la fuente del menú a partir de la ROM de tiles del juego (formato
 * de k052109: 32 bytes por tile de 8x8, 4 bpp). Se puede llamar cada vez que se
 * cargan las ROM; no guarda el puntero. Con NULL (o ROM demasiado corta) el
 * menú usa la fuente incorporada font8x8. */
void menu_set_tiles(const uint8_t *tiles, size_t size);

void menu_open(Menu *m, int slot, int volume, int fullscreen, uint32_t used_mask);
void menu_set_message(Menu *m, const char *text_utf8);
/* Mods activos al abrir el menú (llamar después de menu_open). */
void menu_set_mods(Menu *m, uint32_t mods, int stage);
/* Marca que la versión del juego en curso no admite mods (los ganchos son del set principal); llamar
 * después de menu_open. «Mods» solo muestra un aviso. */
void menu_set_mods_off(Menu *m, int off);
/* Ajustes del juego: cargar desde / volcar a una imagen de EEPROM (settings.h).
 * menu_load_settings hay que llamarlo después de menu_open; menu_store_settings
 * no corrige la suma de verificación. */
void menu_load_settings(Menu *m, const uint8_t *nv);
void menu_store_settings(const Menu *m, uint8_t *nv);
MenuAction menu_input(Menu *m, unsigned keys);

/* Dibuja el menú sobre una copia atenuada de src (w x h, XRGB8888) en dst.
 * src y dst no deben ser el mismo búfer. */
void menu_draw(const Menu *m, const uint32_t *src, uint32_t *dst, int w, int h);

#endif
