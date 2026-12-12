/* Configuración del juego (archivo simpsons.ini junto al ejecutable). */
#ifndef CONFIG_H
#define CONFIG_H

#define CFG_PLAYERS 4

enum {
    ACT_UP, ACT_DOWN, ACT_LEFT, ACT_RIGHT, ACT_ATTACK, ACT_JUMP, ACT_START, ACT_COIN,
    ACT_COUNT
};

typedef struct Config {
    char rom_dir[512];
    char coverage_file[512];
    int scale;       /* 1..6 */
    int fullscreen;
    int smooth;      /* filtro bilineal al escalar */
    int wide;        /* pantalla ancha 16:9 (columnas extra a los lados) */
    int mode;        /* KMODE_* */
    int audio;
    int volume;      /* 0..100 */
    int keys[CFG_PLAYERS][ACT_COUNT]; /* PK_* */
    unsigned mods;   /* MOD_* (src/mods/mods_flags.h); 0 = juego original */
    int mod_stage;   /* nivel inicial 1..8 (solo cuenta con MOD_STAGE) */
    char game_set[32]; /* versión del juego (id de romsets.def); "set=" en simpsons.ini */
} Config;

extern const char *const g_action_names[ACT_COUNT]; /* nombres para mostrar */

void config_defaults(Config *c);
int config_load(Config *c, const char *path);
int config_save(const Config *c, const char *path);

const char *key_name(int pk);
int key_from_name(const char *name);

#endif
