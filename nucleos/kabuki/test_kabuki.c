/*
 * Pruebas de Kabuki (nucleos/kabuki), con una clave y unos datos inventados: el hash es el de lo que da MAME con ellos (cmp_kabuki.cpp).
 *
 *   clang -std=c99 -Wall -Wextra -o test_kabuki test_kabuki.c kabuki.c && ./test_kabuki
 */
#include <stdio.h>
#include <string.h>

#include "kabuki.h"

#define N 0x8000u

static uint32_t semilla = 2654435761u;
static uint32_t azar(void) { semilla = semilla * 1664525u + 1013904223u; return semilla >> 8; }

int main(void)
{
    static uint8_t cifrado[N], codigo[N], datos[N], otra[N];
    KabukiClave k;
    /* En dos pasos: el orden en que C evalúa los dos lados de un | no está dicho */
    uint32_t alta = azar(), baja = azar();
    k.cambio_1 = (alta << 16 | (baja & 0xFFFF)) & 0x77777777u;
    alta = azar();
    baja = azar();
    k.cambio_2 = (alta << 16 | (baja & 0xFFFF)) & 0x77777777u;
    k.suma = (uint16_t)azar();
    k.xor_ = (uint8_t)azar();
    for (uint32_t i = 0; i < N; i++) cifrado[i] = (uint8_t)azar();

    kabuki_descifrar(&k, cifrado, codigo, datos, 0, N);
    uint32_t hash = 2166136261u;
    for (uint32_t i = 0; i < N; i++) hash = ((hash ^ codigo[i]) * 16777619u ^ datos[i]) * 16777619u;
    printf("hash %08x\n", (unsigned)hash);

    /* Descifrar encima de lo cifrado da lo mismo */
    int mal = 0;
    kabuki_descifrar(&k, cifrado, otra, cifrado, 0, N);
    if (memcmp(cifrado, datos, N) || memcmp(otra, codigo, N)) { mal = 1; printf("FALLA: en el mismo arreglo no da lo mismo\n"); }
    printf(mal ? "kabuki: 1 fallo\n" : "kabuki: ok\n");
    return mal;
}
