/*
 * Corre un juego de CPS1 sin ventana, con el intérprete (G2), con el código recompilado (G3) o con los dos a la vez, y escribe
 * el volcado por cuadro del oráculo. Cada juego lo compila con su tabla de sets (sf2run, sf2cerun...). Mismo papel que
 * tmnt2run en TMNT2.
 *
 *   <juego>run CARPETA [--set NOMBRE] [--mode interp|recomp|validate] [--frames N] [--seed S] [--sin-entrada]
 *                      [--trace ARCHIVO] [--dump-frames ARCHIVO] [--dump-samples N] [--binarios CARPETA] [--medir-irq ARCHIVO]
 *                      [--png CARPETA [--cada N]] [--wav ARCHIVO] [--pelear | --avanzar [--jugadores N]]
 *                      [--ram-final ARCHIVO] [--anotar-ram DIR] [--estado-cargar ARCHIVO] [--estado-guardar ARCHIVO]
 *   <juego>run --imagen ARCHIVO ...   (una imagen cruda del programa en vez de CARPETA, sin ROM de ningún juego)
 *
 * CARPETA es la del set padre; los clones, en CARPETA/<clon>/. La entrada de prueba es la de la ficha (la misma de
 * mame/volcado_cuadros.lua): moneda 1 en los fotogramas 100-102 de cada 500, Start 1 en los 130-132 y P1 con una dirección o
 * un botón distinto cada 40 fotogramas, pulsado 8. --seed S cambia la secuencia de P1 (la de la ficha, la que se compara con
 * MAME, es la semilla 1, la de por defecto). --frames son fotogramas de vídeo; --dump-samples, entradas a la IRQ.
 *
 * --avanzar juega de verdad (G6; la de MAME está en mame/avanzar.lua) con 1 o 2 jugadores (--jugadores N). --anotar-ram DIR
 * escribe cada cambio de un byte de la RAM de trabajo (en ffight, FF80C1 es el número de nivel).
 *
 * --estado-guardar ARCHIVO guarda el estado de la placa (cps1_estado.h) al terminar, y --estado-cargar ARCHIVO sigue desde
 * uno: --frames es entonces el fotograma en el que acaba, no cuántos corre. Al guardar no se completa el audio del último
 * cuadro, que sale en la corrida que cargue: el WAV de antes más el de después es el de una corrida entera.
 *
 *   --mode interp    el intérprete del 68000 (por defecto); con --trace ARCHIVO escribe la traza de código (BB:DDDDDD por
 *                     instrucción de ROM ejecutada) para <juego>recomp --trace
 *   --mode recomp     el código generado por <juego>recomp; da la métrica y el criterio de G3 (0 instrucciones interpretadas).
 *                     Solo está en un <juego>run compilado con el código generado de ese set (CPS1_ROMS en CMake)
 *   --mode validate   los dos a la vez, fotograma a fotograma: se detiene en la primera diferencia (registros, memorias,
 *                     registros de la placa, tiempo y ciclos)
 *
 * --png CARPETA guarda la imagen cada N fotogramas (--cada N, 250) como cuadro_<k + 1>.png, de 384 x 224: la que hay al
 * terminar el fotograma k, que es la captura k de mame/captura.lua (se compara con tools/oraculo/oraculo.py imagenes). La
 * carpeta debe existir.
 *
 * --pelear cambia la entrada de la ficha por una que juega de verdad (G6; la de `MAME_ENTRADA=pelear` en
 * mame/entrada.lua): con --jugadores 2 entra también el segundo. --seed cambia sus tiempos, y con ellos la partida.
 * --ram-final ARCHIVO guarda al terminar los 64 KB de la RAM de trabajo (0xFF0000-0xFFFFFF).
 *
 * --wav ARCHIVO guarda el audio (G5): 16 bits, 48000 Hz, el altavoz mono en los dos canales. Se compara con el de MAME
 * (`mame -wavwrite`).
 *
 * --binarios CARPETA escribe además la RAM, la RAM de vídeo y la RAM del Z80 enteras de cada muestra (el MAME_BINARIOS=1 de
 * volcado_cuadros.lua), para ver qué bytes se separan de MAME. --medir-irq ARCHIVO anota el ciclo y el PC con que el 68000
 * empieza a atender cada IRQ (G2.2; mame/medir_irq.lua anota lo mismo).
 */
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cps1_es.h"
#include "cps1_estado.h"
#include "cps1_load.h"
#include "cps1_oraculo.h"
#include "cps1_placa.h"
#include "cps1_sonido.h"
#include "cps1_video.h"
#include "png.h"
#ifdef CPS1_CON_RECOMP
#include "cps1_recomp.h"
#endif

enum { MODO_INTERP, MODO_RECOMP, MODO_VALIDATE };

static Cps1 g;          /* 4,5 MB: no cabe en la pila */
#ifdef CPS1_CON_RECOMP
static Cps1 g2;         /* el código recompilado, con --mode validate (g es el intérprete) */
#endif

static FILE *medida_irq;
static long entradas;
static void gancho_irq(Cps1 *p, int nivel)
{
    if (medida_irq && nivel == 2) fprintf(medida_irq, "%ld %" PRIu64 " %06x\n", ++entradas, p->cyc,
                                          (unsigned)(p->cpu.pc & 0xFFFFFFu));
}

/* Dibuja lo que hay al terminar el fotograma k y lo guarda como cuadro_<k + 1>.png. 0 si va bien */
static int guardar_png(const char *carpeta, const Cps1 *p, Cps1Imagen *im, long k)
{
    char ruta[1200];
    cps1_video_dibujar(p, im);
    snprintf(ruta, sizeof ruta, "%s/cuadro_%05ld.png", carpeta, k + 1);
    if (!png_escribir_rgb(ruta, im->rgb, CPS1_ANCHO, CPS1_ALTO)) return 0;
    fprintf(stderr, "no se pudo escribir %s\n", ruta);
    return 1;
}

/* --wav: WAV estéreo de 16 bits a CPS1_AUD_HZ */
static FILE *wav_f;
static u32 wav_muestras;

static void wav_u32(u8 *p, u32 v) { p[0] = (u8)v; p[1] = (u8)(v >> 8); p[2] = (u8)(v >> 16); p[3] = (u8)(v >> 24); }

static void wav_cabecera(u8 h[44], u32 muestras)
{
    memcpy(h, "RIFF\0\0\0\0WAVEfmt \x10\0\0\0\x01\0\x02\0", 24);
    wav_u32(h + 4, 36u + muestras * 4u);
    wav_u32(h + 24, CPS1_AUD_HZ);
    wav_u32(h + 28, CPS1_AUD_HZ * 4u);
    memcpy(h + 32, "\x04\0\x10\0data", 8);
    wav_u32(h + 40, muestras * 4u);
}

static void wav_vaciar(Cps1 *p)
{
    int16_t m[2 * 1024];
    size_t n;
    while (wav_f && (n = cps1_sonido_audio(p, m, 1024)) > 0) {
        u8 b[4 * 1024];
        for (size_t i = 0; i < 2 * n; i++) {
            b[2 * i] = (u8)m[i];
            b[2 * i + 1] = (u8)((u16)m[i] >> 8);
        }
        fwrite(b, 4, n, wav_f);
        wav_muestras += (u32)n;
    }
}

/* 0 si va bien */
static int wav_cerrar(void)
{
    if (!wav_f) return 0;
    u8 h[44];
    wav_cabecera(h, wav_muestras);
    int mal = fseek(wav_f, 0, SEEK_SET) || fwrite(h, 1, sizeof h, wav_f) != sizeof h;
    mal |= ferror(wav_f) != 0;
    mal |= fclose(wav_f) != 0;
    wav_f = NULL;
    return mal;
}

/* La entrada de prueba en el fotograma k (la repite volcado_cuadros.lua) */
static void entrada(Cps1 *p, long k, unsigned seed)
{
    static const u16 TECLAS[10] = { CPS1_DER, CPS1_IZQ, CPS1_ABA, CPS1_ARR, CPS1_B1, CPS1_B2, CPS1_B3, CPS1_B4, CPS1_B5,
                                    CPS1_B6 };
    cps1_pulsar_monedas(p, 1, k % 500 >= 100 && k % 500 < 103);
    cps1_pulsar(p, 0, CPS1_START, k % 500 >= 130 && k % 500 < 133);
    cps1_pulsar(p, 0, 0x3FF, 0);
    if (k % 40 < 8) cps1_pulsar(p, 0, TECLAS[((unsigned)(k / 40) * 7u + seed) % 10u], 1);
}

/* --pelear: la entrada con que se juega de verdad (G6; la repite mame/entrada.lua). Cada ciclo de 500 fotogramas, cada jugador
 * mete su moneda y pulsa Start (así entra y continúa) y, por si está eligiendo luchador, mueve el cursor un lugar (P1 queda en
 * E. Honda en los SF2 y en Chun-Li en sfzch); el resto del tiempo pulsa golpes sin parar (P1 solo el puñetazo flojo, con el que
 * E. Honda suelta su ráfaga; P2 va pasando por los seis botones), se acerca y se aleja, y salta de vez en cuando. El jugador 2
 * va diez fotogramas detrás */
static void entrada_pelear(Cps1 *p, long k, unsigned seed, int n_jug)
{
    static const u16 GOLPES[9] = { CPS1_B1, CPS1_B1, CPS1_B2, CPS1_B1, CPS1_B3, CPS1_B4, CPS1_B1, CPS1_B5, CPS1_B6 };
    long c = k % 500;
    cps1_pulsar_monedas(p, (u8)((1u << n_jug) - 1u), c >= 100 && c < 103);
    for (int j = 0; j < n_jug; j++) {
        long f = k + 41L * j + 7L * ((long)seed - 1), s = c - 10L * j;
        u16 m = 0;
        if (s >= 130 && s < 133) m |= CPS1_START;
        if (c >= 150 && c < 290) {       /* la selección aparece de 70 a 100 fotogramas después de Start */
            if (c >= 240 && c < 243) m |= j ? CPS1_IZQ : CPS1_DER;
        } else {
            if (f % 4 < 2) m |= j ? GOLPES[f / 300 % 9] : CPS1_B1;
            if (c < 133 || c >= 360) {
                if (f % 120 < 30) m |= j ? CPS1_IZQ : CPS1_DER;
                if (f % 600 < 8) m |= CPS1_ARR;
            }
        }
        cps1_pulsar(p, j, 0x7FF, 0);
        cps1_pulsar(p, j, m, 1);
    }
}

/* --avanzar: la entrada con que se juega de verdad un juego de caminar y pegar (G6; la repite mame/avanzar.lua). Cada jugador
 * repite tramos de 200 fotogramas: camina a la derecha, pega, se vuelve a la izquierda y pega (golpear frena, así que caminar
 * y pegar no se mezclan), sube o baja para alcanzar a los enemigos y salta de vez en cuando. Moneda cada 250 fotogramas y
 * Start cada 60 (además del 120-132 de cada 500): así toma el «continue» antes de que se agote la cuenta atrás, que los golpes
 * aceleran. El jugador 2 va 137 fotogramas desfasado */
static void entrada_avanzar(Cps1 *p, long k, unsigned seed, int n_jug)
{
    cps1_pulsar_monedas(p, (u8)((1u << n_jug) - 1u), k % 250 >= 100 && k % 250 < 103);
    for (int j = 0; j < n_jug; j++) {
        const long f = k + 137L * j + 97L * ((long)seed - 1), c = k % 500, t = f % 200, v = f / 200 % 4;
        u16 m = 0;
        if ((c >= 120 && c < 133) || (k + 30L * j) % 60 < 3) m |= CPS1_START;
        if (t < 90) m |= CPS1_DER;
        else if (t >= 150 && t < 170) m |= CPS1_IZQ;
        else if (f % 8 < 3) m |= CPS1_B1;
        if (t < 30 && v < 2) m |= v ? CPS1_ARR : CPS1_ABA;
        if (f % 900 >= 450 && f % 900 < 453) m |= CPS1_B2;
        cps1_pulsar(p, j, 0x7FF, 0);
        cps1_pulsar(p, j, m, 1);
    }
}

enum { ENTRADA_FICHA, ENTRADA_PELEAR, ENTRADA_AVANZAR };

/* La entrada del fotograma k según las opciones */
static void entrada_de(Cps1 *p, long k, unsigned seed, int forma, int n_jug)
{
    if (forma == ENTRADA_PELEAR) entrada_pelear(p, k, seed, n_jug);
    else if (forma == ENTRADA_AVANZAR) entrada_avanzar(p, k, seed, n_jug);
    else entrada(p, k, seed);
}

/* Las entradas del cuadro siguiente, para una lectura que ya lo ha cruzado (Cps1.al_cruzar_cuadro) */
static struct { long k; unsigned seed; int forma, n_jug; } siguiente;

static void poner_las_siguientes(Cps1 *p)
{
    entrada_de(p, siguiente.k, siguiente.seed, siguiente.forma, siguiente.n_jug);
}

/* --anotar-ram DIR: dice en qué fotograma cambia un byte de la RAM de trabajo (para saber, por ejemplo, en qué nivel va) */
static void anotar_ram(const Cps1 *p, long dir, int *antes, long k)
{
    const int ahora = p->ram[dir - 0xFF0000L];
    if (ahora != *antes && *antes >= 0) printf("ram %06lx: fotograma %ld: %02x -> %02x\n", dir, k, (unsigned)*antes, (unsigned)ahora);
    *antes = ahora;
}

#ifdef CPS1_CON_RECOMP
/* Lo que tiene que ser igual en las dos corridas, fotograma a fotograma. NULL si lo es; si no, qué difiere */
static const char *comparar(const Cps1 *a, const Cps1 *b)
{
    if (a->cyc != b->cyc) return "ciclos";
    if (memcmp(a->cpu.d, b->cpu.d, sizeof a->cpu.d) || memcmp(a->cpu.a, b->cpu.a, sizeof a->cpu.a) || a->cpu.osp != b->cpu.osp)
        return "registros";
    if (a->cpu.pc != b->cpu.pc || m68k_get_sr(&a->cpu) != m68k_get_sr(&b->cpu)) return "PC o SR";
    if (a->cpu.ipl != b->cpu.ipl || a->cpu.stopped != b->cpu.stopped || a->cpu.halted != b->cpu.halted)
        return "IRQ pendiente o CPU detenido";
    if (memcmp(a->ram, b->ram, sizeof a->ram)) return "RAM de trabajo";
    if (memcmp(a->vram, b->vram, sizeof a->vram)) return "RAM de vídeo";
    if (a->ext && memcmp(a->ext, b->ext, CPS1_EXT_TAM + CPS1_EXT2_TAM)) return "RAM extra";
    if (memcmp(a->cps_a, b->cps_a, sizeof a->cps_a) || memcmp(a->cps_b, b->cps_b, sizeof a->cps_b))
        return "registros CPS-A o CPS-B";
    if (memcmp(a->latch, b->latch, sizeof a->latch) || a->ctl_monedas != b->ctl_monedas) return "latches de sonido o monedas";
    if (a->cuadro_ini != b->cuadro_ini || a->cuadros != b->cuadros || a->ins_ini != b->ins_ini || a->ins_op != b->ins_op ||
        a->irq_hasta != b->irq_hasta || a->vblank_pendiente != b->vblank_pendiente)
        return "tiempo o punto de la IRQ";
    if (a->est_irq != b->est_irq || a->est_irq_ack != b->est_irq_ack) return "IRQ pedidas o atendidas";
    if (a->unmapped != b->unmapped || a->ult_sin_dispositivo != b->ult_sin_dispositivo ||
        memcmp(a->exc_count, b->exc_count, sizeof a->exc_count))
        return "accesos sin dispositivo o excepciones";
    if (a->son && b->son) {
        const Cps1Sonido *x = a->son, *y = b->son;
        if (x->zreloj != y->zreloj || x->z80.pc != y->z80.pc || x->z80.sp != y->z80.sp || x->ym_n != y->ym_n ||
            x->oki_n != y->oki_n || x->aud_n != y->aud_n || memcmp(x->zram, y->zram, sizeof x->zram) ||
            memcmp(x->salida, y->salida, sizeof x->salida))
            return "sonido";
    }
    return NULL;
}

/* La métrica y el criterio de G3 (docs/ALTA-JUEGO.md): ninguna instrucción del 68000 fuera del código generado */
static int criterio_g3(const Cps1 *p)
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

/* El set (o la imagen cruda) cargado y la placa encendida. 0 si va bien */
static int cargar(Cps1 *p, const char *carpeta, const char *set, const char *imagen)
{
    char err[1200];
    if (imagen) {
        if (cps1_cargar_imagen(p, imagen, err, sizeof err)) { fprintf(stderr, "%s\n", err); return 1; }
        p->placa = cps1_es_placa(cps1_juego.id);       /* la E/S del set padre */
        p->linea = 64u * (u32)cps1_juego.mhz;
    } else if (cps1_cargar_set(p, &cps1_juego, carpeta, set, err, sizeof err)) {
        fprintf(stderr, "%s\n", err);
        return 1;
    }
    cps1_encender(p, set);
    return 0;
}

/* La traza de código del intérprete: una línea «BB:DDDDDD» por instrucción de ROM que ejecutó (BB, la ventana de 512 KB) */
static int escribir_traza(const char *ruta, const u32 *t)
{
    FILE *f = fopen(ruta, "w");
    if (!f) { fprintf(stderr, "no se pudo escribir %s\n", ruta); return 1; }
    size_t n = 0;
    for (size_t i = 0; i < CPS1_PROG_TAM / 2; i++)
        if (t[i] & 0x80000000u) {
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
    fprintf(stderr, "uso: %srun CARPETA [--set S] [--mode interp|recomp|validate] [--frames N] [--seed S] [--sin-entrada]\n"
                    "       [--trace ARCHIVO] [--dump-frames ARCHIVO] [--dump-samples N] [--binarios CARPETA] [--medir-irq ARCHIVO]\n"
                    "       [--png CARPETA [--cada N]] [--wav ARCHIVO] [--pelear | --avanzar [--jugadores N]]\n"
                    "       [--ram-final ARCHIVO] [--anotar-ram DIR] [--estado-cargar ARCHIVO] [--estado-guardar ARCHIVO]\n"
                    "     %srun --imagen ARCHIVO ...   (una imagen cruda del programa en vez de CARPETA)\n",
            cps1_juego.id, cps1_juego.id);
    return 2;
}

int main(int argc, char **argv)
{
    const char *carpeta = NULL, *set = NULL, *dump = NULL, *binarios = NULL, *medir = NULL, *imagen = NULL, *traza = NULL;
    const char *png_dir = NULL, *wav = NULL, *ram_final = NULL, *estado_cargar = NULL, *estado_guardar = NULL;
    long frames = -1, muestras = 0, png_cada = 250;
    unsigned seed = 1;
    int sin_entrada = 0, modo = MODO_INTERP, pelear = 0, avanzar = 0, n_jug = 1, anotado = -1;
    long anotar = -1;

    for (int i = 1; i < argc; i++) {
        const char *a = argv[i];
        if (strcmp(a, "--sin-entrada") == 0) sin_entrada = 1;
        else if (strcmp(a, "--pelear") == 0) pelear = 1;
        else if (strcmp(a, "--avanzar") == 0) avanzar = 1;
        else if (strcmp(a, "--jugadores") == 0 && i + 1 < argc) n_jug = (int)strtol(argv[++i], NULL, 10);
        else if (strcmp(a, "--anotar-ram") == 0 && i + 1 < argc) anotar = strtol(argv[++i], NULL, 16);
        else if (strcmp(a, "--set") == 0 && i + 1 < argc) set = argv[++i];
        else if (strcmp(a, "--imagen") == 0 && i + 1 < argc) imagen = argv[++i];
        else if (strcmp(a, "--mode") == 0 && i + 1 < argc) {
            const char *m = argv[++i];
            if (strcmp(m, "interp") == 0) modo = MODO_INTERP;
            else if (strcmp(m, "recomp") == 0) modo = MODO_RECOMP;
            else if (strcmp(m, "validate") == 0) modo = MODO_VALIDATE;
            else return uso();
        }
        else if (strcmp(a, "--frames") == 0 && i + 1 < argc) frames = strtol(argv[++i], NULL, 10);
        else if (strcmp(a, "--seed") == 0 && i + 1 < argc) seed = (unsigned)strtoul(argv[++i], NULL, 10);
        else if (strcmp(a, "--trace") == 0 && i + 1 < argc) traza = argv[++i];
        else if (strcmp(a, "--dump-frames") == 0 && i + 1 < argc) dump = argv[++i];
        else if (strcmp(a, "--dump-samples") == 0 && i + 1 < argc) muestras = strtol(argv[++i], NULL, 10);
        else if (strcmp(a, "--binarios") == 0 && i + 1 < argc) binarios = argv[++i];
        else if (strcmp(a, "--medir-irq") == 0 && i + 1 < argc) medir = argv[++i];
        else if (strcmp(a, "--png") == 0 && i + 1 < argc) png_dir = argv[++i];
        else if (strcmp(a, "--cada") == 0 && i + 1 < argc) png_cada = strtol(argv[++i], NULL, 10);
        else if (strcmp(a, "--wav") == 0 && i + 1 < argc) wav = argv[++i];
        else if (strcmp(a, "--ram-final") == 0 && i + 1 < argc) ram_final = argv[++i];
        else if (strcmp(a, "--estado-cargar") == 0 && i + 1 < argc) estado_cargar = argv[++i];
        else if (strcmp(a, "--estado-guardar") == 0 && i + 1 < argc) estado_guardar = argv[++i];
        else if (a[0] != '-' && !carpeta) carpeta = a;
        else return uso();
    }
    if ((!carpeta) == (!imagen)) return uso();
    if (!set) set = imagen ? "imagen" : cps1_juego.id;
    if (binarios && !dump) { fprintf(stderr, "--binarios va con --dump-frames\n"); return 2; }
    if (traza && modo != MODO_INTERP) { fprintf(stderr, "--trace es del intérprete (--mode interp)\n"); return 2; }
    if ((dump || medir) && modo == MODO_VALIDATE) {
        fprintf(stderr, "--dump-frames y --medir-irq no van con --mode validate: usa interp y recomp por separado\n");
        return 2;
    }
    if (png_cada < 1) return uso();
    if (n_jug < 1 || n_jug > CPS1_JUGADORES) { fprintf(stderr, "--jugadores va de 1 a %d\n", CPS1_JUGADORES); return 2; }
    if (n_jug > 1 && !pelear && !avanzar) {
        fprintf(stderr, "--jugadores necesita --pelear o --avanzar (la entrada de la ficha es la de P1)\n");
        return 2;
    }
    if ((pelear && avanzar) || ((pelear || avanzar) && sin_entrada)) return uso();
    if (anotar >= 0 && (anotar < 0xFF0000 || anotar > 0xFFFFFF)) { fprintf(stderr, "--anotar-ram va de FF0000 a FFFFFF\n"); return 2; }
    if (png_dir && (imagen || modo == MODO_VALIDATE)) {
        fprintf(stderr, "--png necesita los gráficos de un set y no va con --imagen ni con --mode validate\n");
        return 2;
    }
    if (wav && (imagen || modo == MODO_VALIDATE)) {
        fprintf(stderr, "--wav necesita el sonido de un set y no va con --imagen ni con --mode validate\n");
        return 2;
    }
    if (frames < 0) frames = muestras > 0 ? 4 * muestras + 1000 : 600;      /* al arrancar hay fotogramas sin IRQ */
#ifndef CPS1_CON_RECOMP
    if (modo != MODO_INTERP) {
        fprintf(stderr, "este %srun no trae el código recompilado (compila con -DCPS1_ROMS=...)\n", cps1_juego.id);
        return 1;
    }
#else
    if (modo == MODO_RECOMP && !imagen && strcmp(set, CPS1_SET_RECOMP) != 0) {
        fprintf(stderr, "este %srun lleva el código de %s, no el de %s\n", cps1_juego.id, CPS1_SET_RECOMP, set);
        return 1;
    }
#endif

    if (cargar(&g, carpeta, set, imagen)) return 1;
#ifdef CPS1_CON_RECOMP
    if (modo == MODO_VALIDATE && cargar(&g2, carpeta, set, imagen)) return 1;
#endif
    if (medir) {
        medida_irq = fopen(medir, "wb");
        if (!medida_irq) { fprintf(stderr, "no se pudo escribir %s\n", medir); return 1; }
        g.al_atender = gancho_irq;
    }
    Cps1Imagen *im = NULL;
    if (png_dir) {
        im = cps1_imagen_crear(&g);
        if (!im) { fprintf(stderr, "sin memoria para la imagen\n"); return 1; }
    }
    int png_mal = 0;
    if (wav) {
        u8 h[44];
        wav_cabecera(h, 0);
        wav_f = fopen(wav, "wb");
        if (!wav_f || fwrite(h, 1, sizeof h, wav_f) != sizeof h) {
            fprintf(stderr, "no se pudo escribir %s\n", wav);
            return 1;
        }
    }
    if (dump) {
        if (cps1_oraculo_abrir(&g, dump, cps1_juego.id, set, (uint64_t)(muestras > 0 ? muestras : 0))) {
            fprintf(stderr, "no se pudo escribir %s\n", dump);
            return 1;
        }
        cps1_oraculo_binarios(binarios);
    }
    u32 *t = NULL;
    if (traza) {
        t = calloc(CPS1_PROG_TAM / 2, sizeof *t);
        if (!t) { fprintf(stderr, "sin memoria\n"); return 1; }
        g.trace = t;
    }
#ifdef CPS1_CON_RECOMP
    if (modo != MODO_INTERP) metrica_reiniciar(modo == MODO_VALIDATE ? &g2 : &g);
#endif

    if (estado_cargar) {
        char err[1200];
        if (cps1_estado_cargar(&g, estado_cargar, err, sizeof err)) { fprintf(stderr, "%s\n", err); return 1; }
        if (g.son) g.son->aud_leidas = g.son->aud_n;        /* el WAV empieza en este punto */
#ifdef CPS1_CON_RECOMP
        if (modo == MODO_VALIDATE) {
            if (cps1_estado_cargar(&g2, estado_cargar, err, sizeof err)) { fprintf(stderr, "%s\n", err); return 1; }
            if (g2.son) g2.son->aud_leidas = g2.son->aud_n;
        }
#endif
    }

    const int forma = pelear ? ENTRADA_PELEAR : avanzar ? ENTRADA_AVANZAR : ENTRADA_FICHA;
    siguiente.seed = seed;
    siguiente.forma = forma;
    siguiente.n_jug = n_jug;
    if (!sin_entrada) {
        g.al_cruzar_cuadro = poner_las_siguientes;
#ifdef CPS1_CON_RECOMP
        g2.al_cruzar_cuadro = poner_las_siguientes;
#endif
    }

    long k;
    for (k = (long)g.cuadros; k < frames && !(dump && cps1_oraculo_hecho()); k++) {
        siguiente.k = k;
        /* MAME pone la entrada al terminar un fotograma y se ve desde el vblank siguiente: el cuadro k (que empieza en
         * ese vblank) lleva la del fotograma k - 1 */
        if (!sin_entrada && k > 0) entrada_de(&g, k - 1, seed, forma, n_jug);
        if (modo == MODO_INTERP) cps1_cuadro(&g);
#ifdef CPS1_CON_RECOMP
        else if (modo == MODO_RECOMP) cps1_cuadro_nativo(&g);
        else {
            if (!sin_entrada && k > 0) entrada_de(&g2, k - 1, seed, forma, n_jug);
            cps1_cuadro(&g);
            cps1_cuadro_nativo(&g2);
            const char *d = comparar(&g, &g2);
            if (d) {
                printf("DIFERENCIA en el fotograma %ld: %s (intérprete PC=%06x, recompilado PC=%06x)\n", k, d,
                       (unsigned)(g.cpu.pc & 0xFFFFFFu), (unsigned)(g2.cpu.pc & 0xFFFFFFu));
                return 1;
            }
        }
#endif
        if (anotar >= 0) anotar_ram(&g, anotar, &anotado, k);
        if (im && (k + 1) % png_cada == 0) png_mal |= guardar_png(png_dir, &g, im, k);
        wav_vaciar(&g);
        if (g.cpu.halted) break;
    }
    /* el sonido va un cuadro por detrás: se completa el último antes de cerrar el volcado y el WAV */
    if (estado_guardar) {
        char err[1200];
        wav_vaciar(&g);
        if (cps1_estado_guardar(&g, estado_guardar, err, sizeof err)) { fprintf(stderr, "%s\n", err); return 1; }
    } else if (!(dump && cps1_oraculo_hecho())) {
        cps1_sonido_hasta(&g, g.cuadros * CPS1_CICLOS_CUADRO(&g));
    }
    wav_vaciar(&g);
    if (wav_cerrar()) { fprintf(stderr, "no se pudo escribir %s\n", wav); return 1; }
    if (dump) cps1_oraculo_cerrar();
    if (medida_irq) fclose(medida_irq);
    if (t && escribir_traza(traza, t)) return 1;
    free(t);
    g.trace = NULL;
    cps1_imagen_liberar(im);
    if (ram_final) {
        FILE *f = fopen(ram_final, "wb");
        int mal = !f || fwrite(g.ram, 1, sizeof g.ram, f) != sizeof g.ram;
        if (f) mal |= fclose(f) != 0;
        if (mal) { fprintf(stderr, "no se pudo escribir %s\n", ram_final); return 1; }
    }

    uint32_t excepciones = 0;
    for (int i = 0; i < VEC_COUNT; i++)
        if (i != VEC_AUTO1 + 1 && !(i >= VEC_TRAP0 && i < VEC_TRAP0 + 16)) excepciones += g.exc_count[i];
    printf("cuadros=%" PRIu64 " ciclos=%" PRIu64 " pc=%06x irq=%u atendidas=%u otras_excepciones=%u sin_dispositivo=%u "
           "ultima=%06x detenido=%d\n", g.cuadros, g.cyc, (unsigned)(g.cpu.pc & 0xFFFFFFu), (unsigned)g.est_irq,
           (unsigned)g.est_irq_ack, (unsigned)excepciones, (unsigned)g.unmapped, (unsigned)g.ult_sin_dispositivo, g.cpu.halted);
    int bien = !g.cpu.halted && !excepciones && !png_mal;
#ifdef CPS1_CON_RECOMP
    if (modo == MODO_VALIDATE)
        printf("sin diferencias en %" PRIu64 " fotogramas entre el intérprete y el código recompilado: registros, memorias, "
               "placa y ciclos iguales\n", g.cuadros);
    if (modo != MODO_INTERP && !criterio_g3(modo == MODO_VALIDATE ? &g2 : &g)) bien = 0;
    if (modo == MODO_VALIDATE) cps1_liberar(&g2);
#endif
    cps1_liberar(&g);
    return bien ? 0 : 1;
}
