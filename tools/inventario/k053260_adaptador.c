/*
 * Compara, con las mismas operaciones al azar, el K053260 de Simpsons sobre el núcleo común (el adaptador nuevo,
 * src/sound/k053260.c de Simpsons con src/nucleos/k053260/k260.c) con la copia propia que Simpsons tenía antes. Cada
 * operación es una de la API de siempre: write y read de cualquier registro, main_write y main_read de los puertos,
 * sample y reset. Exige que cada valor devuelto, cada muestra y el estado visible (puertos, teclas, modo y las voces)
 * sean idénticos. Termina con código 0 si no hay ninguna diferencia.
 *
 *   k053260_adaptador ESCENARIOS
 *
 * La copia original se compila con sus nombres cambiados (-D, ver k053260_adaptador.py) y su cabecera se incluye aquí con
 * los mismos cambios. Dos diferencias ya conocidas y buscadas, que el arnés no mide: el modo se guarda entero (antes, tres
 * bits; aquí se compara con `& 7`) y la lectura de la ROM por 0x2E desde 2 MB (la dirección inicial se limita a 0x1EFFFF).
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* La copia original: mismos nombres con prefijo orig_ */
#define k053260_reset orig_k053260_reset
#define k053260_main_write orig_k053260_main_write
#define k053260_main_read orig_k053260_main_read
#define k053260_write orig_k053260_write
#define k053260_read orig_k053260_read
#define k053260_sample orig_k053260_sample
#define g_k053260 orig_g_k053260
#define K053260 OrigK053260
#define K053260Voice OrigK053260Voice
#include "orig/k053260.h"
#undef k053260_reset
#undef k053260_main_write
#undef k053260_main_read
#undef k053260_write
#undef k053260_read
#undef k053260_sample
#undef g_k053260
#undef K053260
#undef K053260Voice
#undef K053260_H

/* El adaptador nuevo */
#include "k053260.h"

#define ROM_TAM 0x140000u
static uint8_t rom[ROM_TAM];

static uint64_t rng_s = 88172645463325252ULL;
static uint64_t rnd(void)
{
    rng_s ^= rng_s >> 12;
    rng_s ^= rng_s << 25;
    rng_s ^= rng_s >> 27;
    return rng_s * 0x2545F4914F6CDD1DULL;
}

static long distintos[8];
enum { D_LECTURA, D_MUESTRA, D_PUERTOS, D_TECLAS_MODO, D_VOCES, D_N };
static const char *nombres_d[D_N] = { "lecturas", "muestras", "puertos", "teclas y modo", "voces" };
static long operaciones, muestras, lecturas;

static void reiniciar(void)
{
    orig_g_k053260.rom = rom;
    orig_g_k053260.rom_size = ROM_TAM;
    g_k053260.rom = rom;
    g_k053260.rom_size = ROM_TAM;
    orig_k053260_reset();
    k053260_reset();
}

static void escribir(int reg, uint8_t d)
{
    reg &= 0x3F;
    if (reg >= 0x08 && reg <= 0x27 && ((reg - 8) & 7) == 6) d = (uint8_t)(d % 0x1F);   /* inicio a lo sumo 0x1EFFFF */
    orig_k053260_write(reg, d);
    k053260_write(reg, d);
}

static void comparar_estado(void)
{
    if (memcmp(orig_g_k053260.portdata, g_k053260.portdata, 4)) distintos[D_PUERTOS]++;
    if (orig_g_k053260.keyon != g_k053260.chip.llaves || orig_g_k053260.mode != (g_k053260.chip.modo & 7)) distintos[D_TECLAS_MODO]++;
    for (int i = 0; i < 4; i++) {
        const OrigK053260Voice *o = &orig_g_k053260.v[i];
        const K260Voz *n = &g_k053260.chip.voz[i];
        if (o->position != n->posicion || o->playing != n->sonando || o->output != n->salida || (uint16_t)o->counter != n->contador ||
            o->pitch != n->tono || o->start != n->inicio || o->length != n->largo || o->volume != n->volumen || o->pan != n->pan ||
            o->loop != n->bucle || o->kadpcm != n->kadpcm || o->reverse != n->inverso)
            distintos[D_VOCES]++;
    }
}

int main(int argc, char **argv)
{
    int escenarios = argc > 1 ? atoi(argv[1]) : 200;
    for (int e = 0; e < escenarios; e++) {
        for (uint32_t i = 0; i < ROM_TAM; i++) rom[i] = (uint8_t)rnd();
        reiniciar();
        int ops = 40 + (int)(rnd() % 60);
        for (int j = 0; j < ops; j++) {
            operaciones++;
            switch (rnd() % 12) {
            case 0: case 1: case 2: {   /* registros de una voz */
                int v = (int)(rnd() % 4);
                for (int r = 0; r < 8; r++) escribir(8 + v * 8 + r, (uint8_t)rnd());
                break;
            }
            case 3: escribir(0x28, (uint8_t)rnd()); break;
            case 4: escribir(0x2A, (uint8_t)rnd()); break;
            case 5: escribir(0x2C + (int)(rnd() & 1), (uint8_t)rnd()); break;
            case 6: escribir(0x2F, (uint8_t)(rnd() & 7)); break;
            case 7: escribir((int)(rnd() & 0xFF), (uint8_t)rnd()); break;     /* cualquier registro, también los de puertos y los sin uso */
            case 8: {   /* lecturas */
                static const int regs[] = { 0x00, 0x01, 0x29, 0x2E, 0x2E, 0x2E };
                int reg = (rnd() % 5 == 0) ? (int)(rnd() & 0xFF) : regs[rnd() % 6];
                uint8_t a = orig_k053260_read(reg), b = k053260_read(reg);
                lecturas++;
                if (a != b) distintos[D_LECTURA]++;
                break;
            }
            case 9: {   /* puertos de la CPU principal */
                int off = (int)(rnd() & 3);
                uint8_t v = (uint8_t)rnd();
                orig_k053260_main_write(off, v);
                k053260_main_write(off, v);
                if (orig_k053260_main_read(off) != k053260_main_read(off)) distintos[D_LECTURA]++;
                if (orig_k053260_main_read(off ^ 1) != k053260_main_read(off ^ 1)) distintos[D_LECTURA]++;
                break;
            }
            case 10:
                if (rnd() % 8 == 0) reiniciar();
                break;
            default: {
                int n = 1 + (int)(rnd() % 400);
                for (int s = 0; s < n; s++) {
                    int32_t l1, r1, l2, r2;
                    orig_k053260_sample(&l1, &r1);
                    k053260_sample(&l2, &r2);
                    muestras++;
                    if (l1 != l2 || r1 != r2) distintos[D_MUESTRA]++;
                }
                break;
            }
            }
            comparar_estado();
        }
    }
    long total = 0;
    printf("%d escenarios; %ld operaciones, %ld muestras, %ld lecturas\n", escenarios, operaciones, muestras, lecturas);
    for (int i = 0; i < D_N; i++) {
        printf("  %s distintos: %ld\n", nombres_d[i], distintos[i]);
        total += distintos[i];
    }
    printf("%s\n", total ? "HAY DIFERENCIAS" : "IGUALES");
    return total ? 1 : 0;
}
