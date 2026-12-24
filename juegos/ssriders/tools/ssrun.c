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

#include "kt2_diag.h"
#include "kt2_io.h"
#include "kt2_load.h"
#include "kt2_oraculo.h"
#include "kt2_placa.h"
#include "kt2_recomp.h"

#ifndef KT2_SET_RECOMP
#define KT2_SET_RECOMP "ssriders"    /* el set del que se generó el código recompilado */
#endif

static Kt2 interprete, recompilado;  /* ~1 MB cada uno: static para no llenar la pila */
static long forzar_wd = -1;          /* cuadro en que caduca el watchdog (prueba del reinicio) */
static unsigned cred_max, cred_min = 255;
static int n_jug = 1;               /* --jugadores N (1-4): N monedas y N jugadores que arrancan y juegan con --juego */
static const char *set_nombre = KT2_SET_RECOMP; /* --set: uno de los 13 sets de MAME */
static const char *png_dir;          /* --png: carpeta donde guardar imágenes */
static long png_cada = 300;          /* --cada: un PNG cada tantos cuadros */
static int modo_juego;               /* --juego: tras arrancar la partida, el jugador 1 avanza, dispara y salta */
static const char *dump_ruta;        /* --dump-frames: volcado por cuadro del oráculo (formato v1, como mame/volcado_cuadros.lua) */
static long dump_cuadros;            /* --dump-samples: se corta tras N entradas a la IRQ (0 = sin límite) */
static const char *wav_ruta;         /* --wav: archivo donde guardar el audio (estéreo de 16 bits a 55930 Hz) */
static int variantes;                /* --variantes: del cuadro 1500, 36 combinaciones de atenuado y sombra de 10 cuadros cada una */
static unsigned no_impl;             /* usos de funciones de vídeo sin dibujar */

static void vigilar(Kt2 *g, long k)
{
    if (k == forzar_wd) g->wd_ultimo = g->cyc - KT2_CICLOS_WATCHDOG;
    u8 c = g->ram[0x104044u - KT2_RAM_BASE];
    if (c > cred_max) cred_max = c;
    if (k > 600 && c < cred_min) cred_min = c;
}

static Kt2Video *vid;

static int activar_video(Kt2 *g, const char *carpeta)
{
    if (!png_dir) return 0;
    char err[256];
    vid = kt2_video_nuevo();
    if (!vid || kt2_video_cargar(vid, carpeta, set_nombre, err, sizeof err)) {
        fprintf(stderr, "FALLA: %s\n", vid ? err : "sin memoria");
        return 1;
    }
    g->video = vid;
    return 0;
}

static void entrada(Kt2 *g, long cuadro, unsigned seed)
{
    if (variantes) kt2_variante(g->video, cuadro);
    /* Una moneda por jugador (monedas 1-4: bits 0-3); en un set de 2 jugadores las monedas 3 y 4 no hacen nada */
    kt2_pulsar_monedas(g, (u8)((1u << n_jug) - 1u), cuadro % 500 >= 100 && cuadro % 500 < 103);
    if (modo_juego && cuadro >= 810) {
        for (int j = 1; j < n_jug; j++) {
            kt2_pulsar(g, j, 0x3F, 0);
            kt2_pulsar(g, j, (u8)(0x01 | (cuadro % 6 < 3 ? 0x10 : 0) | (cuadro % 50 < 5 ? 0x20 : 0)), 1);
        }
        /* Misma regla en mame/captura.lua (MAME_JUEGO=1): derecha fija, disparo 3 de cada 6, salto 5 de cada 50 y, cada
         * 400 cuadros, arriba y abajo 20 cuadros */
        int arriba = (cuadro / 100) % 4 == 1 && cuadro % 100 < 20, abajo = (cuadro / 100) % 4 == 3 && cuadro % 100 < 20;
        kt2_pulsar(g, 0, 0x3F, 0);
        if (modo_juego == 3) {
            /* Al azar (LCG fijo): cada 12 cuadros cambia la dirección; dispara mucho y salta a ratos */
            u32 r = (u32)(cuadro / 12) * 2654435761u + seed;
            r ^= r >> 15; r *= 2246822519u; r ^= r >> 13;
            u8 m = (u8)(1u << (r & 3));            /* 0 arriba... las cuatro direcciones, sin más lógica */
            if (r & 0x100) m |= (u8)(1u << ((r >> 4) & 3));
            if (cuadro % 6 < 3) m |= 0x10;
            if ((r >> 9) & 1 && cuadro % 24 < 10) m |= 0x20;
            kt2_pulsar(g, 0, 0x3F, 0);
            kt2_pulsar(g, 0, m, 1);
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
            kt2_pulsar(g, 0, 0x3F, 0);
            kt2_pulsar(g, 0, m, 1);
            return;
        }
        kt2_pulsar(g, 0, (u8)(0x02 | (cuadro % 6 < 3 ? 0x10 : 0) | (cuadro % 50 < 5 ? 0x20 : 0) | (arriba ? 0x04 : 0) | (abajo ? 0x08 : 0)), 1);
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
    kt2_pulsar(g, 0, 0xFF, 0);
    kt2_pulsar(g, 0, mascara, cuadro % 40 < 8 || (cuadro >= 800 && cuadro < 810));
    for (int j = 1; j < n_jug; j++) kt2_pulsar(g, j, 0x80, cuadro >= 800 && cuadro < 810);
}

static int cargar(Kt2 *g, const char *carpeta)
{
    char err[256];
    u8 eeprom[128];
    /* El set elegido con --set; la EEPROM es la de fábrica de MAME para ese set (el .nv) */
    if (kt2_cargar_set(g, carpeta, set_nombre, eeprom, err, sizeof err) != 0) {
        fprintf(stderr, "FALLA: %s\n", err);
        return 1;
    }
    kt2_encender(g, eeprom);
    return 0;
}

/* Lo de la comparación que solo tiene Sunset: la protección y la E/S que anota para sscheck (sin los PC, que el código
 * recompilado no lleva instrucción a instrucción) */
const char *kt2_comparar_juego(const Kt2 *a, const Kt2 *b)
{
    if (a->irq_reg_val != b->irq_reg_val || a->est_prot_lecturas != b->est_prot_lecturas ||
        a->est_prot_desconocida != b->est_prot_desconocida || a->prot_cmd != b->prot_cmd ||
        a->est_prot_prio != b->est_prot_prio) return "estadística de la placa o de la protección";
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
    if ((recomp || diff) && strcmp(set_nombre, KT2_SET_RECOMP)) {
        fprintf(stderr, "el código recompilado es del set %s: con %s solo corre el intérprete\n", KT2_SET_RECOMP, set_nombre);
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
            kt2_cuadro(&interprete);
            kt2_cuadro_nativo(&recompilado);
            const char *d = kt2_comparar(&interprete, &recompilado);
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
        if (cargar(&interprete, carpeta) || activar_video(&interprete, carpeta) || kt2_wav_abrir(wav_ruta)) return 1;
        if (dump_ruta && kt2_oraculo_abrir(&interprete, dump_ruta, set_nombre, (uint64_t)dump_cuadros)) { fprintf(stderr, "no se pudo crear %s\n", dump_ruta); return 1; }
        u32 *t = NULL;
        if (traza) {
            t = calloc(KT2_ROM_TAM / 2, sizeof *t);
            if (!t) { fprintf(stderr, "sin memoria\n"); return 1; }
            interprete.trace = t;
        }
        for (long k = 0; k < frames; k++) {
            entrada(&interprete, k, seed);
            vigilar(&interprete, k);
            kt2_cuadro(&interprete);
            kt2_foto(vid, png_dir, png_cada, k, &no_impl);
            kt2_wav_cuadro(&interprete);
            if (kt2_oraculo_hecho()) break;      /* ya están los cuadros pedidos con --dump-samples */
        }
        kt2_wav_cerrar();
        kt2_oraculo_cerrar();
        printf("%ld cuadros con el intérprete, %llu ciclos del 68000\n", frames, (unsigned long long)interprete.cyc);
        printf("créditos: máximo %u, mínimo tras el cuadro 600 %u; reinicios del watchdog: %u; PC final %06lX\n", cred_max, cred_min,
               (unsigned)interprete.est_wd_reset, (unsigned long)interprete.cpu.pc);
        if (traza) {
            if (kt2_escribir_traza(traza, t)) return 1;
            free(t);
        }
        return 0;
    }

    if (recomp) {
        if (cargar(&recompilado, carpeta) || activar_video(&recompilado, carpeta) || kt2_wav_abrir(wav_ruta)) return 1;
        if (dump_ruta && kt2_oraculo_abrir(&recompilado, dump_ruta, set_nombre, (uint64_t)dump_cuadros)) { fprintf(stderr, "no se pudo crear %s\n", dump_ruta); return 1; }
        metrica_reiniciar(&recompilado);
        for (long k = 0; k < frames; k++) {
            entrada(&recompilado, k, seed);
            vigilar(&recompilado, k);
            kt2_cuadro_nativo(&recompilado);
            kt2_foto(vid, png_dir, png_cada, k, &no_impl);
            kt2_wav_cuadro(&recompilado);
            if (kt2_oraculo_hecho()) break;      /* ya están los cuadros pedidos con --dump-samples */
        }
        kt2_wav_cerrar();
        kt2_oraculo_cerrar();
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
