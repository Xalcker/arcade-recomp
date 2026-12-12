/* Lectura y escritura de simpsons.ini (formato clave=valor). */
#include "config.h"
#include "../platform/platform.h"
#include "../cpu/kruntime.h"
#include "../mods/mods.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef SIMPSONS_DEFAULT_ROM_DIR
#define SIMPSONS_DEFAULT_ROM_DIR "simpsons"
#endif
#ifndef SIMPSONS_DEFAULT_COV
#define SIMPSONS_DEFAULT_COV "simpsons_cov.txt"
#endif

const char *const g_action_names[ACT_COUNT] = {
    "Arriba", "Abajo", "Izquierda", "Derecha", "Ataque", "Salto", "Start", "Moneda"
};

static const char *const s_act_keys[ACT_COUNT] = {
    "up", "down", "left", "right", "attack", "jump", "start", "coin"
};

static const char *const s_modes[4] = { "recomp", "discover", "interp", "validate" };

static const struct { int pk; const char *name; } s_names[] = {
    { PK_ESCAPE, "Escape" }, { PK_ENTER, "Enter" }, { PK_SPACE, "Space" }, { PK_TAB, "Tab" },
    { PK_BACKSPACE, "Backspace" }, { PK_LEFT, "Left" }, { PK_RIGHT, "Right" }, { PK_UP, "Up" },
    { PK_DOWN, "Down" }, { PK_LSHIFT, "LShift" }, { PK_RSHIFT, "RShift" }, { PK_LCTRL, "LCtrl" },
    { PK_RCTRL, "RCtrl" }, { PK_LALT, "LAlt" }, { PK_RALT, "RAlt" }, { PK_INSERT, "Insert" },
    { PK_DELETE, "Delete" }, { PK_HOME, "Home" }, { PK_END, "End" }, { PK_PAGEUP, "PageUp" },
    { PK_PAGEDOWN, "PageDown" }, { PK_F1, "F1" }, { PK_F2, "F2" }, { PK_F3, "F3" }, { PK_F4, "F4" },
    { PK_F5, "F5" }, { PK_F6, "F6" }, { PK_F7, "F7" }, { PK_F8, "F8" }, { PK_F9, "F9" },
    { PK_F10, "F10" }, { PK_F11, "F11" }, { PK_F12, "F12" }, { PK_KP0, "Num0" }, { PK_KP1, "Num1" },
    { PK_KP2, "Num2" }, { PK_KP3, "Num3" }, { PK_KP4, "Num4" }, { PK_KP5, "Num5" }, { PK_KP6, "Num6" },
    { PK_KP7, "Num7" }, { PK_KP8, "Num8" }, { PK_KP9, "Num9" }, { PK_KP_PLUS, "Num+" },
    { PK_KP_MINUS, "Num-" }, { PK_KP_MUL, "Num*" }, { PK_KP_DIV, "Num/" }, { PK_KP_DOT, "Num." },
    { PK_KP_ENTER, "NumEnter" },
};

const char *key_name(int pk)
{
    static char one[2][2];
    static int slot;
    if ((pk >= 'A' && pk <= 'Z') || (pk >= '0' && pk <= '9')) {
        slot ^= 1;
        one[slot][0] = (char)pk;
        one[slot][1] = 0;
        return one[slot];
    }
    for (size_t i = 0; i < sizeof s_names / sizeof s_names[0]; i++)
        if (s_names[i].pk == pk)
            return s_names[i].name;
    return "-";
}

static int str_ieq(const char *a, const char *b)
{
    while (*a && *b) {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b))
            return 0;
        a++, b++;
    }
    return *a == *b;
}

int key_from_name(const char *name)
{
    if (name[0] && !name[1]) {
        int ch = toupper((unsigned char)name[0]);
        if ((ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9'))
            return ch;
    }
    for (size_t i = 0; i < sizeof s_names / sizeof s_names[0]; i++)
        if (str_ieq(s_names[i].name, name))
            return s_names[i].pk;
    return PK_NONE;
}

void config_defaults(Config *c)
{
    static const int def[CFG_PLAYERS][ACT_COUNT] = {
        { PK_UP, PK_DOWN, PK_LEFT, PK_RIGHT, 'Z', 'X', '1', '5' },
        { 'R', 'F', 'D', 'G', 'A', 'S', '2', '6' },
        { 'I', 'K', 'J', 'L', 'N', 'M', '3', '7' },
        { PK_KP8, PK_KP5, PK_KP4, PK_KP6, PK_KP1, PK_KP2, '4', '8' },
    };
    memset(c, 0, sizeof(*c));
    snprintf(c->rom_dir, sizeof c->rom_dir, "%s", SIMPSONS_DEFAULT_ROM_DIR);
    snprintf(c->coverage_file, sizeof c->coverage_file, "%s", SIMPSONS_DEFAULT_COV);
    c->scale = 3;
    c->fullscreen = 0;
    c->smooth = 0;
    c->wide = 0;
    c->mode = KMODE_RECOMP;
    c->audio = 1;
    c->volume = 80;
    c->mods = 0;
    c->mod_stage = 1;
    snprintf(c->game_set, sizeof c->game_set, "simpsons");
    memcpy(c->keys, def, sizeof def);
}

static char *trim(char *s)
{
    while (isspace((unsigned char)*s))
        s++;
    char *e = s + strlen(s);
    while (e > s && isspace((unsigned char)e[-1]))
        *--e = 0;
    return s;
}

static int clampi(int v, int lo, int hi)
{
    return v < lo ? lo : v > hi ? hi : v;
}

int config_load(Config *c, const char *path)
{
    FILE *f = fopen(path, "r");
    if (!f)
        return -1;
    char line[1024];
    while (fgets(line, sizeof line, f)) {
        char *s = trim(line);
        if (!*s || *s == '#' || *s == ';' || *s == '[')
            continue;
        char *eq = strchr(s, '=');
        if (!eq)
            continue;
        *eq = 0;
        char *k = trim(s), *v = trim(eq + 1);
        if (!strcmp(k, "rom_dir"))
            snprintf(c->rom_dir, sizeof c->rom_dir, "%s", v);
        else if (!strcmp(k, "set"))
            snprintf(c->game_set, sizeof c->game_set, "%s", v);
        else if (!strcmp(k, "coverage_file"))
            snprintf(c->coverage_file, sizeof c->coverage_file, "%s", v);
        else if (!strcmp(k, "scale"))
            c->scale = clampi(atoi(v), 1, 6);
        else if (!strcmp(k, "fullscreen"))
            c->fullscreen = atoi(v) != 0;
        else if (!strcmp(k, "wide"))
            c->wide = atoi(v) != 0;
        else if (!strcmp(k, "smooth"))
            c->smooth = atoi(v) != 0;
        else if (!strcmp(k, "audio"))
            c->audio = atoi(v) != 0;
        else if (!strcmp(k, "volume"))
            c->volume = clampi(atoi(v), 0, 100);
        else if (!strcmp(k, "mods")) {
            uint32_t fl = 0;
            int st = c->mod_stage;
            char perr[128];
            if (!mods_parse(v, &fl, &st, perr, sizeof perr)) {
                c->mods = fl;
                c->mod_stage = st;
            }
        } else if (!strcmp(k, "mode")) {
            for (int i = 0; i < 4; i++)
                if (!strcmp(v, s_modes[i]))
                    c->mode = i;
        } else if (k[0] == 'p' && k[1] >= '1' && k[1] <= '4' && k[2] == '_') {
            int p = k[1] - '1';
            for (int a = 0; a < ACT_COUNT; a++)
                if (!strcmp(k + 3, s_act_keys[a])) {
                    int pk = key_from_name(v);
                    c->keys[p][a] = pk;
                }
        }
    }
    fclose(f);
    return 0;
}

int config_save(const Config *c, const char *path)
{
    FILE *f = fopen(path, "w");
    if (!f)
        return -1;
    fprintf(f, "# Configuración de The Simpsons (recompilación estática)\n");
    fprintf(f, "rom_dir=%s\n", c->rom_dir);
    fprintf(f, "set=%s\n", c->game_set);
    fprintf(f, "coverage_file=%s\n", c->coverage_file);
    fprintf(f, "scale=%d\nfullscreen=%d\nsmooth=%d\nwide=%d\n", c->scale, c->fullscreen, c->smooth, c->wide);
    fprintf(f, "mode=%s\naudio=%d\nvolume=%d\n", s_modes[c->mode & 3], c->audio, c->volume);
    {
        char mt[160];
        mods_format(c->mods, c->mod_stage, mt, sizeof mt);
        fprintf(f, "\n# Mods (vacío = juego original): vidas, invencible, nivel=N (1-8)\n");
        fprintf(f, "mods=%s\n", mt);
    }
    fprintf(f, "\n# Teclas: letras, dígitos, Left/Right/Up/Down, F1..F12, Num0..Num9, Space, Enter...\n");
    for (int p = 0; p < CFG_PLAYERS; p++)
        for (int a = 0; a < ACT_COUNT; a++)
            fprintf(f, "p%d_%s=%s\n", p + 1, s_act_keys[a], key_name(c->keys[p][a]));
    fclose(f);
    return 0;
}
