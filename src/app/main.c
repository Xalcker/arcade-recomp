/*
 * Bucle principal del juego: launcher -> partida -> launcher.
 * Portable: solo usa la capa de plataforma (platform.h).
 *
 * Esc abre el menú superpuesto (menu.c); su opción «Volver al launcher» no
 * termina la partida: la deja suspendida y el launcher ofrece
 * continuarla. Los estados guardados van en ranuras 0-9 (F5 guarda, F8 carga,
 * F6 / Mayús+F6 cambian de ranura).
 */
#include "config.h"
#include "launcher.h"
#include "../platform/platform.h"
#include "../machine/simpsons.h"
#include "../machine/savestate.h"
#include "../machine/rewind.h"
#include "../machine/settings.h"
#include "../machine/romsets.h"
#include "../cpu/kruntime.h"
#include "../mods/mods.h"
#include "../video/video.h"
#include "resample.h"
#include "menu.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define OUT_RATE 48000
#define SLOTS 10

static Machine s_m;
static char s_exe_dir[512];
static int s_session;              /* hay una partida en curso (suspendida o no) */
static char s_session_rom[512];    /* carpeta de ROMs con que se cargó */
static int s_session_set;          /* versión del juego de la partida en curso (índice de romsets.h) */
static uint8_t *s_suspended;       /* estado al suspender (el launcher puede usar los chips) */
static int s_slot;
static Rewind *s_rw;               /* historial para rebobinar (Retroceso); NULL si no hay memoria */

static void path_join(char *out, int len, const char *dir, const char *name)
{
    snprintf(out, (size_t)len, "%s%s%s", dir, plat_path_sep(), name);
}

/* ------------------------------------------------------------------ */
/* Entradas                                                             */
/* ------------------------------------------------------------------ */

static void read_inputs(const Config *c, Inputs *in, int service)
{
    memset(in, 0, sizeof(*in));
    for (int p = 0; p < CFG_PLAYERS; p++) {
        const int *k = c->keys[p];
        uint8_t v = 0;
        if (plat_key_down(k[ACT_UP])) v |= IN_UP;
        if (plat_key_down(k[ACT_DOWN])) v |= IN_DOWN;
        if (plat_key_down(k[ACT_LEFT])) v |= IN_LEFT;
        if (plat_key_down(k[ACT_RIGHT])) v |= IN_RIGHT;
        if (plat_key_down(k[ACT_ATTACK])) v |= IN_B1;
        if (plat_key_down(k[ACT_JUMP])) v |= IN_B2;
        if (plat_key_down(k[ACT_START])) v |= IN_START;
        if (plat_key_down(k[ACT_COIN])) in->coin |= (uint8_t)(1 << p);

        uint32_t pad = plat_pad_buttons(p);
        if (pad & PAD_UP) v |= IN_UP;
        if (pad & PAD_DOWN) v |= IN_DOWN;
        if (pad & PAD_LEFT) v |= IN_LEFT;
        if (pad & PAD_RIGHT) v |= IN_RIGHT;
        if (pad & (PAD_X | PAD_B)) v |= IN_B1;  /* ataque */
        if (pad & (PAD_A | PAD_Y)) v |= IN_B2;  /* salto */
        if (pad & PAD_START) v |= IN_START;
        if (pad & PAD_BACK) in->coin |= (uint8_t)(1 << p);

        /* izquierda+derecha o arriba+abajo a la vez confunden al juego */
        if ((v & (IN_LEFT | IN_RIGHT)) == (IN_LEFT | IN_RIGHT)) v &= (uint8_t)~(IN_LEFT | IN_RIGHT);
        if ((v & (IN_UP | IN_DOWN)) == (IN_UP | IN_DOWN)) v &= (uint8_t)~(IN_UP | IN_DOWN);
        in->player[p] = v;
    }
    in->service = (uint8_t)service;
}

/* ------------------------------------------------------------------ */
/* Estados guardados                                                    */
/* ------------------------------------------------------------------ */

static void slot_path(char *out, int len, int slot)
{
    char dir[600], name[32];
    path_join(dir, sizeof dir, s_exe_dir, "states");
    snprintf(name, sizeof name, "simpsons_%d.sst", slot);
    path_join(out, len, dir, name);
}

static void save_slot(int slot, char *note, int len)
{
    char dir[600], path[700];
    path_join(dir, sizeof dir, s_exe_dir, "states");
    plat_make_dir(dir);
    slot_path(path, sizeof path, slot);
    if (state_save_file(&s_m, path) == 0)
        snprintf(note, (size_t)len, "estado guardado en la ranura %d", slot);
    else
        snprintf(note, (size_t)len, "no se pudo guardar la ranura %d", slot);
}

/* Pantalla ancha: el cuadro ancho no es estado. Tras cargar un estado se vuelve a
 * componer con el video restaurado para no mostrar el de antes (s_m.frame no se toca). */
static void wide_refresh(void)
{
    if (g_video_wide)
        video_render_wide(g_video_wide_frame, s_m.palram, g_video_wide);
}

/* «2 jugadores, Japón» a partir de «The Simpsons (2 jugadores, Japón)». */
static void short_title(int set, char *out, int len)
{
    const RomSet *rs = romset_get(set);
    const char *t = rs ? rs->title : "";
    const char *p = strchr(t, '(');
    snprintf(out, (size_t)len, "%s", p ? p + 1 : t);
    size_t n = strlen(out);
    if (n && out[n - 1] == ')')
        out[n - 1] = 0;
}

/* Devuelve 1 si se cargó el estado. */
static int load_slot(int slot, char *note, int len)
{
    char path[700];
    slot_path(path, sizeof path, slot);
    int r = state_load_file(&s_m, path);
    if (r == 0) {
        kruntime_resync();
        wide_refresh();
        snprintf(note, (size_t)len, "ranura %d cargada", slot);
    } else if (r == -3) {
        /* el estado es de otro set de MAME: el programa es distinto y no se puede mezclar */
        int o = romset_find(state_file_set());
        char vn[64];
        short_title(o, vn, sizeof vn);
        snprintf(note, (size_t)len, "la ranura %d es de otra versión del juego (%s) y no se puede cargar", slot,
                 o >= 0 ? vn : state_file_set());
    } else if (r == -2) {
        snprintf(note, (size_t)len, "la ranura %d es de otra versión del programa y no se puede cargar", slot);
    } else {
        snprintf(note, (size_t)len, "la ranura %d está vacía", slot);
    }
    return r == 0;
}

/* Máscara de ranuras que ya tienen un estado guardado (para el menú). */
static uint32_t slots_mask(void)
{
    uint32_t mask = 0;
    for (int i = 0; i < SLOTS; i++) {
        char path[700];
        slot_path(path, sizeof path, i);
        FILE *f = fopen(path, "rb");
        if (f) {
            mask |= 1u << i;
            fclose(f);
        }
    }
    return mask;
}

/* ------------------------------------------------------------------ */
/* Menú superpuesto                                                     */
/* ------------------------------------------------------------------ */

#define PAD_MENU (PAD_LB | PAD_RB) /* LB+RB abre el menú (Start se queda para el juego) */

/* Convierte teclado y mandos en bits MI_*: flancos de pulsación, con repetición
 * al mantener las flechas. pads / pads_prev son los botones de todos los mandos. */
static unsigned menu_read_keys(uint32_t pads, uint32_t pads_prev, double now)
{
    static const struct { int key, key2; uint32_t pad; unsigned bit; int repeat; } map[] = {
        { PK_UP, 0, PAD_UP, MI_UP, 1 },
        { PK_DOWN, 0, PAD_DOWN, MI_DOWN, 1 },
        { PK_LEFT, 0, PAD_LEFT, MI_LEFT, 1 },
        { PK_RIGHT, 0, PAD_RIGHT, MI_RIGHT, 1 },
        { PK_ENTER, PK_SPACE, PAD_A, MI_ACCEPT, 0 },
        { PK_KP_ENTER, 0, 0, MI_ACCEPT, 0 },
        { PK_ESCAPE, 0, PAD_B, MI_BACK, 0 },
    };
    static double repeat_at[sizeof map / sizeof map[0]];
    unsigned out = 0;
    for (size_t i = 0; i < sizeof map / sizeof map[0]; i++) {
        int down = plat_key_down(map[i].key) || (map[i].key2 && plat_key_down(map[i].key2)) ||
                   (pads & map[i].pad);
        int edge = plat_key_pressed(map[i].key) || (map[i].key2 && plat_key_pressed(map[i].key2)) ||
                   ((pads & map[i].pad) && !(pads_prev & map[i].pad));
        if (edge) {
            out |= map[i].bit;
            repeat_at[i] = now + 0.4;
        } else if (down && map[i].repeat && now >= repeat_at[i]) {
            out |= map[i].bit;
            repeat_at[i] = now + 0.07;
        }
    }
    return out;
}

/* ------------------------------------------------------------------ */
/* Partida                                                              */
/* ------------------------------------------------------------------ */

enum { GAME_SUSPEND = 0, GAME_QUIT = 1, GAME_ENDED = 2 };

static void nvram_path(char *dir, int dlen, char *path, int plen)
{
    path_join(dir, dlen, s_exe_dir, "nvram");
    char name[64];
    snprintf(name, sizeof name, "%s.nv", romset_get(s_m.romset)->id); /* una EEPROM por versión del juego */
    path_join(path, plen, dir, name);
}

/*
 * El launcher puede editar nvram/<set>.nv («Ajustes del juego…») mientras hay una partida
 * suspendida. Regla: esa edición manda. s_nv_known guarda la EEPROM tal como la partida la
 * cargó o la guardó por última vez; si el archivo es distinto, lo cambió el launcher. Entonces
 * la partida suspendida no vuelve a escribir el archivo (end_session) y no se puede continuar:
 * «Continuar» arranca una partida nueva con los ajustes nuevos (sus instantáneas conservan la
 * EEPROM vieja y no se pueden mezclar con ellos).
 */
static uint8_t s_nv_known[SETTINGS_EEPROM_SIZE];
static int s_nv_known_ok;

static void nv_save(void)
{
    char nvdir[600], nvpath[700];
    nvram_path(nvdir, sizeof nvdir, nvpath, sizeof nvpath);
    plat_make_dir(nvdir);
    machine_save_nvram(&s_m, nvpath);
    memcpy(s_nv_known, s_m.eeprom.mem, sizeof s_nv_known);
    s_nv_known_ok = 1;
}

static int nv_edited_outside(void)
{
    char nvdir[600], nvpath[700];
    uint8_t f[SETTINGS_EEPROM_SIZE];
    if (!s_nv_known_ok)
        return 0;
    nvram_path(nvdir, sizeof nvdir, nvpath, sizeof nvpath);
    if (settings_read_file(nvpath, f))
        return 0;
    return memcmp(f, s_nv_known, sizeof f) != 0;
}

static void end_session(void)
{
    if (!s_session)
        return;
    if (!nv_edited_outside())
        nv_save();
    s_session = 0;
    free(s_suspended);
    s_suspended = NULL;
}

/* Arranca una partida nueva (o retoma la suspendida si resume). */
static int run_game(Config *cfg, int resume, char *msg, int msglen)
{
    char err[512];
    msg[0] = 0;
    /* versión del juego: la elegida si está completa en la carpeta y recompilada; si no, la principal o la primera */
    int want = machine_pick_set(cfg->rom_dir, cfg->game_set);
    if (want < 0) {
        snprintf(msg, (size_t)msglen,
                 "No hay ninguna versión del juego completa en esa carpeta de ROMs (y recompilada en este programa).");
        return GAME_ENDED;
    }
    snprintf(cfg->game_set, sizeof cfg->game_set, "%s", romset_get(want)->id);
    if (resume && (!s_session || strcmp(s_session_rom, cfg->rom_dir) || s_session_set != want))
        resume = 0; /* cambiaron las ROMs o la versión: partida nueva */
    if (resume && nv_edited_outside())
        resume = 0; /* cambiaron los ajustes del juego en el launcher: partida nueva */
    if (!resume) {
        end_session();
        g_m = &s_m;
        kruntime_select_set(cfg->game_set);
        if (machine_load_set(&s_m, want, cfg->rom_dir, err, sizeof err)) {
            snprintf(msg, (size_t)msglen, "No se pudieron cargar las ROMs: %s", err);
            return GAME_ENDED;
        }
        menu_set_tiles(s_m.tiles, 0x100000); /* fuente del menú tomada de la ROM de tiles */
        kruntime_init(cfg->mode);
        char nvdir[600], nvpath[700];
        nvram_path(nvdir, sizeof nvdir, nvpath, sizeof nvpath);
        eeprom_init(&s_m.eeprom, s_m.eeprom_default);
        machine_load_nvram(&s_m, nvpath);
        memcpy(s_nv_known, s_m.eeprom.mem, sizeof s_nv_known);
        s_nv_known_ok = 1;
        machine_reset(&s_m);
        snprintf(s_session_rom, sizeof s_session_rom, "%s", cfg->rom_dir);
        s_session_set = want;
        s_session = 1;
    } else {
        /* el modo de CPU puede haber cambiado: el estado no depende de él */
        kruntime_select_set(cfg->game_set); /* la prueba de sonido del launcher pudo elegir otra versión */
        kruntime_init(cfg->mode);
        if (s_suspended)
            state_load(&s_m, s_suspended, state_size());
        machine_attach_chips(&s_m);
        kruntime_resync();
    }

    /* los ganchos de los mods son direcciones del set principal; las demás versiones juegan sin mods */
    mods_set((cfg->mode == KMODE_VALIDATE || want != ROMSET_PARENT) ? 0 : cfg->mods, cfg->mod_stage);

    /* pantalla ancha: 48 columnas más por lado (384x224 mostrado a 16:9); el cuadro
     * original (s_m.frame) no cambia */
    g_video_wide = cfg->wide ? VIDEO_WIDE_16_9 : 0;
    plat_video_set_aspect(cfg->wide ? 16 : 4, cfg->wide ? 9 : 3);
    const int vw = SCREEN_W + 2 * g_video_wide;
    const uint32_t *vsrc = g_video_wide ? g_video_wide_frame : s_m.frame;
    wide_refresh();

    static const char *const mode_tag[4] = { "recompilado", "descubrimiento", "intérprete", "validación" };
    char title[160];
    snprintf(title, sizeof title, "%s — %s", want == ROMSET_PARENT ? "The Simpsons" : romset_get(want)->title,
             mode_tag[cfg->mode & 3]);
    if (plat_video_open(title, vw, SCREEN_H, cfg->scale, cfg->fullscreen, cfg->smooth)) {
        snprintf(msg, (size_t)msglen, "No se pudo crear la ventana del juego.");
        return GAME_SUSPEND;
    }
    int audio = cfg->audio && plat_audio_open(OUT_RATE) == 0;
    if (!s_rw)
        s_rw = rewind_create(REWIND_DEFAULT_BUDGET);
    if (s_rw)
        rewind_clear(s_rw); /* el historial no sobrevive a una partida nueva ni a una suspensión */
    int rewinding = 0, shown_rewinding = 0;

    const double period = 1.0 / FRAME_RATE;
    const double base_step = SOUND_RATE / OUT_RATE;
    const int target_q = OUT_RATE * 6 / 100; /* ~60 ms en cola */
    Resampler rs = { 0 };
    static int16_t outbuf[4096 * 2];
    int paused = 0, result = GAME_SUSPEND, service = 0;
    double next = plat_time();
    double fps_t0 = next, note_until = 0, fps = FRAME_RATE;
    int fps_frames = 0;
    char note[160] = "";
    static uint32_t menu_frame[(SCREEN_W + 2 * VIDEO_WIDE_MAX) * SCREEN_H]; /* copia del cuadro con el menú */
    Menu menu = { 0 };
    uint32_t pads_prev = 0;

    for (;;) {
        if (!plat_pump_events()) {
            result = GAME_QUIT;
            break;
        }
        {
            /* Menú: Esc o LB+RB lo abren y lo cierran; mientras está abierto el juego queda detenido. */
            uint32_t pads = 0;
            for (int p = 0; p < PLAT_MAX_PADS; p++)
                pads |= plat_pad_buttons(p);
            int chord = (pads & PAD_MENU) == PAD_MENU && (pads_prev & PAD_MENU) != PAD_MENU;
            if (!menu.open) {
                if (plat_key_pressed(PK_ESCAPE) || chord) {
                    menu_open(&menu, s_slot, cfg->volume, plat_video_fullscreen(), slots_mask());
                    menu_load_settings(&menu, s_m.eeprom.mem);
                    menu_set_mods(&menu, g_mods, g_mod_stage);
                    menu_set_mods_off(&menu, want != ROMSET_PARENT);
                }
            } else {
                unsigned keys = menu_read_keys(pads, pads_prev, plat_time());
                if (chord)
                    keys |= MI_BACK;
                int leave = 0;
                switch (menu_input(&menu, keys)) {
                case MENU_SLOT:
                    s_slot = menu.slot;
                    break;
                case MENU_SAVE:
                    save_slot(s_slot, note, sizeof note);
                    menu_set_message(&menu, note);
                    menu.used = slots_mask();
                    break;
                case MENU_LOAD:
                    if (load_slot(s_slot, note, sizeof note)) {
                        if (s_rw)
                            rewind_clear(s_rw);
                        menu.open = 0;
                        note_until = plat_time() + 2.0;
                    } else {
                        menu_set_message(&menu, note);
                    }
                    break;
                case MENU_RESET:
                    machine_reset(&s_m);
                    kruntime_init(cfg->mode);
                    if (s_rw)
                        rewind_clear(s_rw);
                    snprintf(note, sizeof note, "reiniciado");
                    note_until = plat_time() + 2.0;
                    menu.open = 0;
                    break;
                case MENU_SETTINGS_APPLY:
                    /* Los ajustes se leen al arrancar: se escribe la EEPROM (con su suma), se guarda el
                     * archivo y se reinicia la máquina para que el juego los lea; el historial de
                     * rebobinado guarda la EEPROM anterior, así que se descarta. */
                    menu_store_settings(&menu, s_m.eeprom.mem);
                    settings_fix_checksum(s_m.eeprom.mem);
                    eeprom_write_lines(&s_m.eeprom, 0, 0, 0); /* CS bajo: la EEPROM queda en reposo */
                    s_m.eeprom.write_enable = 0;
                    nv_save();
                    machine_reset(&s_m);
                    kruntime_init(cfg->mode);
                    if (s_rw)
                        rewind_clear(s_rw);
                    snprintf(note, sizeof note, "ajustes guardados, partida reiniciada");
                    note_until = plat_time() + 2.0;
                    menu.open = 0;
                    break;
                case MENU_VOLUME:
                    cfg->volume = menu.volume;
                    break;
                case MENU_MODS:
                    /* ajuste del usuario: actúa desde el siguiente cuadro y se guarda en simpsons.ini */
                    if (cfg->mode != KMODE_VALIDATE) {
                        mods_set(menu.mods, menu.mod_stage);
                        cfg->mods = menu.mods;
                        cfg->mod_stage = menu.mod_stage;
                    } else {
                        menu_set_mods(&menu, 0, 1);
                        menu_set_message(&menu, "el modo de validación no admite mods");
                    }
                    break;
                case MENU_FULLSCREEN: {
                    int fs = !plat_video_fullscreen();
                    plat_video_set_fullscreen(fs);
                    menu.fullscreen = fs;
                    break;
                }
                case MENU_LAUNCHER:
                    leave = 1;
                    break;
                case MENU_QUIT:
                    result = GAME_QUIT;
                    leave = 1;
                    break;
                default:
                    break;
                }
                if (leave)
                    break;
                if (!menu.open)
                    memset(&rs, 0, sizeof rs); /* el audio arranca limpio al volver al juego */
            }
            pads_prev = pads;
        }
        if (menu.open)
            menu.fullscreen = plat_video_fullscreen(); /* F11 también cambia la pantalla completa */
        if (plat_key_pressed('P'))
            paused = !paused;
        if (plat_key_pressed(PK_F2))
            service = !service; /* interruptor de prueba (como en el gabinete) */
        if (plat_key_pressed(PK_F3)) {
            machine_reset(&s_m);
            kruntime_init(cfg->mode);
            if (s_rw)
                rewind_clear(s_rw);
            snprintf(note, sizeof note, "reiniciado");
            note_until = plat_time() + 2.0;
        }
        if (plat_key_pressed(PK_F5)) {
            save_slot(s_slot, note, sizeof note);
            note_until = plat_time() + 2.0;
        }
        if (plat_key_pressed(PK_F8)) {
            if (load_slot(s_slot, note, sizeof note) && s_rw)
                rewind_clear(s_rw);
            note_until = plat_time() + 2.0;
        }
        if (plat_key_pressed(PK_F6)) {
            int back = plat_key_down(PK_LSHIFT) || plat_key_down(PK_RSHIFT);
            s_slot = (s_slot + (back ? SLOTS - 1 : 1)) % SLOTS;
            char path[700];
            slot_path(path, sizeof path, s_slot);
            FILE *f = fopen(path, "rb");
            snprintf(note, sizeof note, "ranura %d%s", s_slot, f ? " (ocupada)" : " (vacía)");
            if (f)
                fclose(f);
            note_until = plat_time() + 2.0;
        }
        if (plat_key_pressed(PK_F11))
            plat_video_set_fullscreen(!plat_video_fullscreen());
        int fast = plat_key_down(PK_TAB) && !menu.open;

        /* Retroceso: mientras se mantiene, cada cuadro mostrado retrocede una instantánea. */
        int want_back = s_rw && !paused && !menu.open && plat_key_down(PK_BACKSPACE);
        if (rewinding && !want_back) {
            rewind_resume(s_rw, &s_m); /* la partida sigue desde el cuadro que se estaba viendo */
            rewinding = 0;
            memset(&rs, 0, sizeof rs);
        }
        if (want_back) {
            rewinding = 1;
            rewind_step(s_rw, &s_m); /* sin historial se queda en el cuadro actual */
            if (kruntime_error()) {
                snprintf(msg, (size_t)msglen, "%s", kruntime_error());
                result = GAME_ENDED;
                break;
            }
            if (audio && !fast) {
                /* silencio del largo de un cuadro, para que la cola de audio no se vacíe */
                int n = (int)(OUT_RATE / FRAME_RATE);
                memset(outbuf, 0, (size_t)n * 2 * sizeof outbuf[0]);
                plat_audio_write(outbuf, n);
            }
        } else if (!paused && !menu.open) {
            read_inputs(cfg, &s_m.in, service);
            machine_run_frame(&s_m);
            if (kruntime_error()) {
                snprintf(msg, (size_t)msglen, "%s", kruntime_error());
                result = GAME_ENDED;
                break;
            }
            if (s_rw)
                rewind_record(s_rw, &s_m);
            if (audio && !fast) {
                /* Ajuste fino del paso para mantener la cola cerca del objetivo. */
                int q = plat_audio_queued();
                double adj = (double)(q - target_q) / target_q * 0.005;
                if (adj > 0.005) adj = 0.005;
                if (adj < -0.005) adj = -0.005;
                int n = resample(&rs, s_m.audio, s_m.audio_count, outbuf, 4096, base_step * (1.0 + adj),
                                 cfg->volume);
                plat_audio_write(outbuf, n);
            }
        }
        if (menu.open) {
            menu_draw(&menu, vsrc, menu_frame, vw, SCREEN_H); /* el cuadro del juego no se toca */
            plat_video_present(menu_frame, vw, SCREEN_H);
        } else {
            plat_video_present(vsrc, vw, SCREEN_H);
        }

        fps_frames++;
        double now = plat_time();
        if (now - fps_t0 >= 1.0 || note_until > 0 || rewinding != shown_rewinding) {
            char t[320];
            shown_rewinding = rewinding;
            if (now - fps_t0 >= 1.0) {
                fps = fps_frames / (now - fps_t0);
                fps_t0 = now;
                fps_frames = 0;
            }
            snprintf(t, sizeof t, "%s — %.1f fps — ranura %d%s%s%s%s%s%s", title, fps, s_slot,
                     g_mods ? " — mods" : "",
                     rewinding ? " — rebobinando" : "", paused ? " — pausa" : "", service ? " — modo de prueba" : "",
                     now < note_until ? " — " : "", now < note_until ? note : "");
            plat_video_set_title(t);
            if (now >= note_until)
                note_until = 0;
        }
        if (fast) {
            next = now;
            continue;
        }
        next += period;
        if (next > now)
            plat_sleep(next - now);
        else if (now - next > 0.25)
            next = now; /* nos atrasamos demasiado (ventana movida, etc.) */
    }

    if (audio)
        plat_audio_close();
    plat_video_close();
    g_video_wide = 0; /* la prueba de sonido del launcher no necesita el cuadro ancho */

    if (result == GAME_SUSPEND) {
        /* se guarda el estado: el launcher puede usar los chips de sonido */
        if (!s_suspended)
            s_suspended = (uint8_t *)malloc(state_size());
        if (s_suspended)
            state_save(&s_m, s_suspended);
        nv_save();
    } else {
        end_session();
    }
    if (cfg->mode == KMODE_DISCOVER || (cfg->mode != KMODE_INTERP && kruntime_new_entries() > 0)) {
        char covpath[700];
        romset_coverage_path(cfg->coverage_file, want, covpath, sizeof covpath); /* un archivo por versión */
        int n = kruntime_save_coverage(covpath);
        if (n > 0 && !msg[0])
            snprintf(msg, (size_t)msglen,
                     "Se descubrieron %d puntos de entrada nuevos y se guardaron en %s. "
                     "Vuelve a compilar para recompilarlos.", n, covpath);
    }
    if (msg[0] && cfg->mode == KMODE_RECOMP && strstr(msg, "Falta"))
        snprintf(msg + strlen(msg), (size_t)(msglen - (int)strlen(msg)),
                 " Elige el modo Descubrimiento para seguir jugando.");
    return result;
}

int app_main(int argc, char **argv)
{
    Config cfg;
    char ini[700];
    config_defaults(&cfg);
    if (plat_exe_dir(s_exe_dir, sizeof s_exe_dir))
        snprintf(s_exe_dir, sizeof s_exe_dir, ".");
    path_join(ini, sizeof ini, s_exe_dir, "simpsons.ini");
    config_load(&cfg, ini);
    if (!kruntime_has_interp())
        cfg.mode = KMODE_RECOMP;
    mods_set(cfg.mods, cfg.mod_stage); /* ajuste del usuario (simpsons.ini); no forma parte del estado */

    /* --play salta el launcher */
    int skip = 0;
    for (int i = 1; i < argc; i++)
        if (!strcmp(argv[i], "--play"))
            skip = 1;

    kruntime_init(KMODE_RECOMP);
    int nblocks = kruntime_total_blocks();
    char msg[1024] = "";
    for (;;) {
        int choice = LAUNCH_NEW;
        if (!skip) {
            choice = launcher_run(&cfg, nblocks, kruntime_has_interp(), msg, s_session);
            config_save(&cfg, ini);
            if (choice == LAUNCH_QUIT)
                break;
        }
        skip = 0;
        /* el modo de validación compara contra el intérprete: solo tiene sentido sin mods */
        mods_set(cfg.mode == KMODE_VALIDATE ? 0 : cfg.mods, cfg.mod_stage);
        int r = run_game(&cfg, choice == LAUNCH_CONTINUE, msg, sizeof msg);
        config_save(&cfg, ini); /* volumen y mods cambiados desde el menú del juego */
        if (r == GAME_QUIT)
            break;
    }
    end_session();
    rewind_destroy(s_rw);
    machine_free_roms(&s_m);
    return 0;
}
