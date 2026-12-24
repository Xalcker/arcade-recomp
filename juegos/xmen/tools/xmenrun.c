/*
 * xmenrun: corre X-Men con el intérprete (G2), con el código recompilado (G3) o con los dos a la vez, y escribe el volcado por
 * cuadro del oráculo. Mismo papel que tmnt2run y snowbrosrun.
 *
 *   xmenrun CARPETA [--set NOMBRE] [--mode interp|recomp|validate] [--frames N] [--seed S] [--sin-entrada] [--prueba]
 *                   [--avanzar [--jugadores N]] [--nvram ARCHIVO] [--wav ARCHIVO]
 *                   [--trace ARCHIVO]
 *                   [--dump-frames ARCHIVO] [--dump-samples N] [--binarios CARPETA] [--medir-watchdog ARCHIVO]
 *                   [--medir-irq ARCHIVO] [--pila] [--ram-final ARCHIVO] [--png CARPETA [--cada N]]
 *   xmenrun --imagen ARCHIVO ...   (una imagen cruda del programa en vez de CARPETA, sin ROM de ningún juego)
 *
 * CARPETA es la del set padre (xmen); los clones, en CARPETA/<clon>/. La entrada de prueba es la de la ficha (la misma de
 * mame/volcado_cuadros.lua), por fotograma k contado desde 0: moneda 1 en los fotogramas 300-302 de cada 500, start 1 en los
 * 330-332, y P1 con un mando distinto cada 40 fotogramas, pulsado los 8 primeros (bits 0-6: arriba, abajo, izquierda,
 * derecha, B1, B2 y B3; el valor 7 no pulsa nada). --seed S cambia la secuencia de mandos (la de la ficha es la semilla 1).
 * --prueba deja puesto el interruptor de prueba en vez de jugar: el menú de prueba, con derecha en los fotogramas 100-103
 * de cada 300 y B1 en los 200-203 (en MAME, MAME_PRUEBA=1).
 * --avanzar juega para pasar el nivel: cada jugador (--jugadores, de 1 a 4; el jugador j va 12·j fotogramas después) mete su
 * moneda y su Start cada 600 fotogramas (300 y 330) y camina hacia la derecha, sube y baja un poco, golpea y salta (en
 * MAME, MAME_ENTRADA=avanzar y MAME_JUGADORES).
 * --wav ARCHIVO guarda el audio (G5): estéreo de 16 bits a 48000 Hz. Se compara con el de MAME (`mame -wavwrite`).
 *
 * La EEPROM sale de fábrica (la imagen del set) o de --nvram. --dump-frames escribe el volcado (formato v1,
 * docs/ORACULO.md) y --dump-samples N lo corta tras N entradas a la IRQ de nivel 3. --binarios CARPETA escribe además las
 * RAM y la paleta de cada muestra. --medir-watchdog anota cada toque al perro guardián (número, ciclo, PC) y --medir-irq
 * cada IRQ atendida (número, nivel, ciclo, PC apilada), para comparar los ciclos con los de MAME (G2.2). --pila dice hasta
 * dónde bajaron las pilas del 68000 en la corrida. --trace escribe la traza de código para el recompilador (G3). --png guarda
 * cada N fotogramas (250 por omisión) la imagen como CARPETA/cuadro_NNNNN.png, numerada con el fotograma desde 1.
 *
 *   --mode interp     el intérprete del 68000 (por omisión); --trace y --pila son solo de este modo
 *   --mode recomp     el código generado por xmenrecomp; da la métrica y el criterio de G3 (0 instrucciones interpretadas)
 *   --mode validate   los dos a la vez, fotograma a fotograma: se detiene en la primera diferencia (registros, memorias,
 *                     chips, EEPROM, IRQ y ciclos)
 * Los dos últimos solo existen si se compiló con -DXMEN_ROMS=..., y solo para el set del que se generó el código.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "png.h"
#include "xmen_load.h"
#include "xmen_oraculo.h"
#include "xmen_placa.h"
#include "xmen_video.h"
#ifdef XMEN_CON_RECOMP
#include "xmen_recomp.h"
#endif

enum { MODO_INTERP, MODO_RECOMP, MODO_VALIDATE };

static Xmen g;         /* 9 MB: no cabe en la pila */
#ifdef XMEN_CON_RECOMP
static Xmen g2;        /* el código recompilado, con --mode validate (g es el intérprete) */
#endif

static FILE *medida_wd, *medida_irq;
static long toques, vectores;

static void al_tocar_wd(Xmen *p)
{
    fprintf(medida_wd, "%ld %llu %06X\n", ++toques, (unsigned long long)p->cyc, (unsigned)(p->cpu.pc & 0xFFFFFFu));
}

static u16 ram16(const Xmen *p, u32 a)
{
    a = (a - XM_RAM_BASE) & (XM_RAM_TAM - 1u);
    return (u16)(p->ram[a] << 8 | p->ram[(a + 1) & (XM_RAM_TAM - 1u)]);
}

/* Al atender la IRQ, el 68000 ya apiló SR en SP y el PC en SP + 2 */
static void al_leer_vector(Xmen *p, int nivel)
{
    u32 sp = p->cpu.a[7];
    u32 pc = (u32)ram16(p, sp + 2) << 16 | ram16(p, sp + 4);
    fprintf(medida_irq, "%ld %d %llu %06X\n", ++vectores, nivel, (unsigned long long)p->cyc, (unsigned)(pc & 0xFFFFFFu));
}

/* La entrada de la ficha, por fotograma k. Los puertos son activos bajos */
static int en_prueba;  /* --prueba */
static int avanzar;    /* --avanzar */
static int jugadores = 1;

/* La entrada de --avanzar (la misma de mame/entrada.lua) */
static void entrada_avanzar(Xmen *p, long k)
{
    u16 p1p3 = 0, p2p4 = 0, start = 0;
    for (int j = 0; j < jugadores; j++) {
        const long t = k - 12 * j, f = (k + 30 * j) % 240;
        const unsigned dir = f < 150 ? 0x08u : f < 180 ? 0x09u : f < 210 ? 0x0Au : 0x04u;
        const unsigned moneda = t >= 0 && t % 600 >= 300 && t % 600 < 303 ? 0x80u : 0u;
        const unsigned m = dir | (k % 10 < 4 ? 0x10u : 0u) | (k % 90 < 4 ? 0x20u : 0u) | (k % 137 < 4 ? 0x40u : 0u) | moneda;
        const u16 bits = (u16)(m << (j >= 2 ? 8 : 0));
        if (j & 1) p2p4 |= bits;
        else p1p3 |= bits;
        if (t >= 0 && t % 600 >= 330 && t % 600 < 333) start |= (u16)(0x100u << j);
    }
    xmen_puertos_en_reposo(p);
    p->p1p3 = (u16)~p1p3;
    p->p2p4 = (u16)~p2p4;
    p->eeprom_puerto = (u16)(0xFFFFu & ~start);
}

static void entrada(Xmen *p, long k, unsigned seed)
{
    int moneda = k % 500 >= 300 && k % 500 < 303;
    int start = k % 500 >= 330 && k % 500 < 333;
    unsigned b = (unsigned)((k / 40) * 7 + seed) % 8u;
    u16 p1 = (u16)((k % 40 < 8 && b < 7) ? 1u << b : 0);
    xmen_puertos_en_reposo(p);
    if (en_prueba) {
        p1 = k % 300 >= 100 && k % 300 < 104 ? 0x08 : k % 300 >= 200 && k % 300 < 204 ? 0x10 : 0;
        p->p1p3 = (u16)(0xFFFFu & ~p1);
        p->eeprom_puerto = (u16)(0xFFFFu & ~0x4000u);
        return;
    }
    if (avanzar) {
        entrada_avanzar(p, k);
        return;
    }
    p->p1p3 = (u16)(0xFFFFu & ~(p1 | (moneda ? 0x80u : 0)));
    if (start) p->eeprom_puerto = (u16)(0xFFFFu & ~0x100u);
}

#ifdef XMEN_CON_RECOMP
/* NULL si los dos caminos van iguales; si no, qué difiere */
static const char *comparar(const Xmen *a, const Xmen *b)
{
    if (a->cyc != b->cyc) return "ciclos";
    if (memcmp(a->cpu.d, b->cpu.d, sizeof a->cpu.d) || memcmp(a->cpu.a, b->cpu.a, sizeof a->cpu.a) || a->cpu.osp != b->cpu.osp)
        return "registros";
    if (a->cpu.pc != b->cpu.pc || m68k_get_sr(&a->cpu) != m68k_get_sr(&b->cpu)) return "PC o SR";
    if (a->cpu.ipl != b->cpu.ipl || a->cpu.stopped != b->cpu.stopped || a->cpu.halted != b->cpu.halted)
        return "líneas del 68000";
    if (memcmp(a->ram, b->ram, sizeof a->ram) || memcmp(a->ram2, b->ram2, sizeof a->ram2)) return "RAM";
    if (memcmp(a->pal, b->pal, sizeof a->pal) || memcmp(a->pal_escrita, b->pal_escrita, sizeof a->pal_escrita))
        return "paleta";
    if (memcmp(a->spr, b->spr, sizeof a->spr)) return "RAM de sprites";
    if (memcmp(a->k052109.ram, b->k052109.ram, sizeof a->k052109.ram) || a->k052109.romsubbank != b->k052109.romsubbank ||
        memcmp(a->k052109.bankreg, b->k052109.bankreg, sizeof a->k052109.bankreg) || a->k052109.rmrd != b->k052109.rmrd ||
        a->k052109.irq_enable != b->k052109.irq_enable)
        return "K052109";
    if (memcmp(a->k053247.regs, b->k053247.regs, sizeof a->k053247.regs) || a->k053247.objcha != b->k053247.objcha ||
        memcmp(a->k053251.regs, b->k053251.regs, sizeof a->k053251.regs))
        return "K053246 o K053251";
    if (memcmp(a->ee.datos, b->ee.datos, sizeof a->ee.datos) || a->ee.estado != b->ee.estado || a->ee.cs != b->ee.cs ||
        a->ee.clk != b->ee.clk || a->ee.di != b->ee.di || a->ee.do_linea != b->ee.do_linea || a->ee_listo_en != b->ee_listo_en)
        return "EEPROM";
    if (a->p1p3 != b->p1p3 || a->p2p4 != b->p2p4 || a->eeprom_puerto != b->eeprom_puerto || a->control != b->control)
        return "puertos o control";
    if (memcmp(&a->son, &b->son, sizeof a->son)) return "sonido";
    if (a->unmapped != b->unmapped || a->ult_sin_dispositivo != b->ult_sin_dispositivo) return "accesos sin dispositivo";
    if (a->irq_pend != b->irq_pend || a->irq_hasta != b->irq_hasta || a->ins_ini != b->ins_ini || a->evento != b->evento)
        return "IRQ";
    if (a->entradas != b->entradas || a->cuadros != b->cuadros) return "cuadro o entradas a IRQ";
    if (a->wd_ini != b->wd_ini || a->wd_armado != b->wd_armado || a->wd_reinicios != b->wd_reinicios) return "perro guardián";
    return NULL;
}

/* La métrica y el criterio de G3 */
static int criterio_g3(const Xmen *p)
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

/* Por dónde anduvieron las pilas dentro de la RAM: la de supervisor (A7 en modo supervisor) y la de usuario */
static u32 min_ssp = 0xFFFFFFFFu, min_usp = 0xFFFFFFFFu, max_ssp, max_usp;
static int despues_con_pila(Xmen *p)
{
    u32 a7 = p->cpu.a[7] & 0xFFFFFFu;
    if (a7 - XM_RAM_BASE <= XM_RAM_TAM) {
        u32 *m = p->cpu.s ? &min_ssp : &min_usp, *x = p->cpu.s ? &max_ssp : &max_usp;
        if (a7 < *m) *m = a7;
        if (a7 > *x) *x = a7;
    }
    return xmen_despues(p);
}

/* Como xmen_cuadro, mirando las pilas tras cada instrucción */
static void cuadro_con_pila(void)
{
    xmen_cuadro_inicio(&g);
    m68k_run(&g, despues_con_pila);
    g.cuadros++;
}

/* La traza de código para el recompilador: una línea BB:DDDDDD por instrucción de ROM ejecutada */
static int escribir_traza(const char *ruta, const u32 *t)
{
    FILE *f = fopen(ruta, "wb");
    if (!f) { fprintf(stderr, "no se pudo crear %s\n", ruta); return 1; }
    size_t n = 0;
    for (u32 i = 0; i < XM_ROM_TAM / 2; i++)
        if (t[i]) {
            u32 pc = t[i] & 0x7FFFFFFFu;
            fprintf(f, "%02X:%06X\n", (unsigned)(pc >> 19), (unsigned)pc);
            n++;
        }
    fclose(f);
    printf("traza: %zu instrucciones de la ROM en %s\n", n, ruta);
    return 0;
}

static int leer_nvram(const char *ruta, u8 *nv)
{
    FILE *f = fopen(ruta, "rb");
    if (!f) { fprintf(stderr, "no se pudo abrir %s\n", ruta); return 1; }
    size_t n = fread(nv, 1, XM_NV_TAM + 1, f);
    fclose(f);
    if (n != XM_NV_TAM) { fprintf(stderr, "%s: la EEPROM son %u bytes\n", ruta, XM_NV_TAM); return 1; }
    return 0;
}

/* --png: la imagen al terminar el fotograma k, como cuadro_<k + 1>.png */
static int guardar_png(const char *carpeta, const Xmen *p, long k)
{
    static u8 rgb[XM_ANCHO * XM_ALTO * 3];
    char ruta[1200];
    xmen_video_dibujar(p, rgb);
    snprintf(ruta, sizeof ruta, "%s/cuadro_%05ld.png", carpeta, k + 1);
    if (!png_escribir_rgb(ruta, rgb, XM_ANCHO, XM_ALTO)) return 0;
    fprintf(stderr, "no se pudo escribir %s\n", ruta);
    return 1;
}

/* --wav: WAV estéreo de 16 bits a XM_AUD_HZ */
static FILE *wav_f;
static u32 wav_muestras;

static void wav_u32(u8 *p, u32 v) { p[0] = (u8)v; p[1] = (u8)(v >> 8); p[2] = (u8)(v >> 16); p[3] = (u8)(v >> 24); }

static void wav_vaciar(Xmen *p)
{
    int16_t m[2 * 1024];
    size_t n;
    while (wav_f && (n = xmen_sonido_audio(p, m, 1024)) > 0) {
        u8 b[4 * 1024];
        for (size_t i = 0; i < 2 * n; i++) {
            b[2 * i] = (u8)m[i];
            b[2 * i + 1] = (u8)((u16)m[i] >> 8);
        }
        fwrite(b, 4, n, wav_f);
        wav_muestras += (u32)n;
    }
}

/* La cabecera: al abrir, en blanco; al cerrar, con el tamaño. 0 si va bien */
static int wav_cabecera(void)
{
    u8 h[44];
    memcpy(h, "RIFF\0\0\0\0WAVEfmt \x10\0\0\0\x01\0\x02\0", 24);
    wav_u32(h + 4, 36u + wav_muestras * 4u);
    wav_u32(h + 24, XM_AUD_HZ);
    wav_u32(h + 28, XM_AUD_HZ * 4u);
    memcpy(h + 32, "\x04\0\x10\0data", 8);
    wav_u32(h + 40, wav_muestras * 4u);
    return fseek(wav_f, 0, SEEK_SET) || fwrite(h, 1, sizeof h, wav_f) != sizeof h;
}

static int uso(void)
{
    fprintf(stderr, "uso: xmenrun CARPETA [--set NOMBRE] [--mode interp|recomp|validate] [--frames N] [--seed S]\n"
                    "       [--sin-entrada] [--prueba] [--avanzar [--jugadores N]] [--nvram ARCHIVO] [--trace ARCHIVO] [--dump-frames ARCHIVO]\n"
                    "       [--dump-samples N]\n"
                    "       [--binarios CARPETA]\n"
                    "       [--medir-watchdog ARCHIVO] [--medir-irq ARCHIVO] [--pila] [--ram-final ARCHIVO]\n"
                    "       [--png CARPETA [--cada N]] [--wav ARCHIVO]\n"
                    "     xmenrun --imagen ARCHIVO ...   (una imagen cruda del programa en vez de CARPETA)\n");
    return 2;
}

int main(int argc, char **argv)
{
    const char *carpeta = NULL, *set = "xmen", *imagen = NULL, *volcado = NULL, *binarios = NULL, *traza = NULL,
               *ram_final = NULL, *nvram = NULL, *ruta_wd = NULL, *ruta_irq = NULL, *png_dir = NULL,
               *wav = NULL;
    long frames = 1500, muestras = 0, png_cada = 250;
    int png_mal = 0;
    unsigned seed = 1;
    int sin_entrada = 0, pila = 0, modo = MODO_INTERP;

    for (int i = 1; i < argc; i++) {
        const char *a = argv[i];
        const char *v = i + 1 < argc ? argv[i + 1] : NULL;
        if (strcmp(a, "--sin-entrada") == 0) sin_entrada = 1;
        else if (strcmp(a, "--prueba") == 0) en_prueba = 1;
        else if (strcmp(a, "--avanzar") == 0) avanzar = 1;
        else if (strcmp(a, "--jugadores") == 0 && i + 1 < argc) jugadores = atoi(argv[++i]);
        else if (strcmp(a, "--pila") == 0) pila = 1;
        else if (a[0] == '-' && a[1] == '-') {
            if (!v) return uso();
            if (strcmp(a, "--set") == 0) set = v;
            else if (strcmp(a, "--mode") == 0) {
                if (strcmp(v, "interp") == 0) modo = MODO_INTERP;
                else if (strcmp(v, "recomp") == 0) modo = MODO_RECOMP;
                else if (strcmp(v, "validate") == 0) modo = MODO_VALIDATE;
                else return uso();
            }
            else if (strcmp(a, "--frames") == 0) frames = strtol(v, NULL, 10);
            else if (strcmp(a, "--seed") == 0) seed = (unsigned)strtoul(v, NULL, 10);
            else if (strcmp(a, "--nvram") == 0) nvram = v;
            else if (strcmp(a, "--imagen") == 0) imagen = v;
            else if (strcmp(a, "--trace") == 0) traza = v;
            else if (strcmp(a, "--dump-frames") == 0) volcado = v;
            else if (strcmp(a, "--dump-samples") == 0) muestras = strtol(v, NULL, 10);
            else if (strcmp(a, "--binarios") == 0) binarios = v;
            else if (strcmp(a, "--medir-watchdog") == 0) ruta_wd = v;
            else if (strcmp(a, "--medir-irq") == 0) ruta_irq = v;
            else if (strcmp(a, "--ram-final") == 0) ram_final = v;
            else if (strcmp(a, "--png") == 0) png_dir = v;
            else if (strcmp(a, "--cada") == 0) png_cada = strtol(v, NULL, 10);
            else if (strcmp(a, "--wav") == 0) wav = v;
            else return uso();
            i++;
        } else if (!carpeta) carpeta = a;
        else return uso();
    }
    if (!carpeta == !imagen || frames <= 0 || png_cada < 1) return uso();
    if (png_dir && (imagen || modo == MODO_VALIDATE)) {
        fprintf(stderr, "--png necesita los gráficos de un set y no va con --imagen ni con --mode validate\n");
        return 2;
    }
    if (modo != MODO_INTERP && (traza || pila)) { fprintf(stderr, "--trace y --pila son del intérprete\n"); return 2; }
    if (modo == MODO_VALIDATE && (volcado || ruta_wd || ruta_irq || binarios || wav)) {
        fprintf(stderr, "--dump-frames, --binarios, --medir-irq, --medir-watchdog y --wav no van con --mode validate\n");
        return 2;
    }
#ifndef XMEN_CON_RECOMP
    if (modo != MODO_INTERP) {
        fprintf(stderr, "este xmenrun no trae el código recompilado (compila con -DXMEN_ROMS=...)\n");
        return 2;
    }
#else
    if (modo != MODO_INTERP && !imagen && strcmp(set, XMEN_SET_RECOMP) != 0) {
        fprintf(stderr, "este xmenrun trae el código recompilado de %s, no de %s\n", XMEN_SET_RECOMP, set);
        return 2;
    }
#endif

    char err[512];
    if (imagen ? xmen_cargar_imagen(&g, imagen, err, sizeof err) : xmen_cargar_set(&g, carpeta, set, err, sizeof err)) {
        fprintf(stderr, "%s\n", err);
        return 1;
    }
    u8 nv[XM_NV_TAM + 1];
    if (nvram && leer_nvram(nvram, nv)) return 1;
    static u32 trazado[XM_ROM_TAM / 2];
    if (traza) g.trace = trazado;
    xmen_encender(&g, nvram ? nv : NULL);
#ifdef XMEN_CON_RECOMP
    if (modo == MODO_VALIDATE) {
        if (imagen ? xmen_cargar_imagen(&g2, imagen, err, sizeof err) : xmen_cargar_set(&g2, carpeta, set, err, sizeof err)) {
            fprintf(stderr, "%s\n", err);
            return 1;
        }
        xmen_encender(&g2, nvram ? nv : NULL);
    }
#endif
    if (ruta_wd) {
        medida_wd = fopen(ruta_wd, "wb");
        if (!medida_wd) { fprintf(stderr, "no se pudo crear %s\n", ruta_wd); return 1; }
        g.al_tocar_wd = al_tocar_wd;
    }
    if (ruta_irq) {
        medida_irq = fopen(ruta_irq, "wb");
        if (!medida_irq) { fprintf(stderr, "no se pudo crear %s\n", ruta_irq); return 1; }
        g.al_leer_vector = al_leer_vector;
    }
    if (binarios) xmen_oraculo_binarios(binarios);
    if (wav) {
        wav_f = fopen(wav, "wb");
        if (!wav_f || wav_cabecera()) { fprintf(stderr, "no se pudo crear %s\n", wav); return 1; }
    }
    if (volcado && xmen_oraculo_abrir(&g, volcado, imagen ? "imagen" : set, (u64)muestras)) {
        fprintf(stderr, "no se pudo crear %s\n", volcado);
        return 1;
    }

#ifdef XMEN_CON_RECOMP
    if (modo != MODO_INTERP) metrica_reiniciar(modo == MODO_VALIDATE ? &g2 : &g);
#endif

    long k;
    for (k = 0; k < frames && !g.cpu.halted && !xmen_oraculo_hecho(); k++) {
        if (!sin_entrada) entrada(&g, k, seed);
        if (modo == MODO_INTERP) {
            if (pila) cuadro_con_pila();
            else xmen_cuadro(&g);
        }
#ifdef XMEN_CON_RECOMP
        else if (modo == MODO_RECOMP) xmen_cuadro_nativo(&g);
        else {
            if (!sin_entrada) entrada(&g2, k, seed);
            xmen_cuadro(&g);
            xmen_cuadro_nativo(&g2);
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
    }
    xmen_oraculo_cerrar();
    if (wav_f) {
        const int mal = wav_cabecera();
        if (fclose(wav_f) || mal) { fprintf(stderr, "no se pudo escribir %s\n", wav); return 1; }
    }
    if (medida_wd) fclose(medida_wd);
    if (medida_irq) fclose(medida_irq);

    printf("%s: %ld fotogramas, %llu ciclos, PC=%06X SR=%04X%s\n", imagen ? "imagen" : set, k, (unsigned long long)g.cyc,
           g.cpu.pc & 0xFFFFFFu, m68k_get_sr(&g.cpu), g.cpu.halted ? " (detenido)" : "");
    printf("IRQ: nivel 3 %lu, nivel 5 %lu; reinicios del perro guardián: %lu; sin dispositivo: %lu (último %06X)\n",
           (unsigned long)g.irq_por_nivel[3], (unsigned long)g.irq_por_nivel[5], (unsigned long)g.wd_reinicios,
           (unsigned long)g.unmapped, (unsigned)g.ult_sin_dispositivo);
    for (int v = 0; v < VEC_COUNT; v++)
        if (g.exc_count[v] && v != VEC_AUTO1 + 2 && v != VEC_AUTO1 + 4)
            printf("excepciones del vector %d: %lu\n", v, (unsigned long)g.exc_count[v]);
    if (pila)
        printf("pilas: supervisor %06X-%06X, usuario %06X-%06X\n", (unsigned)min_ssp, (unsigned)max_ssp, (unsigned)min_usp,
               (unsigned)max_usp);
    if (ram_final) {
        FILE *f = fopen(ram_final, "wb");
        if (!f) { fprintf(stderr, "no se pudo crear %s\n", ram_final); return 1; }
        fwrite(g.ram, 1, sizeof g.ram, f);
        fclose(f);
    }
    if (traza && escribir_traza(traza, trazado)) return 1;
    int bien = !g.cpu.halted && !png_mal;
#ifdef XMEN_CON_RECOMP
    if (modo == MODO_VALIDATE && bien)
        printf("sin diferencias en %ld fotogramas entre el intérprete y el código recompilado: registros, memorias, chips y "
               "ciclos iguales\n", k);
    if (modo != MODO_INTERP && !criterio_g3(modo == MODO_VALIDATE ? &g2 : &g)) bien = 0;
#endif
    return bien ? 0 : 1;
}
