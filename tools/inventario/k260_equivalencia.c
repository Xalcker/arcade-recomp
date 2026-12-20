/*
 * Compara la copia común del K053260 (nucleos/k053260/k260.c) con la copia de uno de los dos juegos, con las mismas
 * escrituras al azar, y exige que sean idénticas: cada muestra, el estado de las voces (registro 0x29) y la lectura de
 * la ROM por 0x2E. Termina con código 0 si no hay ninguna diferencia.
 *
 *   k260_equivalencia ESCENARIOS
 *
 * Se compila para un juego a la vez:
 *   -DCONTRA_SUNSET    contra ss_k053260.c de Sunset, con su ROM de 1 MB. También se compara la estructura entera.
 *   -DCONTRA_SIMPSONS  contra k053260.c de Simpsons (tras Simpsons #12), con su ROM de 0x140000 bytes.
 * Los modos activan cada función por separado: 0 solo PCM, 1 + apagar teclas, 2 + bucle, 3 + inversión, 4 + ADPCM y
 * 5 todo. La ROM es aleatoria en cada escenario y el volumen y el pan son aleatorios en todos los modos.
 *
 * Con Simpsons, la dirección de inicio se limita a 0x1EFFFF cuando se lee la ROM por 0x2E: ese acceso en Simpsons no
 * aplica los 21 bits y devuelve 0 desde 2 MB, y la copia común sí los aplica, como MAME (k053260.h: `device_rom_interface<21>`).
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(CONTRA_SUNSET)
/* La copia de Sunset usa los mismos nombres que la común: sus funciones y tipos se renombran al incluirla (y al compilarla) */
#  define k260_reiniciar ss_k260_reiniciar
#  define k260_escribir ss_k260_escribir
#  define k260_estado ss_k260_estado
#  define k260_leer_rom ss_k260_leer_rom
#  define k260_muestra ss_k260_muestra
#  define K260 SsK260
#  define K260Voz SsK260Voz
#  include "ss_k053260.h"
#  undef k260_reiniciar
#  undef k260_escribir
#  undef k260_estado
#  undef k260_leer_rom
#  undef k260_muestra
#  undef K260
#  undef K260Voz
#elif defined(CONTRA_SIMPSONS)
#  include "k053260.h"
#else
#  error "define CONTRA_SUNSET o CONTRA_SIMPSONS"
#endif
#include "k260.h"

static uint64_t rng_s = 88172645463325252ULL;
static uint64_t rnd(void)
{
    rng_s ^= rng_s >> 12;
    rng_s ^= rng_s << 25;
    rng_s ^= rng_s >> 27;
    return rng_s * 0x2545F4914F6CDD1DULL;
}

#if defined(CONTRA_SUNSET)
#  define ROM_TAM 0x100000u
#  define SOLO_BAJO 0
typedef SsK260 Ref;
static void ref_reiniciar(Ref *r, const uint8_t *rom) { (void)rom; memset(r, 0, sizeof *r); ss_k260_reiniciar(r); }
static void ref_escribir(Ref *r, uint8_t reg, uint8_t d) { ss_k260_escribir(r, reg, d); }
static uint8_t ref_estado(Ref *r) { return ss_k260_estado(r); }
static uint8_t ref_leer_rom(Ref *r, const uint8_t *rom) { return ss_k260_leer_rom(r, rom); }
static void ref_muestra(Ref *r, const uint8_t *rom, int32_t s[2]) { ss_k260_muestra(r, rom, s); }
static int ref_estructura_igual(Ref *r, K260 *k) { return sizeof(Ref) == sizeof(K260) && memcmp(r, k, sizeof *k) == 0; }
#else
#  define ROM_TAM 0x140000u
#  define SOLO_BAJO 1
typedef struct { int vacio; } Ref;
static void ref_reiniciar(Ref *r, const uint8_t *rom)
{
    (void)r;
    memset(&g_k053260, 0, sizeof g_k053260);
    g_k053260.rom = rom;
    g_k053260.rom_size = ROM_TAM;
}
static void ref_escribir(Ref *r, uint8_t reg, uint8_t d) { (void)r; k053260_write(reg, d); }
static uint8_t ref_estado(Ref *r) { (void)r; return k053260_read(0x29); }
static uint8_t ref_leer_rom(Ref *r, const uint8_t *rom) { (void)r; (void)rom; return k053260_read(0x2E); }
static void ref_muestra(Ref *r, const uint8_t *rom, int32_t s[2]) { (void)r; (void)rom; k053260_sample(&s[0], &s[1]); }
static int ref_estructura_igual(Ref *r, K260 *k) { (void)r; (void)k; return 1; }
#endif

static uint8_t rom[ROM_TAM];

static void escribir(Ref *r, K260 *k, int reg, uint8_t d)
{
    ref_escribir(r, (uint8_t)reg, d);
    k260_escribir(k, (uint8_t)reg, d);
}

int main(int argc, char **argv)
{
    int escenarios = argc > 1 ? atoi(argv[1]) : 200;
    static const char *nombres[6] = { "PCM", "+apagar teclas", "+bucle", "+inversión", "+ADPCM", "todo" };
    long total_dif = 0;
    for (int modo = 0; modo < 6; modo++) {
        long muestras = 0, distintas = 0, lecturas = 0, lec_dist = 0, est_dist = 0, estr_dist = 0;
        rng_s = 88172645463325252ULL + (uint64_t)modo * 7919u;
        for (int e = 0; e < escenarios; e++) {
            for (uint32_t i = 0; i < ROM_TAM; i++) rom[i] = (uint8_t)rnd();
            Ref r;
            K260 k;
            ref_reiniciar(&r, rom);
            memset(&k, 0, sizeof k);
            k260_reiniciar(&k);
            int modo_chip = 0;
            uint8_t teclas = 0;
            int ev = 6 + (int)(rnd() % 10);
            for (int j = 0; j < ev; j++) {
                int cual = (int)(rnd() % 6);
                int v = (int)(rnd() % 4);
                switch (cual) {
                case 0: {  /* registros de una voz */
                    uint8_t alto = (uint8_t)(rnd() & 0x1F);
                    if (SOLO_BAJO) alto = (uint8_t)(rnd() % 0x1F);
                    escribir(&r, &k, 8 + v * 8 + 0, (uint8_t)rnd());
                    escribir(&r, &k, 8 + v * 8 + 1, (uint8_t)(rnd() & 0x0F));
                    escribir(&r, &k, 8 + v * 8 + 2, (uint8_t)rnd());
                    escribir(&r, &k, 8 + v * 8 + 3, (uint8_t)(rnd() & 0x1F));
                    escribir(&r, &k, 8 + v * 8 + 4, (uint8_t)rnd());
                    escribir(&r, &k, 8 + v * 8 + 5, (uint8_t)rnd());
                    escribir(&r, &k, 8 + v * 8 + 6, alto);
                    escribir(&r, &k, 8 + v * 8 + 7, (uint8_t)(rnd() % 0x80));
                    break;
                }
                case 1: {  /* bucle y ADPCM */
                    uint8_t d = 0;
                    if (modo >= 2) d |= (uint8_t)(rnd() & 0x0F);
                    if (modo == 4 || modo == 5) d |= (uint8_t)((rnd() & 0x0F) << 4);
                    escribir(&r, &k, 0x2A, d);
                    break;
                }
                case 2:   /* pan */
                    escribir(&r, &k, 0x2C, (uint8_t)(rnd() & 0x3F));
                    escribir(&r, &k, 0x2D, (uint8_t)(rnd() & 0x3F));
                    break;
                case 3: {  /* teclas e inversión */
                    uint8_t d = (uint8_t)(rnd() & 0x0F);
                    if (modo == 0) d = (uint8_t)(d | (teclas & 0x0F));     /* nunca se apaga una tecla */
                    if (modo == 3 || modo == 5) d |= (uint8_t)((rnd() & 0x0F) << 4);
                    teclas = d;
                    escribir(&r, &k, 0x28, d);
                    break;
                }
                default:   /* modo: bit 1 saca el sonido y bit 0 permite leer la ROM por 0x2E */
                    modo_chip = 2 | (int)(rnd() & 1);
                    escribir(&r, &k, 0x2F, (uint8_t)modo_chip);
                    break;
                }
                int n = (int)(rnd() % 400);
                for (int s = 0; s < n; s++) {
                    int32_t a[2], b[2];
                    ref_muestra(&r, rom, a);
                    k260_muestra(&k, rom, ROM_TAM, b);
                    muestras++;
                    if (a[0] != b[0] || a[1] != b[1]) distintas++;
                    if (ref_estado(&r) != k260_estado(&k)) est_dist++;
                    if ((modo_chip & 1) && rnd() % 7 == 0) {
                        lecturas++;
                        if (ref_leer_rom(&r, rom) != k260_leer_rom(&k, rom, ROM_TAM)) lec_dist++;
                    }
                }
                if (!ref_estructura_igual(&r, &k)) estr_dist++;
            }
        }
        total_dif += distintas + lec_dist + est_dist + estr_dist;
        printf("modo %d (%s): %d escenarios; muestras distintas: %ld de %ld; lecturas de la ROM por 0x2E distintas: %ld de %ld; estados (0x29) distintos: %ld; estructuras distintas: %ld\n",
               modo, nombres[modo], escenarios, distintas, muestras, lec_dist, lecturas, est_dist, estr_dist);
    }
    printf("%s\n", total_dif ? "HAY DIFERENCIAS" : "IGUALES");
    return total_dif ? 1 : 0;
}
