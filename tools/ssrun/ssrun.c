/*
 * ssrun: corre un set ssriders con una entrada de prueba, con el intérprete o con el código recompilado (ssrecomp).
 *
 *   ssrun <carpeta del set> [--frames N] [--seed S] [--trace archivo] [--recomp] [--diff]
 *
 *   --trace archivo  corre con el intérprete y escribe la traza (BB:DDDDDD por instrucción) para ssrecomp --trace.
 *   --recomp         corre con el código generado y da la métrica y el criterio de F3.
 *   --diff           corre el intérprete y el código generado lado a lado y compara cada cuadro: registros, RAM,
 *                    paleta, sprites y chips. Para en la primera diferencia.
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
#include "ss_placa.h"
#include "ss_recomp.h"
#include "metrica.h"

static Ss interprete, recompilado;   /* ~1 MB cada uno: static para no llenar la pila */
static long forzar_wd = -1;          /* cuadro en que caduca el watchdog (prueba del reinicio) */
static unsigned cred_max, cred_min = 255;

static void vigilar(Ss *g, long k)
{
    if (k == forzar_wd) g->wd_ultimo = g->cyc - SS_CICLOS_WATCHDOG;
    u8 c = g->ram[0x104044u - SS_RAM_BASE];
    if (c > cred_max) cred_max = c;
    if (k > 600 && c < cred_min) cred_min = c;
}

static void entrada(Ss *g, long cuadro, unsigned seed)
{
    ss_pulsar_monedas(g, 0x01, cuadro % 500 >= 100 && cuadro % 500 < 103);
    u8 mascara = (u8)(1u << (((cuadro / 40) * 7u + seed) % 8u));
    /* Los bits 4 y 5 de P1 gastan el crédito y arrancan la partida (medido en startprobe: RAM 0x104044 de 1 a 0) */
    if (cuadro >= 500 && cuadro < 510) mascara = 0x10;
    ss_pulsar(g, 0, mascara, cuadro % 40 < 8 || (cuadro >= 500 && cuadro < 510));
}

static int cargar(Ss *g, const char *carpeta)
{
    char err[256];
    u8 eeprom[128];
    if (ss_cargar_programa(g, carpeta, err, sizeof err) != 0 || ss_cargar_sonido(g, carpeta, err, sizeof err) != 0) {
        fprintf(stderr, "FALLA: %s\n", err);
        return 1;
    }
    if (ss_eeprom_de_fabrica(g, eeprom) != 0) {
        fprintf(stderr, "FALLA: la ROM no tiene la imagen de fábrica de la EEPROM\n");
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
    return NULL;
}

static void uso(FILE *f)
{
    fputs("uso: ssrun <carpeta del set ssriders> [--frames N] [--seed S] [--trace archivo] [--recomp] [--diff]\n", f);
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
        if (i + 1 < argc && !strcmp(a, "--seed")) { seed = (unsigned)strtoul(argv[++i], NULL, 10); continue; }
        if (i + 1 < argc && !strcmp(a, "--trace")) { traza = argv[++i]; continue; }
        if (a[0] == '-') { fprintf(stderr, "opción desconocida: %s\n", a); uso(stderr); return 2; }
        if (carpeta) { fprintf(stderr, "argumento de más: %s\n", a); return 2; }
        carpeta = a;
    }
    if (!carpeta) { uso(stderr); return 2; }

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
        if (cargar(&interprete, carpeta)) return 1;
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
        }
        printf("%ld cuadros con el intérprete, %llu ciclos del 68000\n", frames, (unsigned long long)interprete.cyc);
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
        if (cargar(&recompilado, carpeta)) return 1;
        metrica_reiniciar(&recompilado);
        for (long k = 0; k < frames; k++) {
            entrada(&recompilado, k, seed);
            vigilar(&recompilado, k);
            ss_cuadro_nativo(&recompilado);
        }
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
