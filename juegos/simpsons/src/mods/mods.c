/* Estado, interpretación de opciones y parches por cuadro de los mods. */
#include "mods.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

uint32_t g_mods;
int g_mod_stage = 1;

void mods_set(uint32_t flags, int stage)
{
    if (stage < MOD_STAGE_MIN)
        stage = MOD_STAGE_MIN;
    if (stage > MOD_STAGE_MAX)
        stage = MOD_STAGE_MAX;
    g_mod_stage = stage;
    g_mods = flags & (MOD_LIVES | MOD_INVINCIBLE | MOD_STAGE);
}

static const struct { const char *name; uint32_t bit; const char *label; } s_mods[] = {
    { "vidas", MOD_LIVES, "Vidas infinitas" },
    { "invencible", MOD_INVINCIBLE, "Invencibilidad" },
    { "nivel", MOD_STAGE, "Empezar en el nivel..." },
};

const char *mods_label(uint32_t bit)
{
    for (size_t i = 0; i < sizeof s_mods / sizeof s_mods[0]; i++)
        if (s_mods[i].bit == bit)
            return s_mods[i].label;
    return "";
}

static int tok_eq(const char *a, size_t n, const char *b)
{
    if (strlen(b) != n)
        return 0;
    for (size_t i = 0; i < n; i++)
        if (tolower((unsigned char)a[i]) != b[i])
            return 0;
    return 1;
}

int mods_parse(const char *spec, uint32_t *flags, int *stage, char *err, int errlen)
{
    uint32_t fl = 0;
    int st = *stage;
    const char *p = spec;
    while (*p) {
        while (*p == ' ' || *p == ',' || *p == '\t')
            p++;
        if (!*p)
            break;
        const char *q = p;
        while (*q && *q != ',' && *q != ' ' && *q != '\t')
            q++;
        const char *eq = memchr(p, '=', (size_t)(q - p));
        size_t nlen = (size_t)((eq ? eq : q) - p);
        int found = 0;
        for (size_t i = 0; i < sizeof s_mods / sizeof s_mods[0]; i++) {
            if (!tok_eq(p, nlen, s_mods[i].name))
                continue;
            found = 1;
            fl |= s_mods[i].bit;
            if (s_mods[i].bit == MOD_STAGE) {
                if (!eq || eq + 1 >= q) {
                    snprintf(err, (size_t)errlen, "«nivel» necesita un número del %d al %d (nivel=3)", MOD_STAGE_MIN,
                             MOD_STAGE_MAX);
                    return -1;
                }
                int v = atoi(eq + 1);
                if (v < MOD_STAGE_MIN || v > MOD_STAGE_MAX) {
                    snprintf(err, (size_t)errlen, "el nivel debe estar entre %d y %d", MOD_STAGE_MIN, MOD_STAGE_MAX);
                    return -1;
                }
                st = v;
            } else if (eq) {
                snprintf(err, (size_t)errlen, "«%.*s» no lleva valor", (int)nlen, p);
                return -1;
            }
            break;
        }
        if (!found) {
            snprintf(err, (size_t)errlen, "mod desconocido «%.*s» (opciones: vidas, invencible, nivel=N)",
                     (int)nlen, p);
            return -1;
        }
        p = q;
    }
    *flags = fl;
    *stage = st;
    return 0;
}

void mods_format(uint32_t flags, int stage, char *out, int outlen)
{
    size_t n = 0;
    out[0] = 0;
    for (size_t i = 0; i < sizeof s_mods / sizeof s_mods[0]; i++) {
        if (!(flags & s_mods[i].bit))
            continue;
        int w;
        if (s_mods[i].bit == MOD_STAGE)
            w = snprintf(out + n, (size_t)outlen - n, "%snivel=%d", n ? "," : "", stage);
        else
            w = snprintf(out + n, (size_t)outlen - n, "%s%s", n ? "," : "", s_mods[i].name);
        if (w < 0 || (size_t)w >= (size_t)outlen - n)
            break;
        n += (size_t)w;
    }
}

/* RAM de trabajo (0x4000-0x5FFF) del juego:
 *  4803  estado principal; cada nivel jugable tiene el suyo. Se observaron
 *        2 = Downtown Springfield (nivel 1), 4 = Krustyland, 6 = cementerio,
 *        7 = planta con plataforma, 8 = taberna de Moe, 9 = Springfield Butte,
 *        11 = Dreamland, 13 = Channel 6, 14 = mansión. Los estados 3, 5, 10
 *        y 12 no son niveles: el juego los salta o son pantallas de transición;
 *  4804  subestado dentro del estado principal (4 = jugando).
 * Poner 4803 = estado del nivel y 4804 = 0 hace que el juego cargue ese nivel con
 * los jugadores ya iniciados (vidas y energía), igual que al terminar el anterior. */
#define RAM_STATE (0x4803 - 0x4000)
#define RAM_SUBSTATE (0x4804 - 0x4000)
static const uint8_t k_stage_state[MOD_STAGE_MAX + 1] = { 0, 2, 4, 6, 7, 8, 9, 11, 13 };

void mods_frame(Machine *m)
{
    if (!g_mods)
        return;
    if ((g_mods & MOD_STAGE) && g_mod_stage > 1 && m->ram[RAM_STATE] == 2 && m->ram[RAM_SUBSTATE] == 4) {
        /* primer cuadro jugable del nivel 1: saltar al nivel elegido */
        m->ram[RAM_STATE] = k_stage_state[g_mod_stage < MOD_STAGE_MIN ? MOD_STAGE_MIN : g_mod_stage > MOD_STAGE_MAX ? MOD_STAGE_MAX : g_mod_stage];
        m->ram[RAM_SUBSTATE] = 0;
    }
}
