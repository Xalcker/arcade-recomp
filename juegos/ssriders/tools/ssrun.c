/*
 * ssrun: corre un set ssriders con una entrada de prueba, con el intérprete o con el código recompilado (ssrecomp).
 *
 *   ssrun <carpeta del set> [--frames N] [--seed S] [--trace archivo] [--recomp] [--diff]
 *
 *   --trace archivo  corre con el intérprete y escribe la traza (BB:DDDDDD por instrucción) para ssrecomp --trace.
 *   --recomp         corre con el código generado y da la métrica y el criterio de F3.
 *   --diff           corre el intérprete y el código generado lado a lado y compara cada cuadro: registros, RAM,
 *                    paleta, sprites y chips. Para en la primera diferencia.
 *   --dump-frames archivo [--dump-samples N]   (con el intérprete o con --recomp) volcado por cuadro en el formato v1 del
 *                    oráculo (arcade-recomp, docs/ORACULO.md), el mismo que escribe mame/volcado_cuadros.lua;
 *                    --dump-samples corta tras N entradas del 68000 a la IRQ.
 *
 * La entrada de prueba depende solo del cuadro y de la semilla (no del azar de la corrida): una moneda de P1 cada
 * 500 cuadros y un botón de P1 cada 40, que cambia con la semilla. Así, una traza y una corrida de prueba con otra
 * semilla recorren código distinto, que es lo que mide el criterio de F3.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ss.h"
#include "ss_io.h"
#include "ss_load.h"
#include "ss_oraculo.h"
#include "ss_placa.h"
#include "ss_sonido.h"
#include "ss_recomp.h"
#include "metrica.h"
#include "ss_video.h"

#ifndef SS_SET_RECOMP
#define SS_SET_RECOMP "ssriders"    /* el set del que se generó el código recompilado */
#endif

static Ss interprete, recompilado;  /* ~1 MB cada uno: static para no llenar la pila */
static long forzar_wd = -1;          /* cuadro en que caduca el watchdog (prueba del reinicio) */
static unsigned cred_max, cred_min = 255;
static int n_jug = 1;               /* --jugadores N (1-4): N monedas y N jugadores que arrancan y juegan con --juego */
static const char *set_nombre = SS_SET_RECOMP; /* --set: uno de los 13 sets de MAME */
static const char *png_dir;          /* --png: carpeta donde guardar imágenes */
static long png_cada = 300;          /* --cada: un PNG cada tantos cuadros */
static int modo_juego;               /* --juego: tras arrancar la partida, el jugador 1 avanza, dispara y salta */
static const char *dump_ruta;        /* --dump-frames: volcado por cuadro del oráculo (formato v1, como mame/volcado_cuadros.lua) */
static long dump_cuadros;            /* --dump-samples: se corta tras N entradas a la IRQ (0 = sin límite) */
static const char *wav_ruta;         /* --wav: archivo donde guardar el audio (estéreo de 16 bits a 55930 Hz) */
static FILE *wav_f;
static u32 wav_muestras;
static int variantes;                /* --variantes: del cuadro 1500, 36 combinaciones de atenuado y sombra de 10 cuadros cada una */
static unsigned no_impl;             /* usos de funciones de vídeo sin dibujar */

static void vigilar(Ss *g, long k)
{
    if (k == forzar_wd) g->wd_ultimo = g->cyc - SS_CICLOS_WATCHDOG;
    u8 c = g->ram[0x104044u - SS_RAM_BASE];
    if (c > cred_max) cred_max = c;
    if (k > 600 && c < cred_min) cred_min = c;
}

/* PNG sin compresión (bloques «stored» de zlib): suficiente para mirar la imagen */
static void png_trozo(FILE *f, const char *tipo, const u8 *datos, u32 n)
{
    u8 *b = malloc((size_t)n + 4);
    u8 cab[4] = { (u8)(n >> 24), (u8)(n >> 16), (u8)(n >> 8), (u8)n };
    memcpy(b, tipo, 4);
    if (n) memcpy(b + 4, datos, n);
    uint32_t crc = ss_crc32(b, (size_t)n + 4);
    u8 pie[4] = { (u8)(crc >> 24), (u8)(crc >> 16), (u8)(crc >> 8), (u8)crc };
    fwrite(cab, 1, 4, f);
    fwrite(b, 1, (size_t)n + 4, f);
    fwrite(pie, 1, 4, f);
    free(b);
}

static int escribir_png(const char *ruta, const u8 *rgb, int w, int h)
{
    size_t fila = (size_t)w * 3 + 1, n = fila * (size_t)h;
    u8 *crudo = malloc(n);
    u8 *z = malloc(n + n / 65535 * 5 + 64);
    if (!crudo || !z) { free(crudo); free(z); return 1; }
    for (int y = 0; y < h; y++) {
        crudo[(size_t)y * fila] = 0;
        memcpy(crudo + (size_t)y * fila + 1, rgb + (size_t)y * (size_t)w * 3, (size_t)w * 3);
    }
    size_t zn = 0;
    z[zn++] = 0x78; z[zn++] = 0x01;
    for (size_t p = 0; p < n; ) {
        size_t t = n - p > 65535 ? 65535 : n - p;
        z[zn++] = (p + t == n);
        z[zn++] = (u8)t; z[zn++] = (u8)(t >> 8); z[zn++] = (u8)~t; z[zn++] = (u8)(~t >> 8);
        memcpy(z + zn, crudo + p, t);
        zn += t; p += t;
    }
    uint32_t a = 1, b = 0;
    for (size_t i = 0; i < n; i++) { a = (a + crudo[i]) % 65521u; b = (b + a) % 65521u; }
    uint32_t ad = b << 16 | a;
    z[zn++] = (u8)(ad >> 24); z[zn++] = (u8)(ad >> 16); z[zn++] = (u8)(ad >> 8); z[zn++] = (u8)ad;
    FILE *f = fopen(ruta, "wb");
    if (!f) { free(crudo); free(z); return 1; }
    static const u8 firma[8] = { 0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A };
    u8 ihdr[13] = { (u8)(w >> 24), (u8)(w >> 16), (u8)(w >> 8), (u8)w, (u8)(h >> 24), (u8)(h >> 16), (u8)(h >> 8), (u8)h, 8, 2, 0, 0, 0 };
    fwrite(firma, 1, 8, f);
    png_trozo(f, "IHDR", ihdr, 13);
    png_trozo(f, "IDAT", z, (u32)zn);
    png_trozo(f, "IEND", NULL, 0);
    fclose(f);
    free(crudo); free(z);
    return 0;
}

static SsVideo *vid;

static int activar_video(Ss *g, const char *carpeta)
{
    if (!png_dir) return 0;
    char err[256];
    vid = ss_video_nuevo();
    if (!vid || ss_video_cargar(vid, carpeta, err, sizeof err)) {
        fprintf(stderr, "FALLA: %s\n", vid ? err : "sin memoria");
        return 1;
    }
    g->video = vid;
    return 0;
}

static void wav_u32(u8 *p, u32 v) { p[0] = (u8)v; p[1] = (u8)(v >> 8); p[2] = (u8)(v >> 16); p[3] = (u8)(v >> 24); }

/* Cabecera WAV de 44 bytes para `muestras` muestras estéreo de 16 bits a SS_AUD_FRECUENCIA Hz */
static void wav_cabecera(u8 h[44], u32 muestras)
{
    memcpy(h, "RIFF\0\0\0\0WAVEfmt \x10\0\0\0\x01\0\x02\0", 24);
    wav_u32(h + 4, 36u + muestras * 4u);
    wav_u32(h + 24, SS_AUD_FRECUENCIA);
    wav_u32(h + 28, SS_AUD_FRECUENCIA * 4u);
    h[32] = 4; h[33] = 0; h[34] = 16; h[35] = 0;
    memcpy(h + 36, "data", 4);
    wav_u32(h + 40, muestras * 4u);
}

static int wav_abrir(void)
{
    if (!wav_ruta) return 0;
    wav_f = fopen(wav_ruta, "wb");
    if (!wav_f) { fprintf(stderr, "no se pudo crear %s\n", wav_ruta); return 1; }
    u8 h[44];
    wav_cabecera(h, 0);
    fwrite(h, 1, sizeof h, wav_f);
    return 0;
}

/* Pasa al archivo el audio que generó el último cuadro */
static void wav_cuadro(Ss *g)
{
    if (!wav_f) return;
    int16_t buf[2 * 1024];
    size_t n;
    while ((n = ss_audio_leer(g, buf, 1024)) > 0) {
        u8 b[4 * 1024];
        for (size_t i = 0; i < 2 * n; i++) { b[2 * i] = (u8)(buf[i] & 0xff); b[2 * i + 1] = (u8)((buf[i] >> 8) & 0xff); }
        fwrite(b, 4, n, wav_f);
        wav_muestras += (u32)n;
    }
}

static void wav_cerrar(void)
{
    if (!wav_f) return;
    u8 h[44];
    wav_cabecera(h, wav_muestras);
    fseek(wav_f, 0, SEEK_SET);
    fwrite(h, 1, sizeof h, wav_f);
    fclose(wav_f);
    printf("audio: %u muestras (%.2f s) en %s\n", wav_muestras, (double)wav_muestras / SS_AUD_FRECUENCIA, wav_ruta);
}

/* Guarda un PNG cada png_cada cuadros (el cuadro k ya corrió) */
static void foto(Ss *g, long k)
{
    (void)g;
    if (!png_dir || !vid || (k + 1) % png_cada) return;
    static u8 rgb[SS_ANCHO * SS_ALTO * 3];
    if (!ss_video_dibujar(vid, rgb, &no_impl)) return;
    char ruta[1024];
    snprintf(ruta, sizeof ruta, "%s/cuadro_%05ld.png", png_dir, k + 1);
    if (escribir_png(ruta, rgb, SS_ANCHO, SS_ALTO)) fprintf(stderr, "no se pudo escribir %s\n", ruta);
    unsigned sombra, resalte, atenuado;
    ss_video_estadistica(vid, &sombra, &resalte, &atenuado);
    printf("cuadro %ld: píxeles en sombra %u, en resalte %u, con atenuado %u\n", k + 1, sombra, resalte, atenuado);
}

/* Combinaciones forzadas (--variantes); la misma tabla está en mame/variantes.lua */
static void forzar_variante(Ss *g, long cuadro)
{
    if (!variantes || !g->video) return;
    long i = (cuadro - 1500) / 10;
    if (cuadro < 1500 || i >= 36) { ss_video_forzar(g->video, 0, 0, 0, 0, 0); return; }
    static const int en[3] = { 0x3E, 0x2E, 0x3D }, dv[3] = { 0, 3, 7 }, dc[2] = { 0x00, 0x10 };
    ss_video_forzar(g->video, 1, dv[(i / 3) % 3], dc[(i / 9) % 2], en[i % 3], (int)((i / 18) % 2));
}

static void entrada(Ss *g, long cuadro, unsigned seed)
{
    forzar_variante(g, cuadro);
    /* Una moneda por jugador (monedas 1-4: bits 0-3); en un set de 2 jugadores las monedas 3 y 4 no hacen nada */
    ss_pulsar_monedas(g, (u8)((1u << n_jug) - 1u), cuadro % 500 >= 100 && cuadro % 500 < 103);
    if (modo_juego && cuadro >= 810) {
        for (int j = 1; j < n_jug; j++) {
            ss_pulsar(g, j, 0x3F, 0);
            ss_pulsar(g, j, (u8)(0x01 | (cuadro % 6 < 3 ? 0x10 : 0) | (cuadro % 50 < 5 ? 0x20 : 0)), 1);
        }
        /* Misma regla en mame/captura.lua (MAME_JUEGO=1): derecha fija, disparo 3 de cada 6, salto 5 de cada 50 y, cada
         * 400 cuadros, arriba y abajo 20 cuadros */
        int arriba = (cuadro / 100) % 4 == 1 && cuadro % 100 < 20, abajo = (cuadro / 100) % 4 == 3 && cuadro % 100 < 20;
        ss_pulsar(g, 0, 0x3F, 0);
        if (modo_juego == 3) {
            /* Al azar (LCG fijo): cada 12 cuadros cambia la dirección; dispara mucho y salta a ratos */
            u32 r = (u32)(cuadro / 12) * 2654435761u + seed;
            r ^= r >> 15; r *= 2246822519u; r ^= r >> 13;
            u8 m = (u8)(1u << (r & 3));            /* 0 arriba... las cuatro direcciones, sin más lógica */
            if (r & 0x100) m |= (u8)(1u << ((r >> 4) & 3));
            if (cuadro % 6 < 3) m |= 0x10;
            if ((r >> 9) & 1 && cuadro % 24 < 10) m |= 0x20;
            ss_pulsar(g, 0, 0x3F, 0);
            ss_pulsar(g, 0, m, 1);
            return;
        }
        if (modo_juego == 2) {
            /* Más hábil: avanza, dispara y salta con el salto sostenido; arriba y abajo en tandas más largas para rodear obstáculos */
            int fase = (int)(cuadro / 60) % 8;
            u8 m = 0x02;
            if (cuadro % 6 < 3) m |= 0x10;
            if (cuadro % 60 < 25) m |= 0x20;
            if (fase == 2 || fase == 3) m |= 0x04;
            if (fase == 6) m |= 0x08;
            ss_pulsar(g, 0, 0x3F, 0);
            ss_pulsar(g, 0, m, 1);
            return;
        }
        ss_pulsar(g, 0, (u8)(0x02 | (cuadro % 6 < 3 ? 0x10 : 0) | (cuadro % 50 < 5 ? 0x20 : 0) | (arriba ? 0x04 : 0) | (abajo ? 0x08 : 0)), 1);
        return;
    }
    /* Misma regla que los scripts de mame/ (captura, volcado, volcado_cuadros y variantes): solo los seis bits que
     * tiene el puerto P1 de MAME (cuatro direcciones y dos botones; sin los bits 6 y 7) y todo suelto al empezar cada
     * cuadro. Si no, la RAM de entradas del juego se separa de la de MAME: el bit 6 u 7 llena un historial que MAME nunca
     * ve, y un botón que cambia de máscara (el Start del cuadro 800) se queda pulsado hasta que la máscara vuelve a ser la
     * suya. */
    u8 mascara = (u8)((1u << (((cuadro / 40) * 7u + seed) % 8u)) & 0x3Fu);
    /* Los bits 4 y 5 de P1 gastan el crédito y arrancan la partida (medido en startprobe: RAM 0x104044 de 1 a 0) */
    if (cuadro >= 800 && cuadro < 810) mascara = 0x10;
    ss_pulsar(g, 0, 0xFF, 0);
    ss_pulsar(g, 0, mascara, cuadro % 40 < 8 || (cuadro >= 800 && cuadro < 810));
    for (int j = 1; j < n_jug; j++) ss_pulsar(g, j, 0x80, cuadro >= 800 && cuadro < 810);
}

static int cargar(Ss *g, const char *carpeta)
{
    char err[256];
    u8 eeprom[128];
    /* El set elegido con --set; la EEPROM es la de fábrica de MAME para ese set (el .nv) */
    if (ss_cargar_set(g, carpeta, set_nombre, eeprom, err, sizeof err) != 0) {
        fprintf(stderr, "FALLA: %s\n", err);
        return 1;
    }
    ss_encender(g, eeprom);
    return 0;
}

/* Lo que tiene que ser igual en las dos corridas, cuadro a cuadro. NULL si lo es; si no, qué difiere */
static const char *comparar(const Ss *a, const Ss *b)
{
    if (a->cyc != b->cyc) return "ciclos";
    if (memcmp(a->cpu.d, b->cpu.d, sizeof a->cpu.d) || memcmp(a->cpu.a, b->cpu.a, sizeof a->cpu.a)) return "registros";
    if (a->cpu.pc != b->cpu.pc || m68k_get_sr(&a->cpu) != m68k_get_sr(&b->cpu)) return "PC o SR";
    if (memcmp(a->ram, b->ram, sizeof a->ram)) return "RAM principal";
    if (memcmp(a->pal, b->pal, sizeof a->pal)) return "paleta";
    if (memcmp(a->spr, b->spr, sizeof a->spr)) return "sprites";
    if (memcmp(a->k52109, b->k52109, sizeof a->k52109)) return "K052109";
    if (memcmp(a->ram1c, b->ram1c, sizeof a->ram1c)) return "E/S 0x1C0500";
    if (a->est_irq != b->est_irq || a->est_wd_reset != b->est_wd_reset) return "IRQ o watchdog";
    if (memcmp(a->zram, b->zram, sizeof a->zram) || a->z80.pc != b->z80.pc) return "RAM o PC del Z80";
    if (memcmp(&a->opm, &b->opm, sizeof a->opm) || memcmp(&a->k260, &b->k260, sizeof a->k260)) return "YM2151 o K053260";
    if (a->aud_n != b->aud_n || memcmp(a->aud_anillo, b->aud_anillo, sizeof a->aud_anillo)) return "audio";
    return NULL;
}

static void uso(FILE *f)
{
    fputs("uso: ssrun <carpeta del set ssriders> [--frames N] [--seed S] [--trace archivo] [--recomp] [--diff] [--png carpeta] [--wav archivo] [--set nombre] [--jugadores N] [--dump-frames archivo [--dump-samples N]]\n", f);
}

int main(int argc, char **argv)
{
    const char *carpeta = NULL, *traza = NULL;
    long frames = 1800;
    unsigned seed = 1;
    int recomp = 0, diff = 0;
    for (int i = 1; i < argc; i++) {
        const char *a = argv[i];
        if (!strcmp(a, "--recomp")) { recomp = 1; continue; }
        if (!strcmp(a, "--diff")) { diff = 1; continue; }
        if (i + 1 < argc && !strcmp(a, "--frames")) { frames = strtol(argv[++i], NULL, 10); continue; }
        if (i + 1 < argc && !strcmp(a, "--forzar-wd")) { forzar_wd = strtol(argv[++i], NULL, 10); continue; }
        if (!strcmp(a, "--juego")) { modo_juego = 1; continue; }
        if (!strcmp(a, "--juego2")) { modo_juego = 2; continue; }
        if (!strcmp(a, "--juego3")) { modo_juego = 3; continue; }
        if (!strcmp(a, "--variantes")) { variantes = 1; continue; }
        if (i + 1 < argc && !strcmp(a, "--png")) { png_dir = argv[++i]; continue; }
        if (i + 1 < argc && !strcmp(a, "--jugadores")) { n_jug = atoi(argv[++i]); if (n_jug < 1 || n_jug > 4) n_jug = 1; continue; }
        if (i + 1 < argc && !strcmp(a, "--set")) { set_nombre = argv[++i]; continue; }
        if (i + 1 < argc && !strcmp(a, "--wav")) { wav_ruta = argv[++i]; continue; }
        if (i + 1 < argc && !strcmp(a, "--dump-frames")) { dump_ruta = argv[++i]; continue; }
        if (i + 1 < argc && !strcmp(a, "--dump-samples")) { dump_cuadros = strtol(argv[++i], NULL, 10); continue; }
        if (i + 1 < argc && !strcmp(a, "--cada")) { png_cada = strtol(argv[++i], NULL, 10); continue; }
        if (i + 1 < argc && !strcmp(a, "--seed")) { seed = (unsigned)strtoul(argv[++i], NULL, 10); continue; }
        if (i + 1 < argc && !strcmp(a, "--trace")) { traza = argv[++i]; continue; }
        if (a[0] == '-') { fprintf(stderr, "opción desconocida: %s\n", a); uso(stderr); return 2; }
        if (carpeta) { fprintf(stderr, "argumento de más: %s\n", a); return 2; }
        carpeta = a;
    }
    if (!carpeta) { uso(stderr); return 2; }
    if ((recomp || diff) && strcmp(set_nombre, SS_SET_RECOMP)) {
        fprintf(stderr, "el código recompilado es del set %s: con %s solo corre el intérprete\n", SS_SET_RECOMP, set_nombre);
        return 2;
    }

    if (diff) {
        if (cargar(&interprete, carpeta) || cargar(&recompilado, carpeta)) return 1;
        metrica_reiniciar(&recompilado);
        for (long k = 0; k < frames; k++) {
            entrada(&interprete, k, seed);
            vigilar(&interprete, k);
            entrada(&recompilado, k, seed);
            vigilar(&recompilado, k);
            ss_cuadro(&interprete);
            ss_cuadro_nativo(&recompilado);
            const char *d = comparar(&interprete, &recompilado);
            if (d) {
                printf("DIFERENCIA en el cuadro %ld: %s (intérprete PC=%08lX, recompilado PC=%08lX)\n", k, d,
                       (unsigned long)interprete.cpu.pc, (unsigned long)recompilado.cpu.pc);
                return 1;
            }
        }
        printf("reinicios del watchdog: %u; ", (unsigned)recompilado.est_wd_reset);
        printf("sin diferencias en %ld cuadros: registros, RAM, paleta, sprites, chips y ciclos iguales\n", frames);
    }

    if (!diff && !recomp) {
        /* Intérprete: con traza si se pidió */
        if (cargar(&interprete, carpeta) || activar_video(&interprete, carpeta) || wav_abrir()) return 1;
        if (dump_ruta && ss_oraculo_abrir(&interprete, dump_ruta, set_nombre, (uint64_t)dump_cuadros)) { fprintf(stderr, "no se pudo crear %s\n", dump_ruta); return 1; }
        u32 *t = NULL;
        if (traza) {
            t = calloc(SS_ROM_SIZE / 2, sizeof *t);
            if (!t) { fprintf(stderr, "sin memoria\n"); return 1; }
            interprete.trace = t;
        }
        for (long k = 0; k < frames; k++) {
            entrada(&interprete, k, seed);
            vigilar(&interprete, k);
            ss_cuadro(&interprete);
            foto(&interprete, k);
            wav_cuadro(&interprete);
            if (ss_oraculo_hecho()) break;      /* ya están los cuadros pedidos con --dump-samples */
        }
        wav_cerrar();
        ss_oraculo_cerrar();
        printf("%ld cuadros con el intérprete, %llu ciclos del 68000\n", frames, (unsigned long long)interprete.cyc);
        printf("créditos: máximo %u, mínimo tras el cuadro 600 %u; reinicios del watchdog: %u; PC final %06lX\n", cred_max, cred_min,
               (unsigned)interprete.est_wd_reset, (unsigned long)interprete.cpu.pc);
        if (traza) {
            FILE *f = fopen(traza, "w");
            if (!f) { fprintf(stderr, "no se pudo crear %s\n", traza); return 1; }
            size_t n = 0;
            for (size_t i = 0; i < SS_ROM_SIZE / 2; i++)
                if (t[i] & 0x80000000u) {
                    u32 pc = t[i] & 0x7FFFFFFFu;
                    fprintf(f, "%02X:%06X\n", (unsigned)(pc >> 19), (unsigned)pc);
                    n++;
                }
            fclose(f);
            printf("traza: %zu instrucciones de la ROM en %s\n", n, traza);
            free(t);
        }
        return 0;
    }

    if (recomp) {
        if (cargar(&recompilado, carpeta) || activar_video(&recompilado, carpeta) || wav_abrir()) return 1;
        if (dump_ruta && ss_oraculo_abrir(&recompilado, dump_ruta, set_nombre, (uint64_t)dump_cuadros)) { fprintf(stderr, "no se pudo crear %s\n", dump_ruta); return 1; }
        metrica_reiniciar(&recompilado);
        for (long k = 0; k < frames; k++) {
            entrada(&recompilado, k, seed);
            vigilar(&recompilado, k);
            ss_cuadro_nativo(&recompilado);
            foto(&recompilado, k);
            wav_cuadro(&recompilado);
            if (ss_oraculo_hecho()) break;      /* ya están los cuadros pedidos con --dump-samples */
        }
        wav_cerrar();
        ss_oraculo_cerrar();
        printf("%ld cuadros con el código recompilado, %llu ciclos del 68000\n", frames,
               (unsigned long long)recompilado.cyc);
        printf("créditos: máximo %u, mínimo tras el cuadro 600 %u; reinicios del watchdog: %u\n", cred_max, cred_min, (unsigned)recompilado.est_wd_reset);
        metrica_imprimir(&metrica, recompilado.cyc);
        metrica_imprimir_motivos(&metrica);
        /* Criterio de F3 (docs/PLAN.md): ninguna instrucción del 68000 fuera del código generado */
        int ok = metrica.ins_int == 0;
        printf("criterio de F3 (0 instrucciones interpretadas fuera del código generado): %s (%llu interpretadas)\n",
               ok ? "OK" : "PENDIENTE", metrica.ins_int);
        if (metrica.motivo[MOTIVO_FALTA])
            printf("primer código que falta: $%06lX\n", metrica.falta_pc);
        return ok ? 0 : 1;
    }
    return 0;
}
