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
 * --juego la cambia por una entrada al azar a partir del fotograma 810 y --avanzar por una que camina a la derecha atacando (con
 * ella se recorre el primer nivel, G6). --jugadores N (con --juego o --avanzar) mete N jugadores, cada uno con su moneda; el número no
 * puede pasar de los que tiene el set. En los sets con botón Start, las dos entradas lo usan. Todo está repetido en
 * mame/volcado_cuadros.lua para comparar con MAME. --nvram-salida ARCHIVO guarda al final los 128 bytes de la EEPROM, y
 * --ram-final ARCHIVO los 16 KB de la RAM de trabajo (en ella, 0x104095 es el número de nivel: 0 el primero, 1 el segundo).
 *
 * --estado-guardar ARCHIVO guarda el estado completo de la placa al terminar (tmnt2_estado.h), y --estado-cargar ARCHIVO lo carga
 * antes de empezar: la corrida sigue en el fotograma en que se guardó, hasta el fotograma N de --frames (que es un número de
 * fotograma, no cuántos más), con las mismas entradas que habría tenido sin cortar. --imagen ARCHIVO corre una imagen cruda del
 * programa del 68000 en vez de un set (sin Z80, muestras ni gráficos): es para probar sin las ROM de ningún juego.
 *
 *   --mode interp    el intérprete del 68000 (por defecto); con --trace ARCHIVO escribe la traza de código (BB:DDDDDD por
 *                     instrucción de ROM ejecutada) para tmnt2recomp --trace
 *   --mode recomp     el código generado por tmnt2recomp; da la métrica y el criterio de G3 (0 instrucciones interpretadas).
 *                     Solo está en un tmnt2run compilado con -DTMNT2_CON_RECOMP y con el código generado de ese set
 *   --mode validate   los dos a la vez, cuadro a cuadro: se detiene en la primera diferencia (registros, memorias, chips, ciclos)
 *
 * --png CARPETA guarda la imagen cada N fotogramas (--cada N, 250) como cuadro_<k + 1>.png, de 304 x 224 (la captura de
 * mame/captura.lua es la misma); --variantes fuerza, desde el fotograma 1500, 36 combinaciones de atenuado y sombra de 10 fotogramas
 * (mame/variantes.lua hace lo mismo en MAME). --forzar-wd K hace que el watchdog caduque en el cuadro K (en las dos máquinas con
 * validate): la prueba del reinicio, que en una corrida normal no pasa. --dump-frames escribe el volcado (formato v1,
 * docs/ORACULO.md; con --mode interp o recomp) y --dump-samples N lo corta tras N entradas a la IRQ. --binarios CARPETA escribe además la RAM entera de cada muestra (el MAME_BINARIOS=1 de volcado_cuadros.lua),
 * para ver qué bytes se separan de MAME. --medir-watchdog ARCHIVO anota el ciclo y el PC de cada toque al watchdog, para medir los
 * ciclos contra MAME (G2.2); --medir-irq ARCHIVO, el ciclo en que el 68000 empieza a atender cada IRQ de nivel 4.
 * --wav ARCHIVO guarda el audio (YM2151 y K053260 mezclados como en MAME, estéreo de 16 bits a 55930 Hz; G5); se compara con el de
 * MAME (`mame -wavwrite`) con `oraculo.py audio`.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "tmnt2_estado.h"
#include "tmnt2_io.h"
#include "tmnt2_load.h"
#include "tmnt2_oraculo.h"
#include "tmnt2_placa.h"
#include "tmnt2_sonido.h"
#include "tmnt2_video.h"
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

/* --png: capturas de la imagen (G4). Un PNG cada png_cada fotogramas, sin compresión (bloques «stored» de zlib): suficiente para
 * compararlo con el de MAME con `oraculo.py imagenes` */
static const char *png_dir;
static long png_cada = 250;
static int variantes;               /* --variantes: del fotograma 1500, 36 combinaciones de atenuado y sombra de 10 fotogramas cada una */
static unsigned no_impl;            /* usos de funciones de vídeo sin dibujar */
static Tmnt2Video *vid;

static void png_trozo(FILE *f, const char *tipo, const u8 *datos, u32 n)
{
    u8 *b = malloc((size_t)n + 4);
    u8 cab[4] = { (u8)(n >> 24), (u8)(n >> 16), (u8)(n >> 8), (u8)n };
    memcpy(b, tipo, 4);
    if (n) memcpy(b + 4, datos, n);
    uint32_t crc = tmnt2_crc32(b, (size_t)n + 4);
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

/* Guarda un PNG cada png_cada fotogramas (el fotograma k ya corrió: es el cuadro_<k + 1>.png, y la captura k de mame/captura.lua) */
static void foto(long k)
{
    if (!png_dir || !vid || (k + 1) % png_cada) return;
    static u8 rgb[TMNT2_ANCHO * TMNT2_ALTO * 3];
    if (!tmnt2_video_dibujar(vid, rgb, &no_impl)) return;
    char ruta[1024];
    snprintf(ruta, sizeof ruta, "%s/cuadro_%05ld.png", png_dir, k + 1);
    if (escribir_png(ruta, rgb, TMNT2_ANCHO, TMNT2_ALTO)) fprintf(stderr, "no se pudo escribir %s\n", ruta);
    unsigned sombra, resalte, atenuado;
    tmnt2_video_estadistica(vid, &sombra, &resalte, &atenuado);
    printf("cuadro %ld: píxeles en sombra %u, en resalte %u, con atenuado %u\n", k + 1, sombra, resalte, atenuado);
}

/* --wav: el audio de cada cuadro, en un WAV estéreo de 16 bits a TMNT2_AUD_FRECUENCIA Hz (G5) */
static const char *wav_ruta;
static FILE *wav_f;
static u32 wav_muestras;

static void wav_u32(u8 *p, u32 v) { p[0] = (u8)v; p[1] = (u8)(v >> 8); p[2] = (u8)(v >> 16); p[3] = (u8)(v >> 24); }

/* Cabecera WAV de 44 bytes para `muestras` muestras estéreo de 16 bits */
static void wav_cabecera(u8 h[44], u32 muestras)
{
    memcpy(h, "RIFF\0\0\0\0WAVEfmt \x10\0\0\0\x01\0\x02\0", 24);
    wav_u32(h + 4, 36u + muestras * 4u);
    wav_u32(h + 24, TMNT2_AUD_FRECUENCIA);
    wav_u32(h + 28, TMNT2_AUD_FRECUENCIA * 4u);
    h[32] = 4; h[33] = 0; h[34] = 16; h[35] = 0;
    memcpy(h + 36, "data", 4);
    wav_u32(h + 40, muestras * 4u);
}

static int wav_abrir(void)
{
    if (!wav_ruta) return 0;
    wav_f = fopen(wav_ruta, "wb");
    if (!wav_f) { fprintf(stderr, "FALLA: no se pudo crear %s\n", wav_ruta); return 1; }
    u8 h[44];
    wav_cabecera(h, 0);
    fwrite(h, 1, sizeof h, wav_f);
    return 0;
}

/* Pasa al archivo el audio que generó el último cuadro */
static void wav_cuadro(Tmnt2 *p)
{
    if (!wav_f) return;
    int16_t buf[2 * 1024];
    size_t n;
    while ((n = tmnt2_audio_leer(p, buf, 1024)) > 0) {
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
    printf("audio: %u muestras (%.2f s) en %s\n", wav_muestras, (double)wav_muestras / TMNT2_AUD_FRECUENCIA, wav_ruta);
}

/* Combinaciones forzadas (--variantes); la misma tabla está en mame/variantes.lua */
static void forzar_variante(long cuadro)
{
    if (!variantes || !vid) return;
    long i = (cuadro - 1500) / 10;
    if (cuadro < 1500 || i >= 36) { tmnt2_video_forzar(vid, 0, 0, 0, 0, 0); return; }
    static const int en[3] = { 0x3E, 0x2E, 0x3D }, dv[3] = { 0, 3, 7 }, dc[2] = { 0x00, 0x10 };
    tmnt2_video_forzar(vid, 1, dv[(i / 3) % 3], dc[(i / 9) % 2], en[i % 3], (int)((i / 18) % 2));
}

/* --medir-escrituras: una línea «n ciclo pc dirección dato carriles» por cada escritura del 68000 a lo que dibuja la imagen (la paleta,
 * el K053244, el K053251, el K052109 y 0x1C0200 y 0x1C0300; mame/medir_escrituras.lua escribe lo mismo), para medir contra MAME
 * la fase de lo que se dibuja en el arranque */
static FILE *medida_esc;
static long escrituras_n;
static void gancho_escritura(Tmnt2 *p, u32 a, u16 dato, u16 lanes)
{
    int de_video = (a >= 0x140000u && a < 0x141000u) || (a >= 0x5A0000u && a < 0x5A0020u) || (a >= 0x5C0700u && a < 0x5C0720u) ||
                   (a >= 0x600000u && a < 0x604000u) || a == 0x1C0200u || a == 0x1C0300u;
    if (medida_esc && de_video)
        fprintf(medida_esc, "%ld %llu %06X %06X %04X %04X\n", ++escrituras_n, (unsigned long long)p->cyc,
                (unsigned)(p->cpu.pc & 0xFFFFFFu), (unsigned)a, (unsigned)dato, (unsigned)lanes);
}

static int uso(void)
{
    fprintf(stderr, "uso: tmnt2run CARPETA [--set NOMBRE] [--mode interp|recomp|validate] [--frames N] [--seed S] [--juego|--avanzar] "
                    "[--jugadores N] [--forzar-wd K] [--trace ARCHIVO] [--dump-frames ARCHIVO] [--dump-samples N] [--nvram ARCHIVO] "
                    "[--nvram-salida ARCHIVO] [--ram-final ARCHIVO] [--sin-entrada] [--png CARPETA [--cada N] [--variantes]] [--wav ARCHIVO] "
                    "[--estado-cargar ARCHIVO] [--estado-guardar ARCHIVO]\n"
                    "     tmnt2run --imagen ARCHIVO ...   (una imagen cruda del programa en vez de CARPETA; sin --png)\n");
    return 2;
}

/* Entradas al azar y de avance (las dos se repiten en mame/volcado_cuadros.lua). n_jug jugadores y sus monedas; `start` dice si
 * el set tiene botón Start (bit 7) */
enum { ENTRADA_FICHA, ENTRADA_AZAR, ENTRADA_AVANZAR };

/* --juego: el botón 1 (y Start, si lo hay) en los fotogramas 800-809 y, después, direcciones y botones al azar (un generador fijo
 * por semilla y jugador, que cambia cada 12 fotogramas). Sirve para que el código recompilado vea más entradas que la regla de la ficha */
static u8 entrada_azar(long k, unsigned seed, int j, int start)
{
    if (k >= 800 && k < 810) return (u8)(0x10 | (start ? 0x80 : 0));
    if (k < 810) return 0;
    u32 r = (u32)(k / 12) * 2654435761u + seed + (u32)j * 977u;
    r ^= r >> 15; r *= 2246822519u; r ^= r >> 13;
    u8 m = (u8)(1u << (r & 3));
    if (r & 0x100) m |= (u8)(1u << ((r >> 4) & 3));
    if (k % 6 < 3) m |= 0x10;
    if ((r >> 9) & 1 && k % 24 < 10) m |= 0x20;
    if (start && (r >> 12) & 1 && k % 300 < 5) m |= 0x80;
    return m;
}

/* --avanzar: camina a la derecha atacando sin parar, salta de vez en cuando, sube y baja por el piso, se vuelve un momento hacia
 * atrás y, con Start, lo pulsa a ratos (para continuar cuando se muere). Cada jugador va con su desfase. Es la entrada con que se
 * recorre el primer nivel (G6) */
static u8 entrada_avanzar(long k, unsigned seed, int j, int start)
{
    if (k >= 800 && k < 810) return (u8)(0x10 | (start ? 0x80 : 0));
    if (k < 810) return 0;
    long f = k + (long)j * 37 + ((long)seed - 1) * 11;
    u8 m = (f % 240 >= 200 && f % 240 < 220) ? 0x01 : 0x02;
    if (f % 8 < 4) m |= 0x10;
    if (f % 90 < 6) m |= 0x20;
    if (f / 45 % 4 == 1) m |= 0x04;
    else if (f / 45 % 4 == 3) m |= 0x08;
    if (start && f % 300 < 5) m |= 0x80;
    return m;
}

/* La entrada que ve el fotograma k. La de la ficha (la regla de mame/volcado_cuadros.lua: solo los seis bits que tiene el puerto P1
 * de MAME, y todo suelto al empezar cada fotograma; la semilla 1 es la de la ficha) es la de P1 sola */
static void entrada(Tmnt2 *p, long k, unsigned seed, int modo, int n_jug, int start)
{
    /* una moneda por jugador (monedas 1-4: bits 0-3); en un set de 2 jugadores las monedas 3 y 4 no hacen nada */
    tmnt2_pulsar_monedas(p, (u8)((1u << n_jug) - 1u), k % 500 >= 100 && k % 500 < 103);
    if (modo != ENTRADA_FICHA) {
        for (int j = 0; j < n_jug; j++) {
            tmnt2_pulsar(p, j, 0xFF, 0);
            tmnt2_pulsar(p, j, modo == ENTRADA_AZAR ? entrada_azar(k, seed, j, start) : entrada_avanzar(k, seed, j, start), 1);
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
    if (memcmp(a->k53245_buf, b->k53245_buf, sizeof a->k53245_buf)) return "búfer de sprites del K053245";
    if (memcmp(a->ram1c, b->ram1c, sizeof a->ram1c) || memcmp(a->prot, b->prot, sizeof a->prot) ||
        a->reg_1c0200 != b->reg_1c0200 || a->reg_1c0300 != b->reg_1c0300) return "E/S 0x1C0200-0x1C08FF";
    if (memcmp(&a->eeprom, &b->eeprom, sizeof a->eeprom)) return "EEPROM";
    if (memcmp(&a->z80, &b->z80, sizeof a->z80) || a->zreloj != b->zreloj || memcmp(a->zram, b->zram, sizeof a->zram)) return "Z80";
    if (memcmp(&a->opm, &b->opm, sizeof a->opm) || a->ym_dir != b->ym_dir || a->ym_estado != b->ym_estado ||
        a->ym_a_proximo != b->ym_a_proximo || a->ym_b_proximo != b->ym_b_proximo || a->ym_a_resto != b->ym_a_resto ||
        a->ym_b_resto != b->ym_b_resto || a->ym_ocupado_fin != b->ym_ocupado_fin) return "YM2151";
    if (memcmp(&a->k260, &b->k260, sizeof a->k260) || a->nmi_linea != b->nmi_linea || a->nmi_fin != b->nmi_fin ||
        a->k_disparo != b->k_disparo || a->k_proximo != b->k_proximo) return "K053260 o NMI del Z80";
    if (a->aud_n != b->aud_n || memcmp(a->aud_anillo, b->aud_anillo, sizeof a->aud_anillo)) return "audio";
    if (a->est_z80_nmi != b->est_z80_nmi || a->est_z80_irq != b->est_z80_irq || a->est_z80_irq_acep != b->est_z80_irq_acep ||
        a->est_z80_latch != b->est_z80_latch || a->est_z80_estado != b->est_z80_estado || a->est_z80_ym != b->est_z80_ym ||
        a->est_z80_sin_dispositivo != b->est_z80_sin_dispositivo || a->z80_ult_sin_dispositivo != b->z80_ult_sin_dispositivo)
        return "estadística del sonido";
    if (a->irq_k52109 != b->irq_k52109 || a->vblank_hecho != b->vblank_hecho || a->cuadro_ini != b->cuadro_ini ||
        a->wd_ultimo != b->wd_ultimo || a->cuadros != b->cuadros) return "tiempo o IRQ del K052109";
    if (a->est_irq != b->est_irq || a->est_irq_ack != b->est_irq_ack || a->est_wd_reset != b->est_wd_reset ||
        a->est_wd_toques != b->est_wd_toques || a->est_prot_escrituras != b->est_prot_escrituras ||
        a->est_prot_sprites != b->est_prot_sprites || a->est_prot_ignoradas != b->est_prot_ignoradas ||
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

/* La EEPROM de fábrica del set, o la de --nvram (con --imagen no hay EEPROM de fábrica: entra borrada). 0 si va bien */
static int cargar(Tmnt2 *p, const char *carpeta, const char *set, const char *imagen, const char *nvram, u8 eeprom[128])
{
    char err[512] = "";
    if (imagen) memset(eeprom, 0xFF, 128);
    if (imagen ? tmnt2_cargar_imagen(p, imagen, err, sizeof err) : tmnt2_cargar_set(p, carpeta, set, eeprom, err, sizeof err)) {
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
    const char *traza = NULL, *medir_esc = NULL, *nvram_salida = NULL, *ram_final = NULL;
    const char *imagen = NULL, *estado_cargar = NULL, *estado_guardar = NULL;
    long frames = 1800, dump_cuadros = 0, forzar_wd = -1;
    unsigned seed = 1;
    int sin_entrada = 0, modo = MODO_INTERP, juego = ENTRADA_FICHA, n_jug = 1;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--sin-entrada")) sin_entrada = 1;
        else if (!strcmp(argv[i], "--juego") && juego != ENTRADA_AVANZAR) juego = ENTRADA_AZAR;
        else if (!strcmp(argv[i], "--avanzar") && juego != ENTRADA_AZAR) juego = ENTRADA_AVANZAR;
        else if (!strcmp(argv[i], "--jugadores") && i + 1 < argc) n_jug = (int)strtol(argv[++i], NULL, 10);
        else if (!strcmp(argv[i], "--nvram-salida") && i + 1 < argc) nvram_salida = argv[++i];
        else if (!strcmp(argv[i], "--ram-final") && i + 1 < argc) ram_final = argv[++i];
        else if (!strcmp(argv[i], "--imagen") && i + 1 < argc) imagen = argv[++i];
        else if (!strcmp(argv[i], "--estado-cargar") && i + 1 < argc) estado_cargar = argv[++i];
        else if (!strcmp(argv[i], "--estado-guardar") && i + 1 < argc) estado_guardar = argv[++i];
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
        else if (!strcmp(argv[i], "--png") && i + 1 < argc) png_dir = argv[++i];
        else if (!strcmp(argv[i], "--cada") && i + 1 < argc) png_cada = strtol(argv[++i], NULL, 10);
        else if (!strcmp(argv[i], "--variantes")) variantes = 1;
        else if (!strcmp(argv[i], "--wav") && i + 1 < argc) wav_ruta = argv[++i];
        else if (!strcmp(argv[i], "--trace") && i + 1 < argc) traza = argv[++i];
        else if (!strcmp(argv[i], "--dump-frames") && i + 1 < argc) dump = argv[++i];
        else if (!strcmp(argv[i], "--dump-samples") && i + 1 < argc) dump_cuadros = strtol(argv[++i], NULL, 10);
        else if (!strcmp(argv[i], "--nvram") && i + 1 < argc) nvram = argv[++i];
        else if (!strcmp(argv[i], "--binarios") && i + 1 < argc) binarios = argv[++i];
        else if (!strcmp(argv[i], "--medir-watchdog") && i + 1 < argc) medir = argv[++i];
        else if (!strcmp(argv[i], "--medir-irq") && i + 1 < argc) medir_irq = argv[++i];
        else if (!strcmp(argv[i], "--medir-escrituras") && i + 1 < argc) medir_esc = argv[++i];
        else if (argv[i][0] != '-' && !carpeta) carpeta = argv[i];
        else return uso();
    }
    if ((!carpeta) == (!imagen)) return uso();
    if (imagen && png_dir) { fprintf(stderr, "--png necesita los gráficos de un set: no va con --imagen\n"); return 2; }
    if (traza && modo != MODO_INTERP) { fprintf(stderr, "--trace es del intérprete (--mode interp)\n"); return 2; }
    if (dump && modo == MODO_VALIDATE) { fprintf(stderr, "--dump-frames no va con --mode validate: usa interp y recomp por separado\n"); return 2; }
    if ((png_dir || variantes) && modo == MODO_VALIDATE) { fprintf(stderr, "--png no va con --mode validate\n"); return 2; }
    if (wav_ruta && modo == MODO_VALIDATE) { fprintf(stderr, "--wav no va con --mode validate: usa interp y recomp por separado\n"); return 2; }
    if (png_cada < 1 || (variantes && !png_dir)) return uso();
    if (!set) set = imagen ? "imagen" : tmnt2_nombre_de_set(0);
    int set_jugadores = 4, set_start = 0;
    tmnt2_controles_de_set(set, &set_jugadores, &set_start);      /* un set desconocido lo rechaza cargar() */
    if (n_jug < 1 || n_jug > set_jugadores) { fprintf(stderr, "--jugadores va de 1 a %d en %s\n", set_jugadores, set); return 2; }
    if (n_jug > 1 && juego == ENTRADA_FICHA) { fprintf(stderr, "--jugadores necesita --juego o --avanzar (la entrada de la ficha es la de P1)\n"); return 2; }
#ifndef TMNT2_CON_RECOMP
    if (modo != MODO_INTERP) {
        fprintf(stderr, "FALLA: este tmnt2run no trae el código recompilado (genéralo con tmnt2recomp y compila con -DTMNT2_CON_RECOMP)\n");
        return 1;
    }
#endif

    u8 eeprom[128];
    if (cargar(&g, carpeta, set, imagen, nvram, eeprom)) return 1;
#ifdef TMNT2_CON_RECOMP
    if (modo == MODO_VALIDATE && cargar(&g2, carpeta, set, imagen, nvram, eeprom)) return 1;
#endif
    if (estado_cargar) {
        char err[512] = "";
        if (tmnt2_estado_cargar(&g, estado_cargar, err, sizeof err)) { fprintf(stderr, "FALLA: %s\n", err); return 1; }
        /* El WAV empieza en este punto: lo que el estado traiga sin leer (de una corrida sin --wav) no se escribe */
        if (wav_ruta) g.aud_leidas = g.aud_n;
#ifdef TMNT2_CON_RECOMP
        if (modo == MODO_VALIDATE) {
            if (tmnt2_estado_cargar(&g2, estado_cargar, err, sizeof err)) { fprintf(stderr, "FALLA: %s\n", err); return 1; }
            g2.aud_leidas = g.aud_leidas;
        }
#endif
    }
    if (png_dir) {
        char err[512] = "";
        vid = tmnt2_video_nuevo();
        if (!vid || tmnt2_video_cargar(vid, carpeta, set, err, sizeof err)) {
            fprintf(stderr, "FALLA: %s\n", vid ? err : "sin memoria");
            return 1;
        }
        g.video = vid;
    }
    if (dump && tmnt2_oraculo_abrir(&g, dump, set, (uint64_t)dump_cuadros)) {
        fprintf(stderr, "FALLA: no se pudo crear %s\n", dump);
        return 1;
    }
    if (binarios) tmnt2_oraculo_binarios(binarios);
    if (wav_abrir()) return 1;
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
    if (medir_esc) {
        medida_esc = fopen(medir_esc, "wb");
        if (!medida_esc) { fprintf(stderr, "FALLA: no se pudo crear %s\n", medir_esc); return 1; }
        tmnt2_gancho_escritura = gancho_escritura;
    }
    u32 *t = NULL;
    if (traza) {
        t = calloc(TMNT2_ROM_TAM / 2, sizeof *t);
        if (!t) { fprintf(stderr, "FALLA: sin memoria\n"); return 1; }
        g.trace = t;
    }

    long k = (long)g.cuadros;       /* 0, o el fotograma en que se guardó el estado */
#ifdef TMNT2_CON_RECOMP
    long k_inicial = k;
#endif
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
        if (!sin_entrada) entrada(&g, k, seed, juego, n_jug, set_start);
        forzar_variante(k);
        if (modo == MODO_INTERP) tmnt2_cuadro(&g);
#ifdef TMNT2_CON_RECOMP
        else if (modo == MODO_RECOMP) tmnt2_cuadro_nativo(&g);
        else {
            if (!sin_entrada) entrada(&g2, k, seed, juego, n_jug, set_start);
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
        foto(k);
        wav_cuadro(&g);
        if (tmnt2_oraculo_activo && tmnt2_oraculo_hecho()) { k++; break; }
    }
    tmnt2_oraculo_cerrar();
    wav_cerrar();
    if (estado_guardar) {
        char err[512] = "";
        if (tmnt2_estado_guardar(&g, estado_guardar, err, sizeof err)) { fprintf(stderr, "FALLA: %s\n", err); return 1; }
    }
    if (nvram_salida) {
        FILE *f = fopen(nvram_salida, "wb");
        if (!f || fwrite(g.eeprom.datos, 1, ER5911_CELDAS, f) != ER5911_CELDAS) {
            fprintf(stderr, "FALLA: no se pudo escribir %s\n", nvram_salida);
            if (f) fclose(f);
            return 1;
        }
        fclose(f);
    }
    if (ram_final) {
        FILE *f = fopen(ram_final, "wb");
        if (!f || fwrite(g.ram, 1, sizeof g.ram, f) != sizeof g.ram) {
            fprintf(stderr, "FALLA: no se pudo escribir %s\n", ram_final);
            if (f) fclose(f);
            return 1;
        }
        fclose(f);
    }
    if (medida) fclose(medida);
    if (medida_irq) fclose(medida_irq);
    if (medida_esc) fclose(medida_esc);
    printf("%s: %ld fotogramas, %llu ciclos del 68000, PC=%06X, IRQ de nivel 4: %lu (reconocidas %lu), toques al watchdog: %lu, "
           "reinicios por watchdog: %lu\n", set, k, (unsigned long long)g.cyc, (unsigned)(g.cpu.pc & 0xFFFFFFu), (unsigned long)g.est_irq,
           (unsigned long)g.est_irq_ack, (unsigned long)g.est_wd_toques, (unsigned long)g.est_wd_reset);
    printf("%s: accesos sin dispositivo: %lu (último %06X), detenido=%d, escrituras a la protección: %lu\n", set,
           (unsigned long)g.unmapped, (unsigned)g.ult_sin_dispositivo, g.cpu.halted, (unsigned long)g.est_prot_escrituras);
    printf("%s: EEPROM: %lu lecturas, %lu escrituras, %lu borrados\n", set, (unsigned long)g.eeprom.n_op[0], (unsigned long)g.eeprom.n_op[1],
           (unsigned long)g.eeprom.n_op[4]);
    for (int v = 0; v < VEC_COUNT; v++)
        if (g.exc_count[v]) printf("%s: excepciones vector %d: %lu\n", set, v, (unsigned long)g.exc_count[v]);
    printf("%s: sonido: NMI del K053260 %lu, kludge del 68000 %lu (IRQ del Z80 aceptadas %lu), lecturas de latch %lu, accesos al YM2151 %lu, "
           "accesos del Z80 sin dispositivo %lu (último %04X)\n", set, (unsigned long)g.est_z80_nmi, (unsigned long)g.est_z80_irq,
           (unsigned long)g.est_z80_irq_acep, (unsigned long)g.est_z80_latch, (unsigned long)g.est_z80_ym,
           (unsigned long)g.est_z80_sin_dispositivo, (unsigned)g.z80_ult_sin_dispositivo);
    if (vid)
        printf("%s: dibujo: %u usos de funciones sin dibujar (imagen volteada o scroll por filas y columnas a la vez); la protección armó "
               "%lu sprites y ignoró %lu disparos\n", set, no_impl, (unsigned long)g.est_prot_sprites, (unsigned long)g.est_prot_ignoradas);
    if (t && escribir_traza(traza, t)) return 1;
    free(t);
#ifdef TMNT2_CON_RECOMP
    if (modo == MODO_VALIDATE) printf("%s: sin diferencias en %ld fotogramas entre el intérprete y el código recompilado: registros, "
                                      "memorias, chips y ciclos iguales\n", set, k - k_inicial);
    if (modo != MODO_INTERP) ok = criterio_g3(modo == MODO_VALIDATE ? &g2 : &g);
#endif
    return ok ? 0 : 1;
}
