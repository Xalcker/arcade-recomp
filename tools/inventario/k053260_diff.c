/*
 * Compara las dos copias del K053260 con las mismas escrituras: la de Simpsons (k053260.c, «implementación propia según
 * el modelo de MAME») y la de Sunset Riders (ss_k053260.c, port de k053260.cpp de MAME). Cada escenario escribe registros
 * al azar en las dos, genera muestras y las compara una a una.
 *
 *   k053260_diff ESCENARIOS
 *
 * Se repite por modos que activan cada función por separado, para ver cuál separa a las dos copias:
 *   0 solo PCM, sin bucle ni inversión ni ADPCM, y sin apagar teclas
 *   1 + apagar teclas
 *   2 + bucle
 *   3 + inversión (reverse)
 *   4 + ADPCM (kadpcm)
 *   5 todo
 * El volumen y el pan son aleatorios en todos los modos. La ROM de muestras es de 1 MB aleatorio y las direcciones de
 * inicio caen donde caigan: las dos copias envuelven distinto fuera de 1 MB, pero no se mide aquí.
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "k053260.h"      /* Simpsons: g_k053260, k053260_* */
#include "ss_k053260.h"   /* Sunset: K260, k260_* */

static uint64_t rng_s = 88172645463325252ULL;
static uint64_t rnd(void)
{
    rng_s ^= rng_s >> 12;
    rng_s ^= rng_s << 25;
    rng_s ^= rng_s >> 27;
    return rng_s * 0x2545F4914F6CDD1DULL;
}

#define ROM_TAM 0x100000u
static uint8_t rom[ROM_TAM];

static void escribir(K260 *k, int reg, uint8_t d)
{
    k053260_write(reg, d);
    k260_escribir(k, (uint8_t)reg, d);
}

int main(int argc, char **argv)
{
    int escenarios = argc > 1 ? atoi(argv[1]) : 200;
    static const char *nombres[6] = { "PCM", "+apagar teclas", "+bucle", "+inversión", "+ADPCM", "todo" };
    for (int modo = 0; modo < 6; modo++) {
        rng_s = 88172645463325252ULL + (uint64_t)modo * 7919u;
        long muestras = 0, distintas = 0, esc_dist = 0, primera_suma = 0, max_dif = 0;
        for (int e = 0; e < escenarios; e++) {
            for (uint32_t i = 0; i < ROM_TAM; i++) rom[i] = (uint8_t)rnd();
            memset(&g_k053260, 0, sizeof g_k053260);
            g_k053260.rom = rom;
            g_k053260.rom_size = ROM_TAM;
            K260 k;
            memset(&k, 0, sizeof k);
            k260_reiniciar(&k);
            int ev = 6 + (int)(rnd() % 10);
            int hubo = 0;
            long idx = 0;
            for (int j = 0; j < ev; j++) {
                int cual = (int)(rnd() % 6);
                int v = (int)(rnd() % 4);
                switch (cual) {
                case 0:   /* registros de una voz */
                    escribir(&k, 8 + v * 8 + 0, (uint8_t)rnd());
                    escribir(&k, 8 + v * 8 + 1, (uint8_t)(rnd() & 0x0F));
                    escribir(&k, 8 + v * 8 + 2, (uint8_t)rnd());
                    escribir(&k, 8 + v * 8 + 3, (uint8_t)(rnd() & 0x1F));
                    escribir(&k, 8 + v * 8 + 4, (uint8_t)rnd());
                    escribir(&k, 8 + v * 8 + 5, (uint8_t)rnd());
                    escribir(&k, 8 + v * 8 + 6, (uint8_t)(rnd() & 0x07));
                    escribir(&k, 8 + v * 8 + 7, (uint8_t)(rnd() % 0x80));
                    break;
                case 1: {  /* bucle y ADPCM */
                    uint8_t d = 0;
                    if (modo >= 2) d |= (uint8_t)(rnd() & 0x0F);
                    if (modo == 4 || modo == 5) d |= (uint8_t)((rnd() & 0x0F) << 4);
                    escribir(&k, 0x2A, d);
                    break;
                }
                case 2:   /* pan */
                    escribir(&k, 0x2C, (uint8_t)(rnd() & 0x3F));
                    escribir(&k, 0x2D, (uint8_t)(rnd() & 0x3F));
                    break;
                case 3: { /* teclas e inversión */
                    uint8_t d = (uint8_t)(rnd() & 0x0F);
                    if (modo == 0) d = (uint8_t)(d | (g_k053260.keyon & 0x0F));     /* nunca se apaga una tecla */
                    if (modo == 3 || modo == 5) d |= (uint8_t)((rnd() & 0x0F) << 4);
                    escribir(&k, 0x28, d);
                    break;
                }
                case 4:
                    escribir(&k, 0x2F, 2);
                    break;
                default:
                    escribir(&k, 0x2F, 2);
                    break;
                }
                int n = (int)(rnd() % 400);
                for (int s = 0; s < n; s++, idx++) {
                    int32_t l1, r1, s2[2];
                    k053260_sample(&l1, &r1);
                    k260_muestra(&k, rom, s2);
                    muestras++;
                    if (l1 != s2[0] || r1 != s2[1]) {
                        distintas++;
                        if (!hubo) { hubo = 1; esc_dist++; primera_suma += idx; }
                        long d1 = labs((long)(l1 - s2[0])), d2 = labs((long)(r1 - s2[1]));
                        if (d1 > max_dif) max_dif = d1;
                        if (d2 > max_dif) max_dif = d2;
                    }
                }
            }
        }
        printf("modo %d (%s): %d escenarios; con alguna muestra distinta: %ld (%.1f %%); muestras distintas: %ld de %ld (%.2f %%); diferencia máxima: %ld; primera diferencia en la muestra %ld de media\n",
               modo, nombres[modo], escenarios, esc_dist, 100.0 * (double)esc_dist / escenarios, distintas, muestras,
               100.0 * (double)distintas / (double)muestras, max_dif, esc_dist ? primera_suma / esc_dist : 0);
    }
    return 0;
}
