#include "soundtest.h"
#include "resample.h"
#include "../platform/platform.h"
#include "../machine/simpsons.h"
#include "../machine/romsets.h"
#include "../cpu/kruntime.h"
#include <stdio.h>
#include <string.h>

#define OUT_RATE 48000
#define QUEUE_MAX 16

/* 80-AF: música (9F y AE no suenan; C0-EF repiten las mismas piezas).
 * 01-7E: efectos (39-3B y 78 no suenan; 3F y 7F son comandos con parámetro).
 * 00 detiene todo. */
static SoundEntry s_list[256];
static int s_count;

static void build_list(void)
{
    if (s_count)
        return;
    int n = 0;
    for (int c = 0x80; c <= 0xAF; c++)
        if (c != 0x9F && c != 0xAE)
            s_list[s_count++] = (SoundEntry){ (uint8_t)c, ST_MUSIC, ++n };
    n = 0;
    for (int c = 0x01; c <= 0x7E; c++) {
        if ((c >= 0x39 && c <= 0x3B) || c == 0x3F || c == 0x78)
            continue;
        int loop = c == 0x12 || c == 0x15 || c == 0x1E || c == 0x3D || c == 0x3E;
        s_list[s_count++] = (SoundEntry){ (uint8_t)c, (uint8_t)(loop ? ST_EFFECT_LOOP : ST_EFFECT), ++n };
    }
}

int soundtest_count(void)
{
    build_list();
    return s_count;
}

const SoundEntry *soundtest_entry(int i)
{
    build_list();
    return (i >= 0 && i < s_count) ? &s_list[i] : NULL;
}

void soundtest_entry_name(const SoundEntry *e, char *buf, int len)
{
    if (e->kind == ST_MUSIC)
        snprintf(buf, (size_t)len, "Música %02d  (%02X)", e->number, e->cmd);
    else
        snprintf(buf, (size_t)len, "Efecto %03d  (%02X)%s", e->number, e->cmd,
                 e->kind == ST_EFFECT_LOOP ? "  — en bucle" : "");
}

static Machine s_m;
static int s_open, s_audio;
static uint8_t s_queue[QUEUE_MAX];
static int s_qn, s_gap;
static Resampler s_rs;
static int s_loud_frames; /* cuadros desde el último que sonó */

int soundtest_open(const char *rom_dir, const char *game_set, int cpu_mode, char *err, int errlen)
{
    soundtest_close();
    g_m = &s_m;
    int set = machine_pick_set(rom_dir, game_set); /* el Z80 de cada versión es distinto */
    if (set < 0) {
        snprintf(err, (size_t)errlen, "No hay ninguna versión del juego completa en esa carpeta de ROMs.");
        return -1;
    }
    kruntime_select_set(romset_get(set)->id);
    if (machine_load_set(&s_m, set, rom_dir, err, errlen))
        return -1;
    kruntime_init(cpu_mode);
    machine_sound_reset(&s_m);
    /* El programa de sonido tarda unos 2 s en inicializarse; se adelanta en
     * silencio para que el primer comando suene de inmediato. */
    for (int f = 0; f < 180 && !kruntime_error(); f++)
        machine_run_sound_frame(&s_m);
    s_audio = plat_audio_open(OUT_RATE) == 0;
    memset(&s_rs, 0, sizeof s_rs);
    s_qn = 0;
    s_gap = 0;
    s_loud_frames = 1000;
    s_open = 1;
    if (!s_audio)
        snprintf(err, (size_t)errlen, "No se pudo abrir la salida de audio.");
    return 0;
}

void soundtest_close(void)
{
    if (!s_open)
        return;
    if (s_audio)
        plat_audio_close();
    s_audio = 0;
    machine_free_roms(&s_m);
    s_open = 0;
}

static void enqueue(uint8_t cmd)
{
    if (s_qn < QUEUE_MAX)
        s_queue[s_qn++] = cmd;
}

void soundtest_play(int index)
{
    const SoundEntry *e = soundtest_entry(index);
    if (!e || !s_open)
        return;
    if (e->kind == ST_MUSIC)
        enqueue(0x00); /* la música nueva empieza desde el silencio */
    enqueue(e->cmd);
}

void soundtest_stop(void)
{
    s_qn = 0;
    enqueue(0x00);
}

const char *soundtest_error(void) { return kruntime_error(); }

static void run_frame(void)
{
    /* Un comando por IRQ, como hace el juego: el siguiente sale cuando el
     * Z80 ya aceptó el anterior y pasaron un par de cuadros. */
    if (s_gap > 0)
        s_gap--;
    if (s_qn && !s_m.z80.irq_line && !s_gap) {
        machine_sound_command(&s_m, s_queue[0], 0);
        memmove(s_queue, s_queue + 1, (size_t)(--s_qn));
        s_gap = 2;
    }
    machine_run_sound_frame(&s_m);
    int peak = 0;
    for (int i = 0; i < s_m.audio_count * 2; i++) {
        int v = s_m.audio[i] < 0 ? -s_m.audio[i] : s_m.audio[i];
        if (v > peak)
            peak = v;
    }
    s_loud_frames = peak > 300 ? 0 : s_loud_frames + 1;
}

int soundtest_pump(int volume)
{
    static int16_t out[4096 * 2];
    if (!s_open || kruntime_error())
        return 0;
    g_m = &s_m;
    const int target = OUT_RATE * 8 / 100; /* ~80 ms en cola */
    for (int i = 0; i < 6; i++) {
        if (s_audio && plat_audio_queued() >= target)
            break;
        run_frame();
        if (s_audio) {
            int n = resample(&s_rs, s_m.audio, s_m.audio_count, out, 4096, SOUND_RATE / OUT_RATE, volume);
            plat_audio_write(out, n);
        } else {
            break;
        }
    }
    return s_loud_frames < 30;
}
