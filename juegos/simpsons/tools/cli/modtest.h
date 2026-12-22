/*
 * Ayudas del CLI para probar los mods (se incluye solo desde main_cli.c):
 *  - huella por cuadro de video + audio + estado completo (--hash-frames);
 *  - seguimiento de vidas, energía y nivel leyendo la RAM del juego (--mod-stats);
 *  - activación y desactivación de mods en cuadros concretos (--mod-at).
 */
#ifndef MODTEST_H
#define MODTEST_H

#include "../../src/machine/simpsons.h"
#include "../../src/machine/savestate.h"
#include "../../src/mods/mods.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MT_MAX_EVENTS 16

typedef struct ModEvent {
    int frame;
    uint32_t flags;
    int stage;
} ModEvent;

static ModEvent s_mod_events[MT_MAX_EVENTS];
static int s_nmod_events;

/* "--mod-at N:ESPEC": desde el cuadro N se aplica ESPEC ("" o "ninguno" = todo apagado). */
static int modtest_add_event(const char *arg)
{
    const char *colon = strchr(arg, ':');
    char err[160];
    if (!colon || s_nmod_events >= MT_MAX_EVENTS)
        return -1;
    ModEvent *e = &s_mod_events[s_nmod_events];
    e->frame = atoi(arg);
    e->flags = 0;
    e->stage = 1;
    if (strcmp(colon + 1, "ninguno") && colon[1]) {
        if (mods_parse(colon + 1, &e->flags, &e->stage, err, sizeof err)) {
            fprintf(stderr, "--mod-at: %s\n", err);
            return -1;
        }
    }
    s_nmod_events++;
    return 0;
}

static void modtest_apply_events(int frame)
{
    for (int i = 0; i < s_nmod_events; i++)
        if (s_mod_events[i].frame == frame) {
            char t[160];
            mods_set(s_mod_events[i].flags, s_mod_events[i].stage);
            mods_format(g_mods, g_mod_stage, t, sizeof t);
            printf("cuadro %d: mods = [%s]\n", frame, t[0] ? t : "ninguno");
        }
}

/* ------------------------------------------------------------------ */
/* Huellas por cuadro                                                   */
/* ------------------------------------------------------------------ */

typedef struct FrameHasher {
    int enabled, every;
    FILE *log;
    uint8_t *state;
    size_t state_size;
    uint64_t chain;       /* huella encadenada de todos los cuadros */
    uint64_t chain_video, chain_audio, chain_state;
    long long frames;
} FrameHasher;

static uint64_t mt_fnv(uint64_t h, const void *p, size_t n)
{
    const uint8_t *b = (const uint8_t *)p;
    for (size_t i = 0; i < n; i++)
        h = (h ^ b[i]) * 1099511628211ull;
    return h;
}

#define MT_FNV_INIT 1469598103934665603ull

static int fh_init(FrameHasher *h, int every, const char *log_path)
{
    memset(h, 0, sizeof *h);
    h->enabled = 1;
    h->every = every > 0 ? every : 1000;
    h->state_size = state_size();
    h->state = (uint8_t *)malloc(h->state_size);
    h->chain = h->chain_video = h->chain_audio = h->chain_state = MT_FNV_INIT;
    if (log_path) {
        h->log = fopen(log_path, "w");
        if (!h->log)
            return -1;
    }
    return h->state ? 0 : -1;
}

/* Llamar tras machine_run_frame: video (cuadro final), audio (muestras del cuadro) y estado. */
static void fh_frame(FrameHasher *h, Machine *m, int f)
{
    uint64_t v = mt_fnv(MT_FNV_INIT, m->frame, sizeof m->frame);
    uint64_t a = mt_fnv(MT_FNV_INIT, m->audio, (size_t)m->audio_count * 4);
    state_save(m, h->state);
    uint64_t s = mt_fnv(MT_FNV_INIT, h->state, h->state_size);
    uint64_t trio[3] = { v, a, s };
    h->chain = mt_fnv(h->chain, trio, sizeof trio);
    h->chain_video = mt_fnv(h->chain_video, &v, sizeof v);
    h->chain_audio = mt_fnv(h->chain_audio, &a, sizeof a);
    h->chain_state = mt_fnv(h->chain_state, &s, sizeof s);
    h->frames++;
    if (h->log)
        fprintf(h->log, "%d %016llx %016llx %016llx\n", f, (unsigned long long)v, (unsigned long long)a,
                (unsigned long long)s);
    if ((f + 1) % h->every == 0)
        printf("hash cuadro %d: video %016llx audio %016llx estado %016llx cadena %016llx\n", f + 1,
               (unsigned long long)v, (unsigned long long)a, (unsigned long long)s, (unsigned long long)h->chain);
}

static void fh_finish(FrameHasher *h)
{
    printf("hash-frames: %lld cuadros, cadena video %016llx audio %016llx estado %016llx total %016llx\n", h->frames,
           (unsigned long long)h->chain_video, (unsigned long long)h->chain_audio,
           (unsigned long long)h->chain_state, (unsigned long long)h->chain);
    if (h->log)
        fclose(h->log);
    free(h->state);
}

/* ------------------------------------------------------------------ */
/* Estadísticas de la RAM del juego                                     */
/* ------------------------------------------------------------------ */

/* Direcciones (ver src/mods/hooks.c): estado 4803/4804, bloque de estado del
 * jugador p en 49D0 + 8p (vidas + 1 en +1), objeto del jugador en 4A40 + 0xC0p
 * con la energía en +0x1B (0x28 = máxima). */
#define MT_RAM(m, a) ((m)->ram[(a) - 0x4000])
static int mt_lives(Machine *m, int p) { return MT_RAM(m, 0x49D1 + 8 * p); }
static int mt_energy(Machine *m, int p) { return MT_RAM(m, 0x4A40 + 0xC0 * p + 0x1B); }

typedef struct ModStats {
    int enabled, every;
    int prev_lives[4], prev_energy[4];
    long long lives_drops, energy_drops, lives_gains;
    int min_energy_playing;
    int max_stage_state;
    long long play_frames;
} ModStats;

static void ms_init(ModStats *s, int every)
{
    memset(s, 0, sizeof *s);
    s->enabled = 1;
    s->every = every > 0 ? every : 600;
    s->min_energy_playing = 255;
}

static void ms_frame(ModStats *s, Machine *m, int f)
{
    int st = MT_RAM(m, 0x4803), sub = MT_RAM(m, 0x4804);
    int playing = st >= 2 && st <= 12 && sub >= 4 && sub <= 16;
    if (playing) {
        s->play_frames++;
        if (st > s->max_stage_state)
            s->max_stage_state = st;
        for (int p = 0; p < 4; p++) {
            int l = mt_lives(m, p), e = mt_energy(m, p);
            if (s->prev_lives[p] > 0 && l < s->prev_lives[p]) {
                if (s->lives_drops < 20)
                    printf("  vidas: jugador %d baja de %d a %d en el cuadro %d (estado %d/%d)\n", p + 1,
                           s->prev_lives[p], l, f, st, sub);
                s->lives_drops++;
            }
            if (s->prev_lives[p] > 0 && l > s->prev_lives[p])
                s->lives_gains++;
            if (s->prev_energy[p] > 0 && e < s->prev_energy[p]) {
                if (s->energy_drops < 40 && getenv("MODTEST_VERBOSE"))
                    printf("  energia: jugador %d baja de %d a %d en el cuadro %d (vidas %d)\n", p + 1,
                           s->prev_energy[p], e, f, l);
                s->energy_drops++;
            }
            if (l > 0 && e < s->min_energy_playing)
                s->min_energy_playing = e;
            s->prev_lives[p] = l;
            s->prev_energy[p] = e;
        }
    } else {
        for (int p = 0; p < 4; p++)
            s->prev_lives[p] = s->prev_energy[p] = 0;
    }
    if ((f + 1) % s->every == 0)
        printf("stats cuadro %d: estado %d/%d estado-nivel %d vidas %d,%d,%d,%d energia %d,%d,%d,%d\n", f + 1, st, sub,
               st, mt_lives(m, 0), mt_lives(m, 1), mt_lives(m, 2), mt_lives(m, 3), mt_energy(m, 0),
               mt_energy(m, 1), mt_energy(m, 2), mt_energy(m, 3));
}

static void ms_finish(ModStats *s)
{
    printf("mod-stats: cuadros jugando %lld, bajadas de vidas %lld, subidas de vidas %lld, bajadas de energia %lld, "
           "energia minima %d, estado maximo %d (estado de nivel %d)\n",
           s->play_frames, s->lives_drops, s->lives_gains, s->energy_drops,
           s->min_energy_playing == 255 ? -1 : s->min_energy_playing, s->max_stage_state,
           s->max_stage_state);
}

#endif
