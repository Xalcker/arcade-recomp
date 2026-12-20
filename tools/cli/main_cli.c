/*
 * simpsons-cli — ejecución sin ventana, para pruebas y descubrimiento.
 *
 *   simpsons-cli [--rom-dir dir] [--frames N] [--mode recomp|discover|interp|validate]
 *                [--shot archivo.png] [--shot-every N] [--cov archivo] [--coin-at N] [--wav archivo]
 *                [--start-at N] [--autoplay] [--players N]
 *                [--dump-frames archivo [--dump-samples N] [--dump-chips] [--dump-reads N]]  volcado por cuadro (formato v1 del oráculo,
 *                                    el de tools/mame_frames.lua); --dump-samples corta tras N entradas a la IRQ (cuadros),
 *                                    como MAME; --dump-chips anota también las escrituras del Z80 a los chips de sonido;
 *                                    --dump-reads N, las N primeras lecturas de 0x1F81 y 0x1FCA (128 por omisión)
 *                [--state archivo --save-at N --load-at N]
 *                [--menu-shot a.png [--menu-sel N] [--menu-slot N] [--menu-vol N] [--menu-msg texto]]
 *                                    dibuja el menú del juego sobre el cuadro final (más a.png a 3x: a_x3.png)
 *                [--menu-page 1|2]   (con --menu-shot) abre «Ajustes del juego» (1) o «Mods» (2)
 *                [--set ID]          versión del juego (set de MAME: simpsons, simpsons2pj...); por omisión simpsons.
 *                                    Con --mode discover y sin --cov, la cobertura va a coverage/ID_cov.txt
 *                [--list-sets]       lista las versiones con ROMs completas en --rom-dir y las recompiladas en el binario
 *                [--setting I=V ...] cambia el ajuste I (0-7) antes de arrancar y corrige la suma de la EEPROM
 *                                    (también se acepta --set I=V, por compatibilidad)
 *                [--nvram f] [--nvram-out f]  carga / guarda la EEPROM (128 bytes)
 *                [--settings-dump] [--settings-factory-check]  muestra los ajustes / compara la imagen de fábrica
 *                [--rewind-test N]  graba N cuadros, rebobina y comprueba que todo es idéntico
 *                [--wide E]          pantalla ancha: E columnas más por lado (48 = 16:9); --shot guarda el cuadro ancho
 *                [--service-at N [--test-walk SEMILLA]]  enciende el interruptor de prueba en el cuadro N;
 *                                    con --test-walk el jugador 1 recorre los menús al azar (descubrimiento)
 */
#include "../../src/machine/simpsons.h"
#include "../../src/machine/savestate.h"
#include "../../src/machine/rewind.h"
#include "../../src/app/menu.h"
#include "../../src/machine/settings.h"
#include "../../src/machine/romsets.h"
#include "modtest.h"
#include <time.h>
#include "../../src/cpu/kruntime.h"
#include "../../src/video/video.h"
#include "../../src/video/k052109.h"
#include "../../src/video/k053247.h"
#include "../../src/sound/ym2151.h"
#include "../../src/sound/k053260.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void write_bmp(const char *path, const uint32_t *px, int w, int h)
{
    FILE *f = fopen(path, "wb");
    if (!f)
        return;
    int rowbytes = w * 3, pad = (4 - rowbytes % 4) % 4;
    int size = 54 + (rowbytes + pad) * h;
    uint8_t hdr[54] = { 'B', 'M' };
    hdr[2] = (uint8_t)size; hdr[3] = (uint8_t)(size >> 8); hdr[4] = (uint8_t)(size >> 16);
    hdr[10] = 54; hdr[14] = 40;
    hdr[18] = (uint8_t)w; hdr[19] = (uint8_t)(w >> 8);
    hdr[22] = (uint8_t)h; hdr[23] = (uint8_t)(h >> 8);
    hdr[26] = 1; hdr[28] = 24;
    fwrite(hdr, 1, 54, f);
    for (int y = h - 1; y >= 0; y--) {
        for (int x = 0; x < w; x++) {
            uint32_t p = px[y * w + x];
            uint8_t bgr[3] = { (uint8_t)p, (uint8_t)(p >> 8), (uint8_t)(p >> 16) };
            fwrite(bgr, 1, 3, f);
        }
        static const uint8_t z[3] = { 0, 0, 0 };
        fwrite(z, 1, (size_t)pad, f);
    }
    fclose(f);
}

/* PNG sin compresión (bloques "stored" de deflate), sin dependencias. */
static uint32_t crc_tab[256];
static uint32_t png_crc(const uint8_t *p, size_t n, uint32_t c)
{
    if (!crc_tab[1])
        for (uint32_t i = 0; i < 256; i++) {
            uint32_t v = i;
            for (int k = 0; k < 8; k++)
                v = (v >> 1) ^ (0xEDB88320u & (0u - (v & 1)));
            crc_tab[i] = v;
        }
    c = ~c;
    for (size_t i = 0; i < n; i++)
        c = crc_tab[(c ^ p[i]) & 0xFF] ^ (c >> 8);
    return ~c;
}
static void put32(uint8_t *p, uint32_t v) { p[0] = (uint8_t)(v >> 24); p[1] = (uint8_t)(v >> 16); p[2] = (uint8_t)(v >> 8); p[3] = (uint8_t)v; }
static void png_chunk(FILE *f, const char *type, const uint8_t *data, uint32_t len)
{
    uint8_t b[8];
    put32(b, len);
    memcpy(b + 4, type, 4);
    fwrite(b, 1, 8, f);
    if (len)
        fwrite(data, 1, len, f);
    uint32_t c = png_crc((const uint8_t *)type, 4, 0);
    c = png_crc(data, len, c);
    put32(b, c);
    fwrite(b, 1, 4, f);
}
static void write_png(const char *path, const uint32_t *px, int w, int h)
{
    FILE *f = fopen(path, "wb");
    if (!f)
        return;
    static const uint8_t sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 };
    fwrite(sig, 1, 8, f);
    uint8_t ihdr[13];
    put32(ihdr, (uint32_t)w);
    put32(ihdr + 4, (uint32_t)h);
    ihdr[8] = 8; ihdr[9] = 2; ihdr[10] = 0; ihdr[11] = 0; ihdr[12] = 0;
    png_chunk(f, "IHDR", ihdr, 13);
    size_t raw_len = (size_t)h * (size_t)(1 + w * 3);
    uint8_t *raw = (uint8_t *)malloc(raw_len);
    size_t o = 0;
    for (int y = 0; y < h; y++) {
        raw[o++] = 0;
        for (int x = 0; x < w; x++) {
            uint32_t p = px[y * w + x];
            raw[o++] = (uint8_t)(p >> 16);
            raw[o++] = (uint8_t)(p >> 8);
            raw[o++] = (uint8_t)p;
        }
    }
    size_t nblocks = (raw_len + 65534) / 65535;
    size_t zlen = 2 + raw_len + nblocks * 5 + 4;
    uint8_t *z = (uint8_t *)malloc(zlen);
    size_t zo = 0;
    z[zo++] = 0x78;
    z[zo++] = 0x01;
    uint32_t a = 1, b2 = 0;
    for (size_t i = 0; i < raw_len; i++) {
        a = (a + raw[i]) % 65521;
        b2 = (b2 + a) % 65521;
    }
    for (size_t pos = 0; pos < raw_len; pos += 65535) {
        size_t n = raw_len - pos < 65535 ? raw_len - pos : 65535;
        z[zo++] = (uint8_t)(pos + n >= raw_len ? 1 : 0);
        z[zo++] = (uint8_t)n;
        z[zo++] = (uint8_t)(n >> 8);
        z[zo++] = (uint8_t)~n;
        z[zo++] = (uint8_t)(~n >> 8);
        memcpy(z + zo, raw + pos, n);
        zo += n;
    }
    put32(z + zo, (b2 << 16) | a);
    zo += 4;
    png_chunk(f, "IDAT", z, (uint32_t)zo);
    png_chunk(f, "IEND", NULL, 0);
    free(raw);
    free(z);
    fclose(f);
}

static void write_image(const char *path, const uint32_t *px, int w, int h)
{
    size_t n = strlen(path);
    if (n > 4 && !strcmp(path + n - 4, ".png"))
        write_png(path, px, w, h);
    else
        write_bmp(path, px, w, h);
}

/* --wide E: pantalla ancha (g_video_wide); las capturas guardan el cuadro ancho. */
static int s_wide;

static void write_frame(const char *path, const Machine *m)
{
    if (!s_wide)
        write_image(path, m->frame, SCREEN_W, SCREEN_H);
    else
        write_image(path, g_video_wide_frame, SCREEN_W + 2 * s_wide, SCREEN_H);
}

/* --menu-shot: dibuja el menú superpuesto sobre una copia del cuadro actual y
 * lo guarda en PNG (a escala 1 y, además, a 3x con sufijo _x3 para revisarlo). */
static const char *s_menu_shot;
static int s_menu_sel, s_menu_slot = 3, s_menu_vol = 70;
static const char *s_menu_msg = "";
static int s_menu_page;           /* 1 = ajustes del juego, 2 = mods (--menu-page) */
static int s_menu_mods_off;       /* la versión elegida no admite mods */
static const uint8_t *s_menu_nv;  /* EEPROM de la que salen los valores de los ajustes */

static void write_menu_shot(const uint32_t *frame)
{
    static uint32_t out[SCREEN_W * SCREEN_H], big[SCREEN_W * 3 * SCREEN_H * 3];
    Menu menu;
    menu_open(&menu, s_menu_slot, s_menu_vol, 0, (1u << 1) | (1u << 3) | (1u << 7));
    if (s_menu_nv)
        menu_load_settings(&menu, s_menu_nv);
    menu_set_mods(&menu, g_mods, g_mod_stage);
    menu_set_mods_off(&menu, s_menu_mods_off);
    if (s_menu_page == 1 || s_menu_page == 2) {
        for (int i = 0; i < (s_menu_page == 1 ? 6 : 7); i++) /* hasta «Ajustes del juego» o «Mods» */
            menu_input(&menu, MI_DOWN);
        menu_input(&menu, MI_ACCEPT);
    }
    for (int i = 0; i < s_menu_sel; i++)
        menu_input(&menu, MI_DOWN);
    if (s_menu_msg[0])
        menu_set_message(&menu, s_menu_msg);
    menu_draw(&menu, frame, out, SCREEN_W, SCREEN_H);
    write_image(s_menu_shot, out, SCREEN_W, SCREEN_H);
    for (int y = 0; y < SCREEN_H * 3; y++)
        for (int x = 0; x < SCREEN_W * 3; x++)
            big[y * SCREEN_W * 3 + x] = out[(y / 3) * SCREEN_W + x / 3];
    char p[600];
    size_t n = strlen(s_menu_shot);
    if (n > 4 && !strcmp(s_menu_shot + n - 4, ".png"))
        snprintf(p, sizeof p, "%.*s_x3.png", (int)(n - 4), s_menu_shot);
    else
        snprintf(p, sizeof p, "%s_x3.png", s_menu_shot);
    write_image(p, big, SCREEN_W * 3, SCREEN_H * 3);
}

/* WAV estéreo de 16 bits; el encabezado se completa al cerrar. */
static void wav_put32(FILE *f, uint32_t v)
{
    uint8_t b[4] = { (uint8_t)v, (uint8_t)(v >> 8), (uint8_t)(v >> 16), (uint8_t)(v >> 24) };
    fwrite(b, 1, 4, f);
}

static void wav_header(FILE *f, int rate, uint32_t data_bytes)
{
    fseek(f, 0, SEEK_SET);
    fwrite("RIFF", 1, 4, f);
    wav_put32(f, 36 + data_bytes);
    fwrite("WAVEfmt ", 1, 8, f);
    wav_put32(f, 16);
    wav_put32(f, 0x00020001); /* PCM, 2 canales */
    wav_put32(f, (uint32_t)rate);
    wav_put32(f, (uint32_t)rate * 4);
    wav_put32(f, 0x00100004); /* alineación 4, 16 bits */
    fwrite("data", 1, 4, f);
    wav_put32(f, data_bytes);
}

/* Modo de prueba (--service-at N [--test-walk SEMILLA]): el interruptor de prueba queda encendido
 * desde el cuadro N; con --test-walk, el jugador 1 pulsa botones al azar para recorrer los menús. */
static int s_service_at = -1;
static unsigned s_test_walk; /* 0 = sin recorrido */

static void test_walk_inputs(Inputs *in, int f)
{
    static const uint8_t k_keys[] = { IN_UP, IN_DOWN, IN_UP, IN_DOWN, IN_LEFT, IN_RIGHT, IN_B1, IN_B1, IN_B2, IN_START };
    int t = f - s_service_at - 240; /* deja que el modo de prueba arranque */
    if (t < 0 || (t % 14) >= 5)
        return;
    unsigned r = s_test_walk + (unsigned)(t / 14) * 2654435761u;
    r ^= r >> 15;
    r *= 2246822519u;
    r ^= r >> 13;
    in->player[0] |= k_keys[r % (sizeof k_keys)];
}

/* Entradas de un cuadro (las de la prueba automática dependen del cuadro y del generador). */
static void gen_inputs(Inputs *in, int f, unsigned *rng, int autoplay, int players, int coin_at, int start_at)
{
    memset(in, 0, sizeof *in);
    if (s_service_at >= 0 && f >= s_service_at) {
        in->service = 1;
        if (s_test_walk)
            test_walk_inputs(in, f);
        return;
    }
    if (coin_at >= 0 && f >= coin_at && f < coin_at + 6)
        in->coin = 1;
    if (start_at >= 0 && f >= start_at && f < start_at + 6)
        in->player[0] = IN_START;
    if (autoplay && f > 300) {
        /* entradas pseudoaleatorias para recorrer más código */
        if ((f % 600) < 6) in->coin = (uint8_t)((1 << players) - 1);
        if ((f % 600) >= 30 && (f % 600) < 36)
            for (int p = 0; p < players; p++) in->player[p] |= IN_START;
        for (int p = 0; p < 4; p++) {
            if ((f % 8) == 0) {
                *rng = *rng * 1103515245u + 12345u;
                in->player[p] = (uint8_t)((in->player[p] & IN_START) | ((*rng >> 16) & 0x3F));
            }
        }
    }
}

/* ------------------------------------------------------------------ */
/* Prueba del rebobinado                                                */
/* ------------------------------------------------------------------ */

static double now_ms(void)
{
    struct timespec ts;
    timespec_get(&ts, TIME_UTC);
    return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1e6;
}

static uint64_t fnv64(const uint8_t *b, size_t n)
{
    uint64_t h = 1469598103934665603ull;
    for (size_t i = 0; i < n; i++)
        h = (h ^ b[i]) * 1099511628211ull;
    return h;
}

#define RT_REFS 128 /* estados completos de referencia (los últimos cuadros) */

typedef struct RT {
    Machine *m;
    Rewind *rw;
    int n_frames;
    size_t sz;
    uint8_t *buf, *refs;
    uint64_t *hs;
    Inputs *inp;
    int exact, hashed; /* comparaciones byte a byte y por huella que salieron bien */
} RT;

/* Compara el estado actual de la máquina con el que tenía en ese cuadro. */
static int rt_check(RT *t, int expect_frames)
{
    state_save(t->m, t->buf);
    uint64_t fr = t->m->frame_no;
    if ((int)fr != expect_frames) {
        printf("rebobinado: FALLO: se esperaba el cuadro %d y se obtuvo %llu\n", expect_frames, (unsigned long long)fr);
        return 0;
    }
    int idx = (int)fr - 1;
    if (fnv64(t->buf, t->sz) != t->hs[idx]) {
        printf("rebobinado: FALLO: la huella del cuadro %d no coincide\n", idx);
        return 0;
    }
    t->hashed++;
    if (idx >= t->n_frames - RT_REFS) {
        if (memcmp(t->buf, t->refs + (size_t)(idx % RT_REFS) * t->sz, t->sz)) {
            printf("rebobinado: FALLO: el estado del cuadro %d no es idéntico byte a byte\n", idx);
            return 0;
        }
        t->exact++;
    }
    return 1;
}

/* Retrocede hasta `steps` instantáneas (o todas si steps < 0) comprobando cada una. */
static int rt_rewind(RT *t, int steps, const char *name, int *done)
{
    int base = (t->n_frames / REWIND_INTERVAL) * REWIND_INTERVAL;
    int k = 0;
    while (steps < 0 || k < steps) {
        if (!rewind_step(t->rw, t->m))
            break;
        k++;
        if (!rt_check(t, base - k * REWIND_INTERVAL))
            return 0;
    }
    *done = k;
    printf("rebobinado: %s: %d pasos atrás, hasta el cuadro %llu, todos idénticos\n", name, k,
           (unsigned long long)t->m->frame_no);
    return 1;
}

/* Termina el rebobinado y vuelve a jugar hasta el final con las mismas entradas. */
static int rt_resume_and_finish(RT *t, const char *name, uint64_t want)
{
    rewind_resume(t->rw, t->m);
    for (int f = (int)t->m->frame_no; f < t->n_frames; f++) {
        t->m->in = t->inp[f];
        machine_run_frame(t->m);
        rewind_record(t->rw, t->m);
        if (kruntime_error()) {
            printf("rebobinado: FALLO: error de ejecución en el cuadro %d: %s\n", f, kruntime_error());
            return 0;
        }
        state_save(t->m, t->buf);
        if (fnv64(t->buf, t->sz) != t->hs[f]) {
            printf("rebobinado: FALLO: tras reanudar, el cuadro %d difiere del original\n", f);
            return 0;
        }
    }
    uint64_t h = fnv64(t->buf, t->sz);
    printf("rebobinado: %s: huella final tras reanudar %016llx (original %016llx)%s\n", name,
           (unsigned long long)h, (unsigned long long)want, h == want ? "" : " DIFIERE");
    return h == want;
}

static int run_rewind_test(Machine *m, int N, int autoplay, int players, int coin_at, int start_at)
{
    RT t;
    memset(&t, 0, sizeof t);
    t.m = m;
    t.n_frames = N;
    t.sz = state_size();
    t.rw = rewind_create(REWIND_DEFAULT_BUDGET);
    t.buf = (uint8_t *)malloc(t.sz);
    t.refs = (uint8_t *)malloc((size_t)RT_REFS * t.sz);
    t.hs = (uint64_t *)malloc((size_t)N * sizeof(uint64_t));
    t.inp = (Inputs *)malloc((size_t)N * sizeof(Inputs));
    if (!t.rw || !t.buf || !t.refs || !t.hs || !t.inp) {
        printf("rebobinado: FALLO: sin memoria\n");
        return 1;
    }
    unsigned rng = 12345;
    for (int f = 0; f < N; f++)
        gen_inputs(&t.inp[f], f, &rng, autoplay, players, coin_at, start_at);

    /* Partida original: se graba, y se guarda una huella por cuadro más los últimos estados completos. */
    double t_rec = 0, t_run = 0;
    for (int f = 0; f < N; f++) {
        m->in = t.inp[f];
        double a = now_ms();
        machine_run_frame(m);
        double b = now_ms();
        rewind_record(t.rw, m);
        double c = now_ms();
        t_run += b - a;
        t_rec += c - b;
        if (kruntime_error()) {
            printf("rebobinado: FALLO: error de ejecución en el cuadro %d: %s\n", f, kruntime_error());
            return 1;
        }
        state_save(m, t.buf);
        t.hs[f] = fnv64(t.buf, t.sz);
        memcpy(t.refs + (size_t)(f % RT_REFS) * t.sz, t.buf, t.sz);
    }
    uint64_t want = t.hs[N - 1];
    int cnt = rewind_count(t.rw);
    size_t used = rewind_ring_used(t.rw);
    printf("rebobinado: %d cuadros, %d instantáneas (una cada %d cuadros) = %.1f s de historial\n", N, cnt,
           REWIND_INTERVAL, rewind_seconds(t.rw));
    printf("rebobinado: anillo %.2f MB usados de %.0f MB (media %.1f KB por instantánea), memoria total %.1f MB\n",
           used / 1048576.0, REWIND_DEFAULT_BUDGET / 1048576.0, cnt ? used / 1024.0 / cnt : 0.0,
           rewind_memory(t.rw) / 1048576.0);
    if (cnt)
        printf("rebobinado: 30 s de juego ~ %.1f MB\n",
               30.0 * FRAME_RATE / REWIND_INTERVAL * ((double)used / cnt) / 1048576.0);
    printf("rebobinado: costo de grabar %.1f us por cuadro (el cuadro de emulación cuesta %.2f ms)\n",
           t_rec * 1000.0 / N, t_run / N);
    printf("rebobinado: huella original %016llx\n", (unsigned long long)want);

    int ok = 1, d1 = 0, d2 = 0, d3 = 0;
    /* 1) retroceder la mitad del historial y seguir jugando */
    ok = ok && rt_rewind(&t, cnt / 2 > 0 ? cnt / 2 : 1, "fase 1 (mitad del historial)", &d1);
    ok = ok && rt_resume_and_finish(&t, "fase 1", want);
    /* 2) el historial grabado tras reanudar también tiene que ser correcto */
    ok = ok && rt_rewind(&t, 40, "fase 2 (tras reanudar)", &d2);
    ok = ok && rt_resume_and_finish(&t, "fase 2", want);
    /* 3) retroceder hasta agotar el historial */
    ok = ok && rt_rewind(&t, -1, "fase 3 (todo el historial)", &d3);
    ok = ok && rt_resume_and_finish(&t, "fase 3", want);
    printf("rebobinado: %d comprobaciones byte a byte, %d por huella\n", t.exact, t.hashed);
    printf(ok ? "rebobinado: OK\n" : "rebobinado: FALLO\n");
    rewind_destroy(t.rw);
    return ok ? 0 : 1;
}

int main(int argc, char **argv)
{
    const char *romdir = "simpsons";
    const char *shot = NULL;
    const char *cov = NULL;
    const char *wav = NULL;
    int frames = 600, mode = KMODE_RECOMP, shot_every = 0;
    int coin_at = -1, start_at = -1, autoplay = 0, players = 1;
    int sound_scan = 0, sound_scan_from = 0, sound_scan_to = 0, sound_scan_frames = 0;
    int save_at = -1, load_at = -1, rewind_test = 0;
    const char *state_path = NULL, *nvram_path = NULL, *nvram_out = NULL;
    int set_idx[SETTINGS_COUNT], set_val[SETTINGS_COUNT], nsets = 0, settings_dump = 0, settings_factory_cmp = 0;
    FrameHasher fh = { 0 };
    ModStats ms = { 0 };
    int hash_frames = 0, hash_every = 1000, mod_stats = 0, stats_every = 600;
    const char *hash_log = NULL;
    const char *game_set = "simpsons";
    int list_sets = 0;
    const char *dump_path = NULL;
    int dump_samples = 0, dump_chips = 0, dump_reads = 128;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--rom-dir") && i + 1 < argc) romdir = argv[++i];
        else if (!strcmp(argv[i], "--frames") && i + 1 < argc) frames = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--shot") && i + 1 < argc) shot = argv[++i];
        else if (!strcmp(argv[i], "--menu-shot") && i + 1 < argc) s_menu_shot = argv[++i];
        else if (!strcmp(argv[i], "--menu-sel") && i + 1 < argc) s_menu_sel = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--menu-slot") && i + 1 < argc) s_menu_slot = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--menu-vol") && i + 1 < argc) s_menu_vol = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--menu-msg") && i + 1 < argc) s_menu_msg = argv[++i];
        else if (!strcmp(argv[i], "--menu-msg-file") && i + 1 < argc) {
            /* el mensaje en un archivo UTF-8 (los argumentos de la consola no lo son) */
            static char buf[96];
            FILE *mf = fopen(argv[++i], "rb");
            size_t got = mf ? fread(buf, 1, sizeof buf - 1, mf) : 0;
            if (mf)
                fclose(mf);
            while (got > 0 && (buf[got - 1] == '\n' || buf[got - 1] == '\r'))
                got--;
            buf[got] = 0;
            s_menu_msg = buf;
        }
        else if (!strcmp(argv[i], "--shot-every") && i + 1 < argc) shot_every = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--wide") && i + 1 < argc) { s_wide = atoi(argv[++i]); if (s_wide < 0) s_wide = 0; if (s_wide > VIDEO_WIDE_MAX) s_wide = VIDEO_WIDE_MAX; g_video_wide = s_wide; }
        else if (!strcmp(argv[i], "--cov") && i + 1 < argc) cov = argv[++i];
        else if (!strcmp(argv[i], "--coin-at") && i + 1 < argc) coin_at = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--service-at") && i + 1 < argc) s_service_at = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--test-walk") && i + 1 < argc) s_test_walk = (unsigned)strtoul(argv[++i], NULL, 0);
        else if (!strcmp(argv[i], "--start-at") && i + 1 < argc) start_at = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--autoplay")) autoplay = 1;
        else if (!strcmp(argv[i], "--players") && i + 1 < argc) players = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--wav") && i + 1 < argc) wav = argv[++i];
        else if (!strcmp(argv[i], "--eeprom-nodummy")) eeprom_dummy_bit = 0;
        else if (!strcmp(argv[i], "--nvram") && i + 1 < argc) nvram_path = argv[++i];
        else if (!strcmp(argv[i], "--nvram-out") && i + 1 < argc) nvram_out = argv[++i];
        else if (!strcmp(argv[i], "--list-sets")) list_sets = 1;
        else if ((!strcmp(argv[i], "--set") || !strcmp(argv[i], "--setting")) && i + 1 < argc) {
            /* --setting I=V: ajuste I (0..7, ver settings.c) con el valor V, antes de arrancar;
             * --set ID: versión del juego (un valor con la forma I=V se toma como ajuste, como antes) */
            int si, sv;
            const char *val = argv[++i];
            if (!strcmp(argv[i - 1], "--set") && !strchr(val, 0x3D)) {
                game_set = val;
            } else {
                if (sscanf(val, "%d=%d", &si, &sv) != 2 || si < 0 || si >= SETTINGS_COUNT || nsets >= SETTINGS_COUNT) {
                    fprintf(stderr, "%s espera I=V con I entre 0 y %d\n", argv[i - 1], SETTINGS_COUNT - 1);
                    return 2;
                }
                set_idx[nsets] = si;
                set_val[nsets++] = sv;
            }
        }
        else if (!strcmp(argv[i], "--settings-dump")) settings_dump = 1;
        else if (!strcmp(argv[i], "--settings-factory-check")) settings_factory_cmp = 1;
        else if (!strcmp(argv[i], "--mod") && i + 1 < argc) {
            /* --mod vidas,invencible,nivel=3: mods activos desde el cuadro 0 */
            uint32_t fl = 0;
            int st = 1;
            char merr[160];
            if (mods_parse(argv[++i], &fl, &st, merr, sizeof merr)) {
                fprintf(stderr, "--mod: %s\n", merr);
                return 2;
            }
            mods_set(fl, st);
        }
        else if (!strcmp(argv[i], "--mod-at") && i + 1 < argc) {
            /* --mod-at N:ESPEC: desde el cuadro N se aplica ESPEC (ninguno = todo apagado) */
            if (modtest_add_event(argv[++i])) {
                fprintf(stderr, "--mod-at espera N:vidas,invencible,nivel=K o N:ninguno\n");
                return 2;
            }
        }
        else if (!strcmp(argv[i], "--hash-frames")) hash_frames = 1;
        else if (!strcmp(argv[i], "--hash-every") && i + 1 < argc) hash_every = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--hash-log") && i + 1 < argc) hash_log = argv[++i];
        else if (!strcmp(argv[i], "--mod-stats")) mod_stats = 1;
        else if (!strcmp(argv[i], "--stats-every") && i + 1 < argc) stats_every = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--menu-page") && i + 1 < argc) s_menu_page = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--state") && i + 1 < argc) state_path = argv[++i];
        else if (!strcmp(argv[i], "--save-at") && i + 1 < argc) save_at = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--load-at") && i + 1 < argc) load_at = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--dump-frames") && i + 1 < argc) dump_path = argv[++i];
        else if (!strcmp(argv[i], "--dump-samples") && i + 1 < argc) dump_samples = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--dump-chips")) dump_chips = 1;
        else if (!strcmp(argv[i], "--dump-reads") && i + 1 < argc) dump_reads = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--rewind-test") && i + 1 < argc) rewind_test = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--sound-scan") && i + 3 < argc) {
            sound_scan = 1;
            sound_scan_from = (int)strtol(argv[++i], NULL, 16);
            sound_scan_to = (int)strtol(argv[++i], NULL, 16);
            sound_scan_frames = atoi(argv[++i]);
        }
        else if (!strcmp(argv[i], "--mode") && i + 1 < argc) {
            const char *m = argv[++i];
            mode = !strcmp(m, "discover") ? KMODE_DISCOVER : !strcmp(m, "interp") ? KMODE_INTERP
                 : !strcmp(m, "validate") ? KMODE_VALIDATE : KMODE_RECOMP;
        } else {
            fprintf(stderr, "argumento desconocido: %s\n", argv[i]);
            return 2;
        }
    }
    if (list_sets) {
        for (int i = 0; i < romset_count(); i++) {
            char why[160] = "";
            int ok = romset_check(romdir, i, why, sizeof why) == 0;
            printf("%-13s %-3s %-9s %s%s%s\n", romset_get(i)->id, ok ? "ROM" : "---", kruntime_has_set(romset_get(i)->id) ? "compilado" : "sin-codigo",
                   romset_get(i)->title, ok ? "" : " — ", why);
        }
        return 0;
    }
    int set = romset_find(game_set);
    if (set < 0) {
        fprintf(stderr, "--set: versión desconocida «%s» (usa --list-sets)\n", game_set);
        return 2;
    }
    if (kruntime_select_set(game_set)) {
        fprintf(stderr, "La versión «%s» no está recompilada en este binario (usa --list-sets).\n", game_set);
        return 2;
    }
    if (set != ROMSET_PARENT && (g_mods || s_nmod_events)) {
        fprintf(stderr, "Los mods solo están disponibles en la versión principal (simpsons).\n");
        return 2;
    }
    if (mode != KMODE_RECOMP && !kruntime_has_interp()) {
        fprintf(stderr, "Este binario se compiló sin intérprete; solo admite --mode recomp.\n");
        return 2;
    }
    if (mode == KMODE_VALIDATE && (g_mods || s_nmod_events)) {
        fprintf(stderr, "La validación solo se admite con todos los mods apagados (quita --mod y --mod-at).\n");
        return 2;
    }
    if (g_mods) {
        char mt[160];
        mods_format(g_mods, g_mod_stage, mt, sizeof mt);
        printf("mods activos: %s\n", mt);
    }

    static Machine m;
    char err[512];
    g_m = &m;
    if (machine_load_set(&m, set, romdir, err, sizeof err)) {
        fprintf(stderr, "error: %s\n", err);
        return 1;
    }
    menu_set_tiles(m.tiles, 0x100000);
    int nb = kruntime_init(mode);
    printf("versión: %s — %s\n", game_set, romset_get(set)->title);
    printf("bloques recompilados: %d\n", nb);
    if (players > m.nplayers)
        players = m.nplayers; /* las versiones de 2 jugadores solo tienen 2 juegos de controles */
    eeprom_init(&m.eeprom, m.eeprom_default);
    if (nvram_path && machine_load_nvram(&m, nvram_path))
        fprintf(stderr, "no se pudo cargar la NVRAM %s\n", nvram_path);
    if (settings_factory_cmp) {
        /* la imagen de fábrica calculada debe ser idéntica a simpsons.12c.nv */
        uint8_t fac[SETTINGS_EEPROM_SIZE];
        settings_factory(fac);
        if (set != ROMSET_PARENT)
            settings_reset_values_from(fac, m.eeprom_default); /* las demás versiones traen otros valores de fábrica */
        printf("imagen de fábrica calculada %s el .nv de MAME de la versión\n",
               memcmp(fac, m.eeprom_default, sizeof fac) ? "DIFIERE de" : "idéntica a");
    }
    if (nsets) {
        for (int k = 0; k < nsets; k++)
            settings_set(m.eeprom.mem, set_idx[k], set_val[k]);
        settings_fix_checksum(m.eeprom.mem);
    }
    if (settings_dump) {
        printf("suma de verificación %s\n", settings_checksum_ok(m.eeprom.mem) ? "correcta" : "INCORRECTA");
        for (int k = 0; k < SETTINGS_COUNT; k++) {
            const SettingDef *d = settings_def(k);
            printf("  %d %-20s = %s (byte %02X = %02X)\n", k, d->label, d->names[settings_get(m.eeprom.mem, k)],
                   d->offset, m.eeprom.mem[d->offset]);
        }
    }
    s_menu_nv = m.eeprom.mem;
    s_menu_mods_off = set != ROMSET_PARENT;
    machine_reset(&m);

    if (sound_scan) {
        /* Reproduce cada comando de sonido por separado y mide cuánto dura y
         * qué tan fuerte suena (para armar la lista de la prueba de sonido). */
        for (int cmd = sound_scan_from; cmd <= sound_scan_to; cmd++) {
            machine_sound_reset(&m);
            for (int f = 0; f < 240; f++)
                machine_run_sound_frame(&m);
            machine_sound_command(&m, (uint8_t)cmd, 0);
            int peak = 0, last = -1, first = -1;
            for (int f = 0; f < sound_scan_frames; f++) {
                machine_run_sound_frame(&m);
                int fp = 0;
                for (int s = 0; s < m.audio_count * 2; s++) {
                    int v = m.audio[s] < 0 ? -m.audio[s] : m.audio[s];
                    if (v > fp) fp = v;
                }
                if (fp > peak) peak = fp;
                if (fp > 300) {
                    if (first < 0) first = f;
                    last = f;
                }
                if (kruntime_error()) {
                    fprintf(stderr, "%02X: %s\n", cmd, kruntime_error());
                    return 3;
                }
            }
            printf("CMD %02X pico %5d inicio %4d fin %5d%s\n", cmd, peak, first, last,
                   last >= sound_scan_frames - 1 ? " (sigue)" : "");
        }
        return 0;
    }

    FILE *wf = wav ? fopen(wav, "wb") : NULL;
    uint32_t wav_bytes = 0;
    int wav_peak = 0;
    long long wav_loud = 0;
    if (wf)
        wav_header(wf, (int)SOUND_RATE, 0);
    if (rewind_test > 0) {
        int r = run_rewind_test(&m, rewind_test, autoplay, players, coin_at, start_at);
        return r;
    }
    if (hash_frames && fh_init(&fh, hash_every, hash_log)) {
        fprintf(stderr, "no se pudo iniciar --hash-frames\n");
        return 1;
    }
    if (mod_stats)
        ms_init(&ms, stats_every);
    if (dump_path && machine_dump_open(dump_path, (uint64_t)(dump_samples > 0 ? dump_samples : 0), dump_chips,
                                          (unsigned)(dump_reads > 0 ? dump_reads : 0))) {
        fprintf(stderr, "no se pudo abrir %s\n", dump_path);
        return 1;
    }
    unsigned rng = 12345;
    for (int f = 0; f < frames; f++) {
        gen_inputs(&m.in, f, &rng, autoplay, players, coin_at, start_at);
        if (s_nmod_events)
            modtest_apply_events(f);
        if (load_at >= 0 && f < load_at)
            continue; /* solo se avanza el generador de entradas */
        if (state_path && f == save_at) {
            if (state_save_file(&m, state_path)) { fprintf(stderr, "no se pudo guardar %s\n", state_path); return 1; }
            printf("estado guardado en el cuadro %d\n", f);
        }
        if (state_path && f == load_at) {
            int lr = state_load_file(&m, state_path);
            if (lr == -3) {
                int o = romset_find(state_file_set());
                fprintf(stderr, "%s es un estado de otra versión del juego (%s) y no se puede cargar en «%s»\n", state_path,
                        o >= 0 ? romset_get(o)->title : state_file_set(), game_set);
                return 1;
            }
            if (lr) { fprintf(stderr, "no se pudo cargar %s (%d)\n", state_path, lr); return 1; }
            kruntime_resync();
            printf("estado cargado en el cuadro %d\n", f);
        }
        machine_run_frame(&m);
        if (machine_dump_done())
            break; /* ya están los cuadros pedidos con --dump-samples */
        if (fh.enabled)
            fh_frame(&fh, &m, f);
        if (ms.enabled)
            ms_frame(&ms, &m, f);
        if (wf) {
            fwrite(m.audio, 4, (size_t)m.audio_count, wf);
            wav_bytes += (uint32_t)m.audio_count * 4;
            for (int s = 0; s < m.audio_count * 2; s++) {
                int v = m.audio[s] < 0 ? -m.audio[s] : m.audio[s];
                if (v > wav_peak) wav_peak = v;
                if (v > 1000) wav_loud++;
            }
        }
        if (shot_every && shot && (f % shot_every) == 0) {
            char p[512];
            snprintf(p, sizeof p, "%s_%05d.png", shot, f);
            write_frame(p, &m);
        }
        if (kruntime_error()) {
            fprintf(stderr, "cuadro %d: %s\n", f, kruntime_error());
            break;
        }
    }
    machine_dump_close();
    if (fh.enabled)
        fh_finish(&fh);
    if (ms.enabled)
        ms_finish(&ms);
    if (wf) {
        wav_header(wf, (int)SOUND_RATE, wav_bytes);
        printf("audio: %u muestras, pico %d, muestras > 1000: %lld\n", wav_bytes / 4, wav_peak, wav_loud);
        fclose(wf);
    }
    if (nvram_out && machine_save_nvram(&m, nvram_out))
        fprintf(stderr, "no se pudo guardar la NVRAM %s\n", nvram_out);
    if (s_menu_shot)
        write_menu_shot(m.frame);
    if (shot && !shot_every)
        write_frame(shot, &m);
    printf("bloques ejecutados: %llu, instrucciones interpretadas: %llu, bloques validados: %llu\n",
           (unsigned long long)kruntime_blocks_run(), (unsigned long long)kruntime_interp_insns(),
           (unsigned long long)kruntime_validated());
    printf("PC=%04X banco=%02X\n", m.cpu.pc, m.bank);
    printf("Z80: %d instrucciones recompiladas, %llu bloques validados, %llu instrucciones\n", zruntime_blocks(),
           (unsigned long long)zruntime_validated(), (unsigned long long)m.z80.insns);
    if (getenv("DBG_SND")) {
        for (int r = 0; r < 256; r++) printf("%02X%s", g_ym2151.opm.reg[r], (r & 31) == 31 ? "\n" : " ");
        static const int mapa_op[4] = { 0, 16, 8, 24 };   /* operadores de cada canal en opm.c: M1, M2, C1, C2 */
        for (int c = 0; c < 8; c++) {
            printf("ch%d", c);
            for (int k = 0; k < 4; k++)
                printf(" op%d att %u estado %u", k, g_ym2151.opm.op[c + mapa_op[k]].att, g_ym2151.opm.op[c + mapa_op[k]].estado);
            printf("\n");
        }
        printf("k053260 keyon=%02X mode=%02X\n", g_k053260.chip.llaves, g_k053260.chip.modo);
    }
    { extern unsigned g_dbg_snd[4]; printf("Z80 PC=%04X IFF1=%d IM=%d halted=%d | escrituras YM=%u K053260=%u latch(main)=%u\n", m.z80.pc, m.z80.iff1, m.z80.im, m.z80.halted, g_dbg_snd[0], g_dbg_snd[1], g_dbg_snd[2]); }
    printf("K052109 1C00=%02X 1C80=%02X 1D00=%02X 1E80=%02X | K053246:", g_k052109.ram[0x1C00],
           g_k052109.ram[0x1C80], g_k052109.ram[0x1D00], g_k052109.ram[0x1E80]);
    for (int i = 0; i < 8; i++)
        printf(" %02X", g_k053247.regs[i]);
    printf(" | K053251:");
    for (int i = 0; i < 16; i++)
        printf(" %02X", g_k053251.regs[i]);
    printf("\n");
    char covpath[700];
    if (!cov && mode == KMODE_DISCOVER) {
        romset_coverage_path(SIMPSONS_DEFAULT_COV, set, covpath, sizeof covpath);
        cov = covpath;
    }
    if (cov) {
        int n = kruntime_save_coverage(cov);
        printf("entradas nuevas de cobertura: %d -> %s\n", n, cov);
    }
    {
        /* huella del estado final (para comprobar que cargar un estado reproduce la partida) */
        size_t n = state_size();
        uint8_t *buf = (uint8_t *)malloc(n);
        if (buf) {
            state_save(&m, buf);
            uint64_t h = 1469598103934665603ull;
            for (size_t i = 0; i < n; i++)
                h = (h ^ buf[i]) * 1099511628211ull;
            printf("huella del estado final: %016llx (%zu bytes)\n", (unsigned long long)h, n);
            if (getenv("STATE_DUMP")) state_save_file(&m, getenv("STATE_DUMP"));
            free(buf);
        }
    }
    return kruntime_error() ? 3 : 0;
}
