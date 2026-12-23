/* Pruebas del remuestreador «lofi» (lofi.h). Las corre test_lofi.py */
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "lofi.h"

static int fallos;
#define OK(c) do { if (!(c)) { fallos++; printf("FALLO línea %d: %s\n", __LINE__, #c); } } while (0)

#define ANILLO 8192u
static float fuente[ANILLO], d[4800];

/* 1 si de d[desde] a d[hasta] todo vale `v` */
static int vale(int desde, int hasta, float v)
{
    for (int i = desde; i < hasta; i++)
        if (fabsf(d[i] - v) > 1e-5f) return 0;
    return 1;
}

static void constante(uint32_t fs, uint32_t divide)
{
    Lofi r;
    lofi_iniciar(&r, fs, 48000);
    OK(r.divide == divide);
    for (uint32_t i = 0; i < ANILLO; i++) fuente[i] = 0.5f;
    memset(d, 0, sizeof d);
    for (uint32_t k = 0; k < 5; k++) lofi_mezclar(&r, fuente, ANILLO - 1u, d + 960 * k, 960u * k, 1.0f, 960);
    OK(vale(64, 4800, 0.5f));                   /* los cuatro pesos suman 1, también de un bloque al siguiente */
    OK(vale(0, 1, 0.0f));                       /* antes de la muestra 0 hay silencio */
}

int main(void)
{
    /* A la misma frecuencia sale la de tres muestras antes, con su ganancia, sumada a lo que había */
    Lofi r;
    lofi_iniciar(&r, 48000, 48000);
    for (uint32_t i = 0; i < ANILLO; i++) fuente[i] = (float)(i + 1u) / 8192.0f;
    for (int i = 0; i < 100; i++) d[i] = 10.0f;
    lofi_mezclar(&r, fuente, ANILLO - 1u, d, 0, 0.5f, 100);
    OK(d[0] == 10.0f && d[2] == 10.0f && d[3] == 10.0f + 0.5f / 8192.0f && d[99] == 10.0f + 0.5f * 97.0f / 8192.0f);
    /* y un bloque que empieza más adelante sigue la misma recta */
    float antes = d[50];
    d[0] = 10.0f;
    lofi_mezclar(&r, fuente, ANILLO - 1u, d, 50, 0.5f, 1);
    OK(d[0] == antes);

    constante(7575, 1);                         /* el OKI: hacia arriba */
    constante(55930, 2);                        /* el YM2151: hacia abajo, promediando de dos en dos */

    /* Una rampa a la mitad de la frecuencia: la cúbica la deja como está, a medias muestras */
    lofi_iniciar(&r, 24000, 48000);
    for (uint32_t i = 0; i < ANILLO; i++) fuente[i] = (float)i / 8192.0f;
    memset(d, 0, sizeof d);
    lofi_mezclar(&r, fuente, ANILLO - 1u, d, 0, 1.0f, 1000);
    for (int i = 10; i < 999; i++) OK(fabsf(d[i + 1] - d[i] - 0.5f / 8192.0f) < 1e-6f);

    if (fallos) return 1;
    printf("lofi: ok\n");
    return 0;
}
