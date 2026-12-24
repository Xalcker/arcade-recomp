/*
 * snowbrosrun: corre Snow Bros con el intérprete (G2), con el código recompilado (G3) o con los dos a la vez, y escribe el
 * volcado por cuadro del oráculo. Mismo papel que tmnt2run.
 *
 *   snowbrosrun CARPETA [--set NOMBRE] [--mode interp|recomp|validate] [--frames N] [--seed S] [--sin-entrada]
 *                       [--trace ARCHIVO] [--dump-frames ARCHIVO] [--dump-samples N] [--binarios CARPETA]
 *                       [--medir-watchdog ARCHIVO] [--medir-irq ARCHIVO] [--pila] [--ram-final ARCHIVO] [--wav ARCHIVO]
 *                       [--avanzar [--jugadores N]]
 *   snowbrosrun --imagen ARCHIVO ...   (una imagen cruda del programa en vez de CARPETA, sin ROM de ningún juego)
 *
 * CARPETA es la del set padre (snowbros); los clones, en CARPETA/<clon>/. La entrada de prueba es la de la ficha (la misma de
 * mame/volcado_cuadros.lua), por fotograma k contado desde 0: moneda 1 en los fotogramas 300-302 de cada 500, start 1 en los
 * 330-332, y P1 con un mando distinto cada 40 fotogramas, pulsado los 8 primeros (bits 0-6: arriba, abajo, izquierda,
 * derecha, B1, B2 y B3; el valor 7 no pulsa nada). --seed S cambia la secuencia de mandos (la de la ficha es la semilla 1).
 * --avanzar (G6) juega de verdad: camina de un lado al otro, salta y dispara sin parar; con --jugadores 2 entra también P2.
 * Es la misma regla que mame/entrada.lua con MAME_ENTRADA=avanzar.
 *
 *   --mode interp    el intérprete del 68000 (por defecto); con --trace ARCHIVO escribe la traza de código (BB:DDDDDD por
 *                     instrucción de ROM ejecutada) para snowbrosrecomp --trace
 *   --mode recomp     el código generado por snowbrosrecomp; da la métrica y el criterio de G3 (0 instrucciones interpretadas).
 *                     Solo está en un snowbrosrun compilado con el código generado de ese set (SNOWBROS_ROMS en CMake)
 *   --mode validate   los dos a la vez, fotograma a fotograma: se detiene en la primera diferencia (registros, memorias,
 *                     registros de la placa y ciclos)
 *
 * --dump-frames escribe el volcado (formato v1, docs/ORACULO.md) y --dump-samples N lo corta tras N entradas a la IRQ de
 * nivel 4. --binarios CARPETA escribe además la RAM, la paleta y los sprites de cada muestra. --medir-watchdog anota cada toque
 * al perro guardián (número, ciclo, PC) y --medir-irq cada lectura de vector (número, nivel, ciclo, PC apilado), para comparar
 * los ciclos con los de MAME (G2.2). --pila dice hasta dónde bajaron las pilas del 68000 en la corrida.
 * --wav ARCHIVO guarda el audio (G5): 16 bits, 48000 Hz, el altavoz mono en los dos canales. Se compara con el de MAME
 * (`mame -wavwrite`).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "snowbros_load.h"
#include "snowbros_oraculo.h"
#include "snowbros_placa.h"
#include "snowbros_sonido.h"
#include "snowbros_video.h"
#include "png.h"
#ifdef SNOWBROS_CON_RECOMP
#include "snowbros_recomp.h"
#ifndef SNOWBROS_SET_RECOMP
#define SNOWBROS_SET_RECOMP "snowbros"
#endif
#endif

enum { MODO_INTERP, MODO_RECOMP, MODO_VALIDATE };

static Snowbros g;         /* 600 KB: no cabe en la pila */
#ifdef SNOWBROS_CON_RECOMP
static Snowbros g2;        /* el código recompilado, con --mode validate (g es el intérprete) */
#endif

static FILE *medida_wd, *medida_irq;

/* --wav: WAV estéreo de 16 bits a SB_AUD_HZ */
static FILE *wav_f;
static u32 wav_muestras;

static void wav_u32(u8 *p, u32 v) { p[0] = (u8)v; p[1] = (u8)(v >> 8); p[2] = (u8)(v >> 16); p[3] = (u8)(v >> 24); }

static void wav_vaciar(Snowbros *p)
{
    int16_t m[2 * 1024];
    size_t n;
    while (wav_f && (n = snowbros_sonido_audio(p, m, 1024)) > 0) {
        u8 b[4 * 1024];
        for (size_t i = 0; i < 2 * n; i++) {
            b[2 * i] = (u8)m[i];
            b[2 * i + 1] = (u8)((u16)m[i] >> 8);
        }
        fwrite(b, 4, n, wav_f);
        wav_muestras += (u32)n;
    }
}

/* Escribe la cabecera con el tamaño final; 0 si va bien */
static int wav_cerrar(void)
{
    if (!wav_f) return 0;
    u8 h[44];
    memcpy(h, "RIFF\0\0\0\0WAVEfmt \x10\0\0\0\x01\0\x02\0", 24);
    wav_u32(h + 4, 36u + wav_muestras * 4u);
    wav_u32(h + 24, SB_AUD_HZ);
    wav_u32(h + 28, SB_AUD_HZ * 4u);
    memcpy(h + 32, "\x04\0\x10\0data", 8);
    wav_u32(h + 40, wav_muestras * 4u);
    int mal = fseek(wav_f, 0, SEEK_SET) || fwrite(h, 1, sizeof h, wav_f) != sizeof h;
    mal |= ferror(wav_f) != 0;
    mal |= fclose(wav_f) != 0;
    wav_f = NULL;
    return mal;
}

/* --png: la imagen al terminar el fotograma k, como cuadro_<k + 1>.png */
static int guardar_png(const char *carpeta, const Snowbros *p, long k)
{
    static u8 rgb[SB_ANCHO * SB_ALTO * 3];
    char ruta[1200];
    snowbros_video_dibujar(p, rgb);
    snprintf(ruta, sizeof ruta, "%s/cuadro_%05ld.png", carpeta, k + 1);
    if (!png_escribir_rgb(ruta, rgb, SB_ANCHO, SB_ALTO)) return 0;
    fprintf(stderr, "no se pudo escribir %s\n", ruta);
    return 1;
}
static long toques, vectores;

static void al_tocar_wd(Snowbros *p)
{
    fprintf(medida_wd, "%ld %llu %06X\n", ++toques, (unsigned long long)p->cyc, (unsigned)(p->cpu.pc & 0xFFFFFFu));
}

static u16 ram16(const Snowbros *p, u32 a)
{
    a = (a - SB_RAM_BASE) & (SB_RAM_TAM - 1u);
    return (u16)(p->ram[a] << 8 | p->ram[(a + 1) & (SB_RAM_TAM - 1u)]);
}

/* Al leer el vector, el 68000 ya apiló SR en SP y el PC en SP + 2 */
static void al_leer_vector(Snowbros *p, int nivel)
{
    u32 sp = p->cpu.a[7];
    u32 pc = (u32)ram16(p, sp + 2) << 16 | ram16(p, sp + 4);
    fprintf(medida_irq, "%ld %d %llu %06X\n", ++vectores, nivel, (unsigned long long)p->cyc, (unsigned)(pc & 0xFFFFFFu));
}

static void entrada(Snowbros *p, long k, unsigned seed)
{
    u8 monedas = (u8)((k % 500 >= 300 && k % 500 < 303) ? 1 : 0);
    u8 start = (u8)((k % 500 >= 330 && k % 500 < 333) ? 1 : 0);
    unsigned b = (unsigned)((k / 40) * 7 + seed) % 8u;
    u8 p1 = (u8)((k % 40 < 8 && b < 7) ? 1u << b : 0);
    snowbros_entradas(p, p1, 0, monedas, start);
}

/* --avanzar: por fotograma k; el jugador j (0 o 1) mete su moneda y su start y camina 90 fotogramas a cada lado, salta cada 48 y
 * dispara 4 de cada 8. Los desfases hacen que los dos jugadores no vayan juntos */
static void entrada_avanzar(Snowbros *p, long k, unsigned seed, int jugadores)
{
    u8 mando[2] = {0, 0}, monedas = 0, start = 0;
    for (int j = 0; j < jugadores; j++) {
        long f = k % 500, h = k + (long)seed * 17 + j * 53;
        if (f >= 300 + 12 * j && f < 303 + 12 * j) monedas |= (u8)(1u << j);
        if (f >= 330 + 12 * j && f < 333 + 12 * j) start |= (u8)(1u << j);
        mando[j] = (u8)((h / 90) % 2 ? 0x04 : 0x08);            /* izquierda o derecha */
        if (h % 48 < 6) mando[j] |= 0x20;                       /* B2: saltar */
        if (h % 8 < 4) mando[j] |= 0x10;                        /* B1: disparar */
    }
    snowbros_entradas(p, mando[0], mando[1], monedas, start);
}

/* La pila más baja que se vio: la de supervisor (A7 en modo supervisor) y la de usuario, dentro de la RAM */
static u32 min_ssp = 0xFFFFFFFFu, min_usp = 0xFFFFFFFFu;
static int despues_con_pila(Snowbros *p)
{
    u32 a7 = p->cpu.a[7] & 0xFFFFFFu;
    if (a7 - SB_RAM_BASE <= SB_RAM_TAM) {
        u32 *m = p->cpu.s ? &min_ssp : &min_usp;
        if (a7 < *m) *m = a7;
    }
    return snowbros_despues(p);
}

/* Como snowbros_cuadro, mirando las pilas tras cada instrucción */
static void cuadro_con_pila(void)
{
    snowbros_cuadro_inicio(&g);
    m68k_run(&g, despues_con_pila);
    g.cuadros++;
}

#ifdef SNOWBROS_CON_RECOMP
/* NULL si los dos caminos van iguales; si no, qué difiere */
static const char *comparar(const Snowbros *a, const Snowbros *b)
{
    if (a->cyc != b->cyc) return "ciclos";
    if (memcmp(a->cpu.d, b->cpu.d, sizeof a->cpu.d) || memcmp(a->cpu.a, b->cpu.a, sizeof a->cpu.a) || a->cpu.osp != b->cpu.osp)
        return "registros";
    if (a->cpu.pc != b->cpu.pc || m68k_get_sr(&a->cpu) != m68k_get_sr(&b->cpu)) return "PC o SR";
    if (a->cpu.ipl != b->cpu.ipl || a->cpu.stopped != b->cpu.stopped || a->cpu.halted != b->cpu.halted)
        return "líneas del 68000";
    if (memcmp(a->ram, b->ram, sizeof a->ram)) return "RAM";
    if (memcmp(a->pal, b->pal, sizeof a->pal) || memcmp(a->pal_escrita, b->pal_escrita, sizeof a->pal_escrita)) return "paleta";
    if (memcmp(a->spr, b->spr, sizeof a->spr)) return "sprites";
    if (memcmp(a->zram, b->zram, sizeof a->zram) || a->zt != b->zt || a->z80.pc != b->z80.pc || a->z80.sp != b->z80.sp ||
        a->z80.a != b->z80.a || a->z80.f != b->z80.f || a->z80.nmi != b->z80.nmi || a->z80.iff1 != b->z80.iff1)
        return "Z80";
    if (memcmp(a->opl_reg, b->opl_reg, sizeof a->opl_reg) || a->opl.estado != b->opl.estado || a->opl.t1 != b->opl.t1)
        return "YM3812";
    if (a->ym_n != b->ym_n || a->aud_n != b->aud_n || a->ym.env_cont != b->ym.env_cont ||
        memcmp(a->salida, b->salida, sizeof a->salida))
        return "audio";
    if (a->unmapped != b->unmapped) return "accesos sin dispositivo";
    if (a->latch_z80 != b->latch_z80 || a->latch_68k != b->latch_68k || a->latch_pendiente != b->latch_pendiente || a->volteo != b->volteo)
        return "latch o volteo";
    if (a->irq_pend != b->irq_pend || a->irq_hasta != b->irq_hasta || a->ins_ini != b->ins_ini) return "IRQ";
    if (a->entradas != b->entradas || a->cuadros != b->cuadros) return "cuadro o entradas a IRQ";
    if (a->wd_ini != b->wd_ini || a->wd_armado != b->wd_armado || a->wd_reinicios != b->wd_reinicios) return "perro guardián";
    return NULL;
}

/* La métrica y el criterio de G3 */
static int criterio_g3(const Snowbros *p)
{
    metrica_imprimir(&metrica, p->cyc);
    metrica_imprimir_motivos(&metrica);
    int ok = metrica.ins_int == 0;
    printf("criterio de G3 (0 instrucciones interpretadas fuera del código generado): %s (%llu interpretadas, %llu nativas)\n",
           ok ? "OK" : "PENDIENTE", metrica.ins_int, metrica.ins_nat);
    if (metrica.motivo[MOTIVO_FALTA]) printf("primer código que falta: %06lX\n", metrica.falta_pc);
    return ok;
}
#endif

/* La traza de código para snowbrosrecomp --trace: una línea BB:DDDDDD por instrucción de ROM ejecutada */
static int escribir_traza(const char *ruta, const u32 *t)
{
    FILE *f = fopen(ruta, "wb");
    if (!f) { fprintf(stderr, "no se pudo crear %s\n", ruta); return 1; }
    size_t n = 0;
    for (u32 i = 0; i < SB_ROM_TAM / 2; i++)
        if (t[i]) {
            u32 pc = t[i] & 0x7FFFFFFFu;
            fprintf(f, "%02X:%06X\n", (unsigned)(pc >> 19), (unsigned)pc);
            n++;
        }
    fclose(f);
    printf("traza: %zu instrucciones de la ROM en %s\n", n, ruta);
    return 0;
}

static int uso(void)
{
    fprintf(stderr, "uso: snowbrosrun CARPETA [--set NOMBRE] [--mode interp|recomp|validate] [--frames N] [--seed S] "
                    "[--sin-entrada]\n"
                    "       [--trace ARCHIVO] [--dump-frames ARCHIVO] [--dump-samples N] [--binarios CARPETA]\n"
                    "       [--medir-watchdog ARCHIVO] [--medir-irq ARCHIVO] [--pila] [--ram-final ARCHIVO] [--png CARPETA [--cada N]]\n"
                    "       [--dsw1 HEX] [--dsw2 HEX] [--wav ARCHIVO] [--avanzar [--jugadores N]]\n"
                    "     snowbrosrun --imagen ARCHIVO ...   (una imagen cruda del programa en vez de CARPETA)\n");
    return 2;
}

int main(int argc, char **argv)
{
    const char *carpeta = NULL, *set = NULL, *volcado = NULL, *binarios = NULL, *wd = NULL, *irq = NULL, *ram_final = NULL;
    const char *imagen = NULL, *traza = NULL, *png_dir = NULL, *wav = NULL;
    long frames = 600, muestras = 0, png_cada = 250;
    int png_mal = 0;
    unsigned seed = 1;
    int sin_entrada = 0, pila = 0, modo = MODO_INTERP;
    long dsw1 = -1, dsw2 = -1;
    int avanzar = 0, jugadores = 1;
    for (int i = 1; i < argc; i++) {
        const char *a = argv[i];
        int hay = i + 1 < argc;
        if (!strcmp(a, "--set") && hay) set = argv[++i];
        else if (!strcmp(a, "--imagen") && hay) imagen = argv[++i];
        else if (!strcmp(a, "--mode") && hay) {
            const char *m = argv[++i];
            if (!strcmp(m, "interp")) modo = MODO_INTERP;
            else if (!strcmp(m, "recomp")) modo = MODO_RECOMP;
            else if (!strcmp(m, "validate")) modo = MODO_VALIDATE;
            else return uso();
        }
        else if (!strcmp(a, "--frames") && hay) frames = strtol(argv[++i], NULL, 10);
        else if (!strcmp(a, "--seed") && hay) seed = (unsigned)strtoul(argv[++i], NULL, 10);
        else if (!strcmp(a, "--trace") && hay) traza = argv[++i];
        else if (!strcmp(a, "--dump-frames") && hay) volcado = argv[++i];
        else if (!strcmp(a, "--dump-samples") && hay) muestras = strtol(argv[++i], NULL, 10);
        else if (!strcmp(a, "--binarios") && hay) binarios = argv[++i];
        else if (!strcmp(a, "--medir-watchdog") && hay) wd = argv[++i];
        else if (!strcmp(a, "--medir-irq") && hay) irq = argv[++i];
        else if (!strcmp(a, "--ram-final") && hay) ram_final = argv[++i];
        else if (!strcmp(a, "--png") && hay) png_dir = argv[++i];
        else if (!strcmp(a, "--wav") && hay) wav = argv[++i];
        else if (!strcmp(a, "--cada") && hay) png_cada = strtol(argv[++i], NULL, 10);
        else if (!strcmp(a, "--dsw1") && hay) dsw1 = strtol(argv[++i], NULL, 16) & 0xFF;
        else if (!strcmp(a, "--dsw2") && hay) dsw2 = strtol(argv[++i], NULL, 16) & 0xFF;
        else if (!strcmp(a, "--sin-entrada")) sin_entrada = 1;
        else if (!strcmp(a, "--avanzar")) avanzar = 1;
        else if (!strcmp(a, "--jugadores") && hay) jugadores = atoi(argv[++i]);
        else if (!strcmp(a, "--pila")) pila = 1;
        else if (a[0] != '-' && !carpeta) carpeta = a;
        else return uso();
    }
    if ((!carpeta) == (!imagen) || frames <= 0 || muestras < 0 || png_cada < 1) return uso();
    if (jugadores < 1 || jugadores > 2 || (jugadores > 1 && !avanzar) || (avanzar && sin_entrada)) return uso();
    if (png_dir && (imagen || modo == MODO_VALIDATE)) {
        fprintf(stderr, "--png necesita los gráficos de un set y no va con --imagen ni con --mode validate\n");
        return 2;
    }
    if (!set) set = imagen ? "imagen" : snowbros_nombre_de_set(0);
    if (traza && modo != MODO_INTERP) { fprintf(stderr, "--trace es del intérprete (--mode interp)\n"); return 2; }
    if (modo == MODO_VALIDATE && (volcado || irq || wd || pila)) {
        fprintf(stderr, "--dump-frames, --medir-irq, --medir-watchdog y --pila no van con --mode validate\n");
        return 2;
    }
    if (modo != MODO_INTERP && pila) { fprintf(stderr, "--pila es del intérprete\n"); return 2; }
#ifndef SNOWBROS_CON_RECOMP
    if (modo != MODO_INTERP) {
        fprintf(stderr, "este snowbrosrun no trae el código recompilado (compila con -DSNOWBROS_ROMS=...)\n");
        return 2;
    }
#else
    if (modo != MODO_INTERP && !imagen && strcmp(set, SNOWBROS_SET_RECOMP) != 0) {
        fprintf(stderr, "este snowbrosrun trae el código recompilado de %s, no de %s\n", SNOWBROS_SET_RECOMP, set);
        return 2;
    }
#endif

    char err[512] = "";
    if (imagen ? snowbros_cargar_imagen(&g, imagen, err, sizeof err) : snowbros_cargar_set(&g, carpeta, set, err, sizeof err)) {
        printf("%s: FALLA: %s\n", set, err);
        return 1;
    }
    if (dsw1 >= 0) g.dip_a = (u8)dsw1;          /* los interruptores de fábrica son los del set */
    if (dsw2 >= 0) g.dip_b = (u8)dsw2;
#ifdef SNOWBROS_CON_RECOMP
    if (modo == MODO_VALIDATE) {
        if (imagen ? snowbros_cargar_imagen(&g2, imagen, err, sizeof err)
                   : snowbros_cargar_set(&g2, carpeta, set, err, sizeof err)) {
            printf("%s: FALLA: %s\n", set, err);
            return 1;
        }
        g2.dip_a = g.dip_a;
        g2.dip_b = g.dip_b;
        snowbros_encender(&g2);
    }
#endif
    if (wd) {
        medida_wd = fopen(wd, "wb");
        if (!medida_wd) { fprintf(stderr, "no se pudo crear %s\n", wd); return 1; }
        g.al_tocar_wd = al_tocar_wd;
    }
    if (irq) {
        medida_irq = fopen(irq, "wb");
        if (!medida_irq) { fprintf(stderr, "no se pudo crear %s\n", irq); return 1; }
        g.al_leer_vector = al_leer_vector;
    }
    snowbros_encender(&g);
    if (volcado && snowbros_oraculo_abrir(&g, volcado, set, (u64)muestras)) {
        fprintf(stderr, "no se pudo crear %s\n", volcado);
        return 1;
    }
    if (binarios) snowbros_oraculo_binarios(binarios);
    if (wav) {
        u8 h[44] = {0};
        wav_f = fopen(wav, "wb");
        if (!wav_f || fwrite(h, 1, sizeof h, wav_f) != sizeof h) { fprintf(stderr, "no se pudo crear %s\n", wav); return 1; }
    }
    u32 *t = NULL;
    if (traza) {
        t = calloc(SB_ROM_TAM / 2, sizeof *t);
        if (!t) { fprintf(stderr, "sin memoria\n"); return 1; }
        g.trace = t;
    }
#ifdef SNOWBROS_CON_RECOMP
    if (modo != MODO_INTERP) metrica_reiniciar(modo == MODO_VALIDATE ? &g2 : &g);
#endif

    long k;
    for (k = 0; k < frames && !g.cpu.halted; k++) {
        if (avanzar) entrada_avanzar(&g, k, seed, jugadores);
        else if (!sin_entrada) entrada(&g, k, seed);
        if (modo == MODO_INTERP) {
            if (pila) cuadro_con_pila();
            else snowbros_cuadro(&g);
        }
#ifdef SNOWBROS_CON_RECOMP
        else if (modo == MODO_RECOMP) snowbros_cuadro_nativo(&g);
        else {
            if (avanzar) entrada_avanzar(&g2, k, seed, jugadores);
            else if (!sin_entrada) entrada(&g2, k, seed);
            snowbros_cuadro(&g);
            snowbros_cuadro_nativo(&g2);
            const char *d = comparar(&g, &g2);
            if (d) {
                printf("DIFERENCIA en el fotograma %ld: %s (intérprete PC=%06X, recompilado PC=%06X)\n", k, d,
                       (unsigned)(g.cpu.pc & 0xFFFFFFu), (unsigned)(g2.cpu.pc & 0xFFFFFFu));
                return 1;
            }
        }
#endif
        wav_vaciar(&g);
        if (png_dir && (k + 1) % png_cada == 0) png_mal |= guardar_png(png_dir, &g, k);
        if (volcado && snowbros_oraculo_hecho()) { k++; break; }
    }
    if (volcado) snowbros_oraculo_cerrar();
    if (wav_cerrar()) { fprintf(stderr, "no se pudo escribir %s\n", wav); return 1; }
    if (medida_wd) fclose(medida_wd);
    if (medida_irq) fclose(medida_irq);
    if (t && escribir_traza(traza, t)) return 1;
    free(t);
    g.trace = NULL;

    printf("%s: %ld fotogramas, %llu ciclos, PC=%06X detenido=%d sin_dispositivo=%lu ultima_sin_dispositivo=%06X "
           "reinicios_watchdog=%lu\n", set, k, (unsigned long long)g.cyc, (unsigned)(g.cpu.pc & 0xFFFFFFu), g.cpu.halted,
           (unsigned long)g.unmapped, (unsigned)g.ult_sin_dispositivo, (unsigned long)g.wd_reinicios);
    printf("%s: irq nivel 4 %lu, nivel 3 %lu, nivel 2 %lu\n", set, (unsigned long)g.irq_por_nivel[4],
           (unsigned long)g.irq_por_nivel[3], (unsigned long)g.irq_por_nivel[2]);
    for (int v = 0; v < VEC_COUNT; v++)
        if (g.exc_count[v] && !(v >= VEC_AUTO1 && v < VEC_AUTO1 + 7))
            printf("%s: excepciones vector %d: %lu\n", set, v, (unsigned long)g.exc_count[v]);
    if (pila) printf("%s: pila de supervisor hasta %06X, de usuario hasta %06X\n", set, (unsigned)min_ssp, (unsigned)min_usp);
    if (ram_final) {
        FILE *f = fopen(ram_final, "wb");
        if (!f) { fprintf(stderr, "no se pudo crear %s\n", ram_final); return 1; }
        fwrite(g.ram, 1, sizeof g.ram, f);
        fclose(f);
    }
    int bien = !g.cpu.halted && !png_mal;
#ifdef SNOWBROS_CON_RECOMP
    if (modo == MODO_VALIDATE && bien)
        printf("sin diferencias en %ld fotogramas entre el intérprete y el código recompilado: registros, memorias, placa y "
               "ciclos iguales\n", k);
    if (modo != MODO_INTERP && !criterio_g3(modo == MODO_VALIDATE ? &g2 : &g)) bien = 0;
#endif
    return bien ? 0 : 1;
}
