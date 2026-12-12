/*
 * Menú superpuesto del juego: lógica y dibujo. Ver menu.h.
 * Todo el texto es UTF-8; se decodifica al dibujar con la fuente de 8x8 del
 * propio juego (leída de la ROM de tiles con menu_set_tiles) o, si no hay
 * ROM, con font8x8.
 */
#include "menu.h"
#include "font8x8.h"
#include "../machine/settings.h"
#include "../mods/mods_flags.h"
#include <stdio.h>
#include <string.h>

enum { I_CONT, I_SAVE, I_LOAD, I_RESET, I_VOL, I_FULL, I_SETTINGS, I_MODS, I_LAUNCH, I_QUIT, I_COUNT };

static const char *const k_labels[I_COUNT] = {
    "Continuar", "Guardar estado", "Cargar estado", "Reiniciar partida",
    "Volumen", "Pantalla completa", "Ajustes del juego", "Mods", "Volver al launcher", "Salir del juego"
};

/* Página de mods: vidas, invencibilidad, nivel inicial y «Volver». */
enum { M_LIVES, M_INVINCIBLE, M_STAGE, M_BACK, M_COUNT };
static const char *const k_mod_labels[M_COUNT] = {
    "Vidas infinitas", "Invencibilidad", "Empezar en el nivel", "Volver"
};
#define MOD_STAGE_LAST 8 /* igual a MOD_STAGE_MAX (mods.h) */

/* Página de ajustes: una fila por ajuste, más «Guardar y reiniciar» y «Volver». */
#define S_APPLY MENU_SETTINGS
#define S_BACK (MENU_SETTINGS + 1)
#define S_COUNT (MENU_SETTINGS + 2)

#if MENU_SETTINGS != SETTINGS_COUNT
#error MENU_SETTINGS debe ser igual a SETTINGS_COUNT
#endif

#define VOLUME_STEP 5

/* ------------------------------------------------------------------ */
/* Lógica                                                               */
/* ------------------------------------------------------------------ */

void menu_open(Menu *m, int slot, int volume, int fullscreen, uint32_t used_mask)
{
    m->open = 1;
    m->sel = I_CONT;
    m->page = 0;
    m->ssel = 0;
    m->slot = slot;
    m->volume = volume;
    m->fullscreen = fullscreen;
    m->used = used_mask;
    m->mods_off = 0;
    m->message[0] = 0;
}

void menu_set_mods_off(Menu *m, int off)
{
    m->mods_off = off;
}

void menu_set_message(Menu *m, const char *text)
{
    snprintf(m->message, sizeof m->message, "%s", text);
    if (m->message[0] >= 'a' && m->message[0] <= 'z')
        m->message[0] = (char)(m->message[0] - 'a' + 'A');
}

void menu_load_settings(Menu *m, const uint8_t *nv)
{
    for (int i = 0; i < MENU_SETTINGS; i++)
        m->cfg[i] = m->cfg0[i] = (uint8_t)settings_get(nv, i);
}

void menu_store_settings(const Menu *m, uint8_t *nv)
{
    for (int i = 0; i < MENU_SETTINGS; i++)
        settings_set(nv, i, m->cfg[i]);
}

void menu_set_mods(Menu *m, uint32_t mods, int stage)
{
    m->mods = mods;
    m->mod_stage = stage < 1 ? 1 : stage > MOD_STAGE_LAST ? MOD_STAGE_LAST : stage;
    if (!(mods & MOD_STAGE))
        m->mod_stage = 1;
}

static MenuAction mods_input(Menu *m, unsigned keys)
{
    if (keys & MI_BACK) {
        m->page = 0;
        m->message[0] = 0;
        return MENU_NONE;
    }
    if (keys & MI_UP) {
        m->msel = (m->msel + M_COUNT - 1) % M_COUNT;
        m->message[0] = 0;
    }
    if (keys & MI_DOWN) {
        m->msel = (m->msel + 1) % M_COUNT;
        m->message[0] = 0;
    }
    int dir = ((keys & MI_RIGHT) ? 1 : 0) - ((keys & MI_LEFT) ? 1 : 0);
    if (keys & MI_ACCEPT) {
        if (m->msel == M_BACK) {
            m->page = 0;
            m->message[0] = 0;
            return MENU_NONE;
        }
        dir = 1;
    }
    if (!dir)
        return MENU_NONE;
    switch (m->msel) {
    case M_LIVES: m->mods ^= MOD_LIVES; break;
    case M_INVINCIBLE: m->mods ^= MOD_INVINCIBLE; break;
    case M_STAGE:
        m->mod_stage = (m->mod_stage - 1 + dir + MOD_STAGE_LAST) % MOD_STAGE_LAST + 1;
        if (m->mod_stage > 1) {
            m->mods |= MOD_STAGE;
            menu_set_message(m, "el nivel elegido se usa al empezar una partida nueva");
        } else {
            m->mods &= ~(uint32_t)MOD_STAGE;
            m->message[0] = 0;
        }
        break;
    default:
        return MENU_NONE;
    }
    return MENU_MODS;
}

static int settings_changed(const Menu *m)
{
    return memcmp(m->cfg, m->cfg0, sizeof m->cfg) != 0;
}

static MenuAction settings_input(Menu *m, unsigned keys)
{
    if (keys & MI_BACK) {
        m->page = 0; /* Esc en los ajustes vuelve al menú, sin guardar */
        m->message[0] = 0;
        return MENU_NONE;
    }
    if (keys & MI_UP) {
        m->ssel = (m->ssel + S_COUNT - 1) % S_COUNT;
        m->message[0] = 0;
    }
    if (keys & MI_DOWN) {
        m->ssel = (m->ssel + 1) % S_COUNT;
        m->message[0] = 0;
    }
    int dir = ((keys & MI_RIGHT) ? 1 : 0) - ((keys & MI_LEFT) ? 1 : 0);
    if (keys & MI_ACCEPT) {
        if (m->ssel == S_BACK) {
            m->page = 0;
            m->message[0] = 0;
            return MENU_NONE;
        }
        if (m->ssel == S_APPLY) {
            if (!settings_changed(m)) {
                menu_set_message(m, "no hay cambios que guardar");
                return MENU_NONE;
            }
            return MENU_SETTINGS_APPLY;
        }
        dir = 1; /* Enter sobre un ajuste pasa al siguiente valor */
    }
    if (dir && m->ssel < MENU_SETTINGS) {
        const SettingDef *d = settings_def(m->ssel);
        m->cfg[m->ssel] = (uint8_t)((m->cfg[m->ssel] + dir + d->count) % d->count);
        m->message[0] = 0;
    }
    return MENU_NONE;
}

MenuAction menu_input(Menu *m, unsigned keys)
{
    if (m->page == 1)
        return settings_input(m, keys);
    if (m->page == 2)
        return mods_input(m, keys);
    if (keys & MI_BACK) {
        m->open = 0;
        return MENU_CLOSE;
    }
    if (keys & MI_UP) {
        m->sel = (m->sel + I_COUNT - 1) % I_COUNT;
        m->message[0] = 0;
    }
    if (keys & MI_DOWN) {
        m->sel = (m->sel + 1) % I_COUNT;
        m->message[0] = 0;
    }
    int dir = ((keys & MI_RIGHT) ? 1 : 0) - ((keys & MI_LEFT) ? 1 : 0);
    if (dir) {
        switch (m->sel) {
        case I_SAVE:
        case I_LOAD:
            m->slot = (m->slot + dir + MENU_SLOTS) % MENU_SLOTS;
            m->message[0] = 0;
            return MENU_SLOT;
        case I_VOL: {
            int v = m->volume + dir * VOLUME_STEP;
            if (v < 0) v = 0;
            if (v > 100) v = 100;
            if (v == m->volume)
                return MENU_NONE;
            m->volume = v;
            return MENU_VOLUME;
        }
        case I_FULL:
            return MENU_FULLSCREEN;
        default:
            break;
        }
    }
    if (keys & MI_ACCEPT) {
        switch (m->sel) {
        case I_CONT: m->open = 0; return MENU_CLOSE;
        case I_SAVE: return MENU_SAVE;
        case I_LOAD: return MENU_LOAD;
        case I_RESET: return MENU_RESET;
        case I_FULL: return MENU_FULLSCREEN;
        case I_SETTINGS:
            m->page = 1;
            m->ssel = 0;
            menu_set_message(m, "los cambios se aplican al reiniciar la partida");
            return MENU_NONE;
        case I_MODS:
#ifdef SIMPSONS_NO_MODS
            menu_set_message(m, "esta versión se compiló sin mods");
#else
            if (m->mods_off) {
                menu_set_message(m, "los mods no están disponibles en esta versión del juego");
                return MENU_NONE;
            }
            m->page = 2;
            m->msel = 0;
            menu_set_message(m, "los mods no se guardan en los estados");
#endif
            return MENU_NONE;
        case I_LAUNCH: return MENU_LAUNCHER;
        case I_QUIT: return MENU_QUIT;
        default: break;
        }
    }
    return MENU_NONE;
}

/* ------------------------------------------------------------------ */
/* Texto                                                                */
/* ------------------------------------------------------------------ */

static int utf8_decode(const char *s, uint32_t *out, int max)
{
    const unsigned char *p = (const unsigned char *)s;
    int n = 0;
    while (*p && n < max) {
        uint32_t cp;
        int extra;
        if (*p < 0x80) { cp = *p; extra = 0; }
        else if ((*p & 0xE0) == 0xC0) { cp = *p & 0x1Fu; extra = 1; }
        else if ((*p & 0xF0) == 0xE0) { cp = *p & 0x0Fu; extra = 2; }
        else if ((*p & 0xF8) == 0xF0) { cp = *p & 0x07u; extra = 3; }
        else { cp = '?'; extra = 0; }
        p++;
        for (; extra > 0; extra--) {
            if ((*p & 0xC0) != 0x80) { cp = '?'; break; }
            cp = (cp << 6) | (*p & 0x3Fu);
            p++;
        }
        out[n++] = cp;
    }
    return n;
}

/*
 * Fuente del propio juego, leída en tiempo de ejecución de las ROM de tiles
 * (los mismos tiles de 8x8 y 4 bpp que usa la capa FIX para su texto). Solo se
 * guardan aquí los códigos de tile, nunca los píxeles de la fuente:
 *   0x00-0x09  dígitos 0-9
 *   0x11-0x2A  letras A-Z  (el juego no tiene minúsculas; se usan las mayúsculas)
 *   0x0C, 0x0E, 0x6E, 0x70, 0x74, 0x75, 0x77-0x7D  signos (ver k_rom_punct)
 * Todo es de la fuente estilizada del juego, la de trazo irregular con sombra
 * (pen 1 trazo, pen 2 sombra inferior). Los signos que el juego no tiene
 * (< > %) usan font8x8 como respaldo, glifo por glifo. El juego también trae
 * una fuente lisa (dígitos 0x162-0x16B, letras 0x170-0x189) que no se usa.
 */
typedef struct Glyph {
    uint8_t main[10];  /* trazo; filas 0-1 reservadas para el acento, 2-9 el glifo */
    uint8_t shade[10]; /* sombra (solo con la fuente de la ROM) */
} Glyph;

static const struct { char ch; uint16_t code; } k_rom_punct[] = {
    { '!', 0x0C }, { '?', 0x0E }, { '.', 0x77 }, { ',', 0x74 }, { ':', 0x6E }, { '\'', 0x75 },
    { '-', 0x79 }, { '/', 0x78 }, { '(', 0x7B }, { ')', 0x7C }, { '+', 0x70 }, { '#', 0x7D },
    { '_', 0x7A }
};

static struct {
    int ready;
    uint8_t has[128];
    uint8_t main[128][8];  /* bit 0 = columna izquierda */
    uint8_t shade[128][8];
} s_rom;

static void rom_put(const uint8_t *tiles, int ch, unsigned code)
{
    const uint8_t *t = tiles + (size_t)code * 32;
    for (int r = 0; r < 8; r++) {
        const uint8_t *b = t + r * 4;
        for (int x = 0; x < 8; x++) {
            int sh = 7 - x;
            int pen = (((b[3] >> sh) & 1) << 3) | (((b[2] >> sh) & 1) << 2) |
                      (((b[1] >> sh) & 1) << 1) | ((b[0] >> sh) & 1);
            if (pen == 2)
                s_rom.shade[ch][r] |= (uint8_t)(1u << x);
            else if (pen)
                s_rom.main[ch][r] |= (uint8_t)(1u << x);
        }
    }
    s_rom.has[ch] = 1;
}

void menu_set_tiles(const uint8_t *tiles, size_t size)
{
    memset(&s_rom, 0, sizeof s_rom);
    if (!tiles || size < (size_t)0x190 * 32)
        return;
    for (int i = 0; i < 10; i++)
        rom_put(tiles, '0' + i, 0x00u + (unsigned)i);
    for (int i = 0; i < 26; i++)
        rom_put(tiles, 'A' + i, 0x11u + (unsigned)i);
    for (size_t i = 0; i < sizeof k_rom_punct / sizeof k_rom_punct[0]; i++)
        rom_put(tiles, k_rom_punct[i].ch, k_rom_punct[i].code);
    s_rom.ready = 1;
}

static uint8_t rev8(uint8_t v)
{
    uint8_t r = 0;
    for (int i = 0; i < 8; i++)
        r = (uint8_t)((r << 1) | ((v >> i) & 1));
    return r;
}

/* Glifo de la ROM para un carácter ASCII; devuelve 0 si el juego no lo tiene. */
static int rom_glyph(uint32_t ch, Glyph *g)
{
    if (!s_rom.ready || ch >= 128)
        return 0;
    if (ch >= 'a' && ch <= 'z')
        ch -= 'a' - 'A';
    if (!s_rom.has[ch])
        return 0;
    memset(g, 0, sizeof *g);
    memcpy(g->main + 2, s_rom.main[ch], 8);
    memcpy(g->shade + 2, s_rom.shade[ch], 8);
    return 1;
}

/* Glifo de un punto de código; los acentos se componen sobre el glifo base. */
static void glyph(uint32_t cp, Glyph *out)
{
    /* patrones de acento: 1 agudo, 2 tilde, 3 diéresis (bit 0 = izquierda) */
    static const uint8_t lo0[4] = { 0, 0x18, 0x26, 0x12 }; /* minúsculas, fila 0 */
    static const uint8_t lo1[4] = { 0, 0x0C, 0x18, 0x00 }; /* minúsculas, fila 1 */
    static const uint8_t up0[4] = { 0, 0x0C, 0x2E, 0x12 }; /* mayúsculas (glifo bajado una fila) */
    /* los mismos acentos para la fuente de la ROM, en las dos filas sobre el glifo */
    static const uint8_t ra0[4] = { 0, 0x30, 0x26, 0x24 };
    static const uint8_t ra1[4] = { 0, 0x10, 0x18, 0x00 };
    uint8_t g[8];
    uint32_t base = cp;
    int acc = 0, upper = 0;
    switch (cp) {
    case 0xE1: base = 'a'; acc = 1; break;
    case 0xE9: base = 'e'; acc = 1; break;
    case 0xED: base = 'i'; acc = 1; break;
    case 0xF3: base = 'o'; acc = 1; break;
    case 0xFA: base = 'u'; acc = 1; break;
    case 0xF1: base = 'n'; acc = 2; break;
    case 0xFC: base = 'u'; acc = 3; break;
    case 0xC1: base = 'A'; acc = 1; upper = 1; break;
    case 0xC9: base = 'E'; acc = 1; upper = 1; break;
    case 0xCD: base = 'I'; acc = 1; upper = 1; break;
    case 0xD3: base = 'O'; acc = 1; upper = 1; break;
    case 0xDA: base = 'U'; acc = 1; upper = 1; break;
    case 0xD1: base = 'N'; acc = 2; upper = 1; break;
    case 0xDC: base = 'U'; acc = 3; upper = 1; break;
    case 0xBF:
    case 0xA1:
        /* ¿ y ¡: el signo de la ROM girado 180 grados */
        if (rom_glyph(cp == 0xBF ? '?' : '!', out)) {
            Glyph t = *out;
            for (int r = 0; r < 8; r++) {
                out->main[2 + r] = rev8(t.main[9 - r]);
                out->shade[2 + r] = rev8(t.shade[9 - r]);
            }
            return;
        }
        memset(out, 0, sizeof *out);
        memcpy(out->main + 2, cp == 0xBF ? font8x8_inv_question : font8x8_inv_exclaim, 8);
        return;
    default: break;
    }
    if (base < FONT_FIRST || base > FONT_LAST)
        base = '?';
    if (rom_glyph(base, out)) {
        if (acc) {
            out->main[0] = ra0[acc];
            out->main[1] = ra1[acc];
        }
        return;
    }
    memcpy(g, font8x8_basic[base - FONT_FIRST], 8);
    memset(out, 0, sizeof *out);
    memcpy(out->main + 2, g, 8);
    if (!acc)
        return;
    memcpy(g, out->main + 2, 8);
    if (upper) {
        for (int r = 7; r > 0; r--)
            g[r] = g[r - 1];
        g[0] = up0[acc];
    } else {
        if (base == 'i')
            g[0] = 0; /* el acento reemplaza el punto */
        g[0] |= lo0[acc];
        g[1] |= lo1[acc];
    }
    memcpy(out->main + 2, g, 8);
}

static void put_px(uint32_t *dst, int w, int h, int x, int y, uint32_t c)
{
    if (x >= 0 && y >= 0 && x < w && y < h)
        dst[y * w + x] = c;
}

static void fill_rect(uint32_t *dst, int w, int h, int x, int y, int rw, int rh, uint32_t c)
{
    for (int j = 0; j < rh; j++)
        for (int i = 0; i < rw; i++)
            put_px(dst, w, h, x + i, y + j, c);
}

/* Mezcla c sobre lo que hay con opacidad a/256. */
static void blend_rect(uint32_t *dst, int w, int h, int x, int y, int rw, int rh, uint32_t c, int a)
{
    for (int j = 0; j < rh; j++)
        for (int i = 0; i < rw; i++) {
            int px = x + i, py = y + j;
            if (px < 0 || py < 0 || px >= w || py >= h)
                continue;
            uint32_t o = dst[py * w + px], r = 0;
            for (int s = 0; s <= 16; s += 8) {
                uint32_t oc = (o >> s) & 0xFF, nc = (c >> s) & 0xFF;
                r |= ((oc * (uint32_t)(256 - a) + nc * (uint32_t)a) >> 8) << s;
            }
            dst[py * w + px] = r;
        }
}

static void draw_cps(uint32_t *dst, int w, int h, int x, int y, const uint32_t *cp, int n, uint32_t color)
{
    for (int k = 0; k < n; k++, x += 8) {
        Glyph g;
        glyph(cp[k], &g);
        uint32_t shade = (color >> 1) & 0x7F7F7Fu;
        /* las dos primeras filas del glifo son para el acento: quedan sobre y */
        for (int r = 0; r < 10; r++)
            for (int c = 0; c < 8; c++) {
                if ((g.shade[r] >> c) & 1)
                    put_px(dst, w, h, x + c, y + r - 2, shade);
                if ((g.main[r] >> c) & 1)
                    put_px(dst, w, h, x + c, y + r - 2, color);
            }
    }
}

#define MAX_CPS 128

static int text_len(const char *s)
{
    uint32_t cp[MAX_CPS];
    return utf8_decode(s, cp, MAX_CPS);
}

static void draw_text(uint32_t *dst, int w, int h, int x, int y, const char *s, uint32_t color)
{
    uint32_t cp[MAX_CPS];
    int n = utf8_decode(s, cp, MAX_CPS);
    draw_cps(dst, w, h, x, y, cp, n, color);
}

/* ------------------------------------------------------------------ */
/* Dibujo del menú                                                      */
/* ------------------------------------------------------------------ */

#define PANEL_W 256
#define PANEL_H 206
#define ROW_H 14
#define MSG_COLS 30

#define COL_BORDER 0xFFD90Fu /* amarillo Simpson */
#define COL_PANEL 0x0A1030u
#define COL_TEXT 0xE4E4E4u
#define COL_SEL_BG 0x2850B8u
#define COL_VALUE 0x9CDCFFu
#define COL_MSG 0xA6FFA6u
#define COL_HINT 0x8C94B0u

static void value_text(const Menu *m, int item, char *out, size_t len)
{
    out[0] = 0;
    switch (item) {
    case I_SAVE:
    case I_LOAD:
        snprintf(out, len, "< %d %s >", m->slot, (m->used >> m->slot) & 1 ? "ocupada" : "vacía");
        break;
    case I_VOL:
        snprintf(out, len, "< %d%% >", m->volume);
        break;
    case I_FULL:
        snprintf(out, len, "< %s >", m->fullscreen ? "Sí" : "No");
        break;
    default:
        break;
    }
}

void menu_draw(const Menu *m, const uint32_t *src, uint32_t *dst, int w, int h)
{
    /* imagen del juego atenuada (aprox. 40 %) */
    for (int i = 0; i < w * h; i++) {
        uint32_t p = src[i];
        uint32_t r = ((p >> 16) & 0xFF) * 102 >> 8, g = ((p >> 8) & 0xFF) * 102 >> 8, b = (p & 0xFF) * 102 >> 8;
        dst[i] = (r << 16) | (g << 8) | b;
    }

    int px = (w - PANEL_W) / 2, py = (h - PANEL_H) / 2;
    blend_rect(dst, w, h, px, py, PANEL_W, PANEL_H, COL_PANEL, 232);
    fill_rect(dst, w, h, px, py, PANEL_W, 1, COL_BORDER);
    fill_rect(dst, w, h, px, py + PANEL_H - 1, PANEL_W, 1, COL_BORDER);
    fill_rect(dst, w, h, px, py, 1, PANEL_H, COL_BORDER);
    fill_rect(dst, w, h, px + PANEL_W - 1, py, 1, PANEL_H, COL_BORDER);

    const char *title = m->page == 1 ? "Ajustes del juego" : m->page == 2 ? "Mods" : "Menú del juego";
    draw_text(dst, w, h, px + (PANEL_W - text_len(title) * 8) / 2, py + 8, title, COL_BORDER);
    fill_rect(dst, w, h, px + 8, py + 20, PANEL_W - 16, 1, 0x3A4670u);

    int y0 = py + 26;
    int rows = m->page == 1 ? S_COUNT : m->page == 2 ? M_COUNT : I_COUNT;
    for (int i = 0; i < rows; i++) {
        int y = y0 + i * ROW_H;
        int sel = (i == (m->page == 1 ? m->ssel : m->page == 2 ? m->msel : m->sel));
        const char *label;
        char val[48];
        val[0] = 0;
        if (m->page == 2) {
            label = k_mod_labels[i];
            if (i == M_LIVES)
                snprintf(val, sizeof val, "< %s >", (m->mods & MOD_LIVES) ? "Sí" : "No");
            else if (i == M_INVINCIBLE)
                snprintf(val, sizeof val, "< %s >", (m->mods & MOD_INVINCIBLE) ? "Sí" : "No");
            else if (i == M_STAGE)
                snprintf(val, sizeof val, "< %d >", m->mod_stage);
        } else if (m->page == 1) {
            if (i < MENU_SETTINGS) {
                const SettingDef *d = settings_def(i);
                label = d->label;
                snprintf(val, sizeof val, "< %s >", d->names[m->cfg[i] < d->count ? m->cfg[i] : 0]);
            } else {
                label = i == S_APPLY ? "Guardar y reiniciar" : "Volver";
            }
        } else {
            label = k_labels[i];
            value_text(m, i, val, sizeof val);
        }
        if (sel)
            fill_rect(dst, w, h, px + 6, y - 2, PANEL_W - 12, ROW_H - 1, COL_SEL_BG);
        if (sel)
            draw_text(dst, w, h, px + 10, y + 1, ">", 0xFFFFFFu);
        draw_text(dst, w, h, px + 20, y + 1, label, sel ? 0xFFFFFFu : COL_TEXT);
        if (val[0])
            draw_text(dst, w, h, px + PANEL_W - 12 - text_len(val) * 8, y + 1, val, sel ? 0xFFFFFFu : COL_VALUE);
    }

    /* mensaje de resultado, con corte de línea por palabras (máx. 2 líneas) */
    uint32_t cp[MAX_CPS];
    int n = utf8_decode(m->message, cp, MAX_CPS), pos = 0;
    int my = y0 + rows * ROW_H + 4;
    for (int line = 0; line < 2; line++) {
        while (pos < n && cp[pos] == ' ')
            pos++;
        if (pos >= n)
            break;
        int end = pos + MSG_COLS;
        if (end >= n) {
            end = n;
        } else {
            int k = end;
            while (k > pos && cp[k] != ' ')
                k--;
            if (k > pos)
                end = k;
        }
        draw_cps(dst, w, h, px + 8, my + line * 10, cp + pos, end - pos, COL_MSG);
        pos = end;
    }

    const char *hint = m->page != 0 ? "Enter acepta  Esc vuelve" : "Enter aceptar  Esc cerrar";
    draw_text(dst, w, h, px + (PANEL_W - text_len(hint) * 8) / 2, py + PANEL_H - 14, hint, COL_HINT);
}
