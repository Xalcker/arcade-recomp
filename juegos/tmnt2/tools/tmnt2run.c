/*
 * tmnt2run: corre TMNT2 con el intérprete (G2), con el código recompilado (G3) o con los dos a la vez, y escribe el volcado por cuadro
 * del oráculo. Mismo papel que ssrun en Sunset Riders.
 *
 *   tmnt2run CARPETA [--set NOMBRE] [--mode interp|recomp|validate] [--frames N] [--seed S] [--trace ARCHIVO]
 *                    [--dump-frames ARCHIVO] [--dump-samples N] [--nvram ARCHIVO] [--sin-entrada]
 *                    [--binarios CARPETA] [--medir-watchdog ARCHIVO] [--medir-irq ARCHIVO]
 *
 * CARPETA es la del set padre (tmnt2); los clones, en CARPETA/<clon>/. La EEPROM de fábrica es el .nv del set (o la que se pase
 * con --nvram). La entrada de prueba es la de la ficha (la misma de mame/volcado_cuadros.lua): una moneda en los fotogramas
 * 100-102 de cada 500, y P1 con un botón o dirección distinto cada 40 fotogramas (el botón 1 fijo en los fotogramas 800-809).
 * --seed S cambia la secuencia de botones de P1 (la de la ficha, la que se compara con MAME, es la semilla 1, la de por defecto);
 * --juego la cambia por una entrada al azar a partir del fotograma 810.
 *
 *   --mode interp     el intérprete del 68000 (por defecto); con --trace ARCHIVO escribe la traza de código (BB:DDDDDD por
 *                     instrucción de ROM ejecutada) para tmnt2recomp --trace
 *   --mode recomp     el código generado por tmnt2recomp; da la métrica y el criterio de G3 (0 instrucciones interpretadas).
 *                     Solo está en un tmnt2run compilado con -DTMNT2_CON_RECOMP y con el código generado de ese set
 *   --mode validate   los dos a la vez, cuadro a cuadro: se detiene en la primera diferencia (registros, memorias, chips, ciclos)
 *
 * --forzar-wd K hace que el watchdog caduque en el cuadro K (en las dos máquinas con validate): la prueba del reinicio, que en una
 * corrida normal no pasa. --dump-frames escribe el volcado (formato v1, docs/ORACULO.md; con --mode interp o recomp) y --dump-samples N lo corta tras N
 * entradas a la IRQ. --binarios CARPETA escribe además la RAM entera de cada muestra (el MAME_BINARIOS=1 de volcado_cuadros.lua),
 * para ver qué bytes se separan de MAME. --medir-watchdog ARCHIVO anota el ciclo y el PC de cada toque al watchdog, para medir los
 * ciclos contra MAME (G2.2); --medir-irq ARCHIVO, el ciclo en que el 68000 empieza a atender cada IRQ de nivel 4.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "tmnt2_io.h"
#include "tmnt2_load.h"
#include "tmnt2_oraculo.h"
#include "tmnt2_placa.h"
#ifdef TMNT2_CON_RECOMP
#include "tmnt2_recomp.h"
#endif

enum { MODO_INTERP, MODO_RECOMP, MODO_VALIDATE };

static Tmnt2 g;         /* 3 MB: no cabe en la pila */
#ifdef TMNT2_CON_RECOMP
static Tmnt2 g2;        /* el código recompilado, con --mode validate (g es el intérprete) */
#endif

/* --medir-watchdog: una línea «n ciclo pc» por cada toque al watchdog (la medida de G2.2; mame/medir_watchdog.lua escribe lo mismo) */
static FILE *medida;
static long toques;
static void gancho_watchdog(Tmnt2 *p)
{
    if (medida) fprintf(medida, "%ld %llu %06X\n", ++toques, (unsigned long long)p->cyc, (unsigned)(p->cpu.pc & 0xFFFFFFu));
}

/* --medir-irq: una línea «n ciclo pc» por cada entrada a la IRQ (ciclo al empezar la entrada y PC de la instrucción que no corrió) */
static FILE *medida_irq;
static long entradas;
static void gancho_irq(Tmnt2 *p, int level)
{
    if (medida_irq && level == 4) fprintf(medida_irq, "%ld %llu %06X\n", ++entradas, (unsigned long long)p->cyc, (unsigned)(p->cpu.pc & 0xFFFFFFu));
}

static int uso(void)
{
    fprintf(stderr, "uso: tmnt2run CARPETA [--set NOMBRE] [--mode interp|recomp|validate] [--frames N] [--seed S] [--juego] "
                    "[--forzar-wd K] [--trace ARCHIVO] [--dump-frames ARCHIVO] [--dump-samples N] [--nvram ARCHIVO] [--sin-entrada]\n");
    return 2;
}

/* La entrada que ve el fotograma k (la regla de mame/volcado_cuadros.lua: solo los seis bits que tiene el puerto P1 de MAME, y
 * todo suelto al empezar cada fotograma). La semilla 1 es la de la ficha */
static void entrada(Tmnt2 *p, long k, unsigned seed, int juego)
{
    tmnt2_pulsar_monedas(p, 0x01, k % 500 >= 100 && k % 500 < 103);
    if (juego) {
        /* --juego: el botón 1 de P1 en los fotogramas 800-809 (este arcade no tiene Start: MAME solo da direcciones y dos
         * botones en P1) y, después, direcciones y botones al azar (un generador fijo por semilla, que cambia cada 12
         * fotogramas). No es la de MAME: sirve para que el código recompilado vea más entradas que la regla de la ficha */
        tmnt2_pulsar(p, 0, 0xFF, 0);
        if (k >= 800 && k < 810) tmnt2_pulsar(p, 0, 0x10, 1);
        else if (k >= 810) {
            u32 r = (u32)(k / 12) * 2654435761u + seed;
            r ^= r >> 15; r *= 2246822519u; r ^= r >> 13;
            u8 m = (u8)(1u << (r & 3));
            if (r & 0x100) m |= (u8)(1u << ((r >> 4) & 3));
            if (k % 6 < 3) m |= 0x10;
            if ((r >> 9) & 1 && k % 24 < 10) m |= 0x20;
            tmnt2_pulsar(p, 0, m, 1);
        }
        return;
    }
    unsigned mascara = (1u << (((unsigned)(k / 40) * 7u + seed) % 8u)) & 0x3Fu;
    int pulsado = (k % 40 < 8);
    if (k >= 800 && k < 810) { mascara = 0x10; pulsado = 1; }
    tmnt2_pulsar(p, 0, 0xFF, 0);
    tmnt2_pulsar(p, 0, (u8)mascara, pulsado);
}

#ifdef TMNT2_CON_RECOMP
/* Lo que tiene que ser igual en las dos corridas, cuadro a cuadro. NULL si lo es; si no, qué difiere */
static const char *comparar(const Tmnt2 *a, const Tmnt2 *b)
{
    if (a->cyc != b->cyc) return "ciclos";
    if (memcmp(a->cpu.d, b->cpu.d, sizeof a->cpu.d) || memcmp(a->cpu.a, b->cpu.a, sizeof a->cpu.a) || a->cpu.osp != b->cpu.osp) return "registros";
    if (a->cpu.pc != b->cpu.pc || m68k_get_sr(&a->cpu) != m68k_get_sr(&b->cpu)) return "PC o SR";
    if (a->cpu.ipl != b->cpu.ipl || a->cpu.stopped != b->cpu.stopped || a->cpu.halted != b->cpu.halted) return "IRQ pendiente o CPU detenido";
    if (memcmp(a->ram, b->ram, sizeof a->ram)) return "RAM principal";
    if (memcmp(a->pal, b->pal, sizeof a->pal)) return "paleta";
    if (memcmp(a->spr, b->spr, sizeof a->spr)) return "sprites";
    if (memcmp(a->k52109, b->k52109, sizeof a->k52109)) return "K052109";
    if (memcmp(a->k53244, b->k53244, sizeof a->k53244) || memcmp(a->k53251, b->k53251, sizeof a->k53251) ||
        memcmp(a->k53260, b->k53260, sizeof a->k53260)) return "K053244, K053251 o K053260";
    if (memcmp(a->ram1c, b->ram1c, sizeof a->ram1c) || memcmp(a->prot, b->prot, sizeof a->prot) ||
        a->reg_1c0200 != b->reg_1c0200 || a->reg_1c0300 != b->reg_1c0300) return "E/S 0x1C0200-0x1C08FF";
    if (memcmp(&a->eeprom, &b->eeprom, sizeof a->eeprom)) return "EEPROM";
    if (a->irq_k52109 != b->irq_k52109 || a->vblank_hecho != b->vblank_hecho || a->cuadro_ini != b->cuadro_ini ||
        a->wd_ultimo != b->wd_ultimo || a->cuadros != b->cuadros) return "tiempo o IRQ del K052109";
    if (a->est_irq != b->est_irq || a->est_irq_ack != b->est_irq_ack || a->est_wd_reset != b->est_wd_reset ||
        a->est_wd_toques != b->est_wd_toques || a->est_prot_escrituras != b->est_prot_escrituras ||
        a->est_sonido != b->est_sonido || a->est_sin_logica != b->est_sin_logica) return "estadística de la placa";
    if (a->unmapped != b->unmapped || a->ult_sin_dispositivo != b->ult_sin_dispositivo ||
        memcmp(a->exc_count, b->exc_count, sizeof a->exc_count)) return "accesos sin dispositivo o excepciones";
    return NULL;
}

/* La métrica y el criterio de G3 (docs/ALTA-JUEGO.md): ninguna instrucción del 68000 fuera del código generado */
static int criterio_g3(const Tmnt2 *p)
{
    metrica_imprimir(&metrica, p->cyc);
    metrica_imprimir_motivos(&metrica);
    int ok = metrica.ins_int == 0;
    printf("criterio de G3 (0 instrucciones interpretadas fuera del código generado): %s (%llu interpretadas, %llu nativas)\n",
           ok ? "OK" : "PENDIENTE", metrica.ins_int, metrica.ins_nat);
    if (metrica.motivo[MOTIVO_FALTA]) printf("primer código que falta: $%06lX\n", metrica.falta_pc);
    return ok;
}
#endif

/* La EEPROM de fábrica del set, o la de --nvram. 0 si va bien */
static int cargar(Tmnt2 *p, const char *carpeta, const char *set, const char *nvram, u8 eeprom[128])
{
    char err[512] = "";
    if (tmnt2_cargar_set(p, carpeta, set, eeprom, err, sizeof err)) {
        fprintf(stderr, "FALLA: %s\n", err);
        return 1;
    }
    if (nvram) {
        FILE *f = fopen(nvram, "rb");
        if (!f || fread(eeprom, 1, 128, f) != 128) {
            fprintf(stderr, "FALLA: no se pudieron leer 128 bytes de %s\n", nvram);
            if (f) fclose(f);
            return 1;
        }
        fclose(f);
    }
    tmnt2_encender(p, eeprom);
    return 0;
}

/* Escribe la traza de código del intérprete: una línea «BB:DDDDDD» por palabra de ROM que ejecutó (BB es la ventana de 512 KB) */
static int escribir_traza(const char *ruta, const u32 *t)
{
    FILE *f = fopen(ruta, "w");
    if (!f) { fprintf(stderr, "FALLA: no se pudo crear %s\n", ruta); return 1; }
    size_t n = 0;
    for (size_t i = 0; i < TMNT2_ROM_TAM / 2; i++)
        if (t[i] & 0x80000000u) {
            u32 pc = t[i] & 0x7FFFFFFFu;
            fprintf(f, "%02X:%06X\n", (unsigned)(pc >> 19), (unsigned)pc);
            n++;
        }
    fclose(f);
    printf("traza: %zu instrucciones de la ROM en %s\n", n, ruta);
    return 0;
}

int main(int argc, char **argv)
{
    const char *carpeta = NULL, *set = NULL, *dump = NULL, *nvram = NULL, *binarios = NULL, *medir = NULL, *medir_irq = NULL;
    const char *traza = NULL;
    long frames = 1800, dump_cuadros = 0, forzar_wd = -1;
    unsigned seed = 1;
    int sin_entrada = 0, modo = MODO_INTERP, juego = 0;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--sin-entrada")) sin_entrada = 1;
        else if (!strcmp(argv[i], "--juego")) juego = 1;
        else if (!strcmp(argv[i], "--set") && i + 1 < argc) set = argv[++i];
        else if (!strcmp(argv[i], "--mode") && i + 1 < argc) {
            const char *m = argv[++i];
            if (!strcmp(m, "interp")) modo = MODO_INTERP;
            else if (!strcmp(m, "recomp")) modo = MODO_RECOMP;
            else if (!strcmp(m, "validate")) modo = MODO_VALIDATE;
            else return uso();
        }
        else if (!strcmp(argv[i], "--frames") && i + 1 < argc) frames = strtol(argv[++i], NULL, 10);
        else if (!strcmp(argv[i], "--seed") && i + 1 < argc) seed = (unsigned)strtoul(argv[++i], NULL, 10);
        else if (!strcmp(argv[i], "--forzar-wd") && i + 1 < argc) forzar_wd = strtol(argv[++i], NULL, 10);
        else if (!strcmp(argv[i], "--trace") && i + 1 < argc) traza = argv[++i];
        else if (!strcmp(argv[i], "--dump-frames") && i + 1 < argc) dump = argv[++i];
        else if (!strcmp(argv[i], "--dump-samples") && i + 1 < argc) dump_cuadros = strtol(argv[++i], NULL, 10);
        else if (!strcmp(argv[i], "--nvram") && i + 1 < argc) nvram = argv[++i];
        else if (!strcmp(argv[i], "--binarios") && i + 1 < argc) binarios = argv[++i];
        else if (!strcmp(argv[i], "--medir-watchdog") && i + 1 < argc) medir = argv[++i];
        else if (!strcmp(argv[i], "--medir-irq") && i + 1 < argc) medir_irq = argv[++i];
        else if (argv[i][0] != '-' && !carpeta) carpeta = argv[i];
        else return uso();
    }
    if (!carpeta) return uso();
    if (traza && modo != MODO_INTERP) { fprintf(stderr, "--trace es del intérprete (--mode interp)\n"); return 2; }
    if (dump && modo == MODO_VALIDATE) { fprintf(stderr, "--dump-frames no va con --mode validate: usa interp y recomp por separado\n"); return 2; }
    if (!set) set = tmnt2_nombre_de_set(0);
#ifndef TMNT2_CON_RECOMP
    if (modo != MODO_INTERP) {
        fprintf(stderr, "FALLA: este tmnt2run no trae el código recompilado (genéralo con tmnt2recomp y compila con -DTMNT2_CON_RECOMP)\n");
        return 1;
    }
#endif

    u8 eeprom[128];
    if (cargar(&g, carpeta, set, nvram, eeprom)) return 1;
#ifdef TMNT2_CON_RECOMP
    if (modo == MODO_VALIDATE && cargar(&g2, carpeta, set, nvram, eeprom)) return 1;
#endif
    if (dump && tmnt2_oraculo_abrir(&g, dump, set, (uint64_t)dump_cuadros)) {
        fprintf(stderr, "FALLA: no se pudo crear %s\n", dump);
        return 1;
    }
    if (binarios) tmnt2_oraculo_binarios(binarios);
    if (medir) {
        medida = fopen(medir, "wb");
        if (!medida) { fprintf(stderr, "FALLA: no se pudo crear %s\n", medir); return 1; }
        tmnt2_gancho_watchdog = gancho_watchdog;
    }
    if (medir_irq) {
        medida_irq = fopen(medir_irq, "wb");
        if (!medida_irq) { fprintf(stderr, "FALLA: no se pudo crear %s\n", medir_irq); return 1; }
        tmnt2_gancho_irq = gancho_irq;
    }
    u32 *t = NULL;
    if (traza) {
        t = calloc(TMNT2_ROM_TAM / 2, sizeof *t);
        if (!t) { fprintf(stderr, "FALLA: sin memoria\n"); return 1; }
        g.trace = t;
    }

    long k = 0;
    int ok = 1;
#ifdef TMNT2_CON_RECOMP
    if (modo != MODO_INTERP) metrica_reiniciar(modo == MODO_VALIDATE ? &g2 : &g);
#endif
    for (; k < frames; k++) {
        if (k == forzar_wd) {       /* el watchdog caduca en este cuadro: la prueba del reinicio (el mismo en las dos máquinas) */
            g.wd_ultimo = g.cyc - TMNT2_CICLOS_WATCHDOG;
#ifdef TMNT2_CON_RECOMP
            g2.wd_ultimo = g2.cyc - TMNT2_CICLOS_WATCHDOG;
#endif
        }
        if (!sin_entrada) entrada(&g, k, seed, juego);
        if (modo == MODO_INTERP) tmnt2_cuadro(&g);
#ifdef TMNT2_CON_RECOMP
        else if (modo == MODO_RECOMP) tmnt2_cuadro_nativo(&g);
        else {
            if (!sin_entrada) entrada(&g2, k, seed, juego);
            tmnt2_cuadro(&g);
            tmnt2_cuadro_nativo(&g2);
            const char *d = comparar(&g, &g2);
            if (d) {
                printf("DIFERENCIA en el cuadro %ld: %s (intérprete PC=%06X, recompilado PC=%06X)\n", k, d,
                       (unsigned)(g.cpu.pc & 0xFFFFFFu), (unsigned)(g2.cpu.pc & 0xFFFFFFu));
                return 1;
            }
        }
#endif
        if (tmnt2_oraculo_activo && tmnt2_oraculo_hecho()) { k++; break; }
    }
    tmnt2_oraculo_cerrar();
    if (medida) fclose(medida);
    if (medida_irq) fclose(medida_irq);
    printf("%s: %ld fotogramas, %llu ciclos del 68000, PC=%06X, IRQ de nivel 4: %lu (reconocidas %lu), toques al watchdog: %lu, "
           "reinicios por watchdog: %lu\n", set, k, (unsigned long long)g.cyc, (unsigned)(g.cpu.pc & 0xFFFFFFu), (unsigned long)g.est_irq,
           (unsigned long)g.est_irq_ack, (unsigned long)g.est_wd_toques, (unsigned long)g.est_wd_reset);
    printf("%s: accesos sin dispositivo: %lu (último %06X), detenido=%d, escrituras a la protección: %lu\n", set,
           (unsigned long)g.unmapped, (unsigned)g.ult_sin_dispositivo, g.cpu.halted, (unsigned long)g.est_prot_escrituras);
    for (int v = 0; v < VEC_COUNT; v++)
        if (g.exc_count[v]) printf("%s: excepciones vector %d: %lu\n", set, v, (unsigned long)g.exc_count[v]);
    if (t && escribir_traza(traza, t)) return 1;
    free(t);
#ifdef TMNT2_CON_RECOMP
    if (modo == MODO_VALIDATE) printf("%s: sin diferencias en %ld fotogramas entre el intérprete y el código recompilado: registros, "
                                      "memorias, chips y ciclos iguales\n", set, k);
    if (modo != MODO_INTERP) ok = criterio_g3(modo == MODO_VALIDATE ? &g2 : &g);
#endif
    return ok ? 0 : 1;
}
