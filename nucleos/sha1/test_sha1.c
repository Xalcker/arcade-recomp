/*
 * Pruebas del SHA-1 común (nucleos/sha1), sin ROM de ningún juego. Comprueba los vectores del estándar (FIPS 180-1) y
 * imprime el SHA-1 de una familia de entradas deterministas («LARGO HASH» por línea) para que test_sha1.py las compare
 * con hashlib, de la biblioteca estándar de Python.
 *
 *   clang -std=c99 -Wall -Wextra -o test_sha1 test_sha1.c sha1.c && ./test_sha1
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "sha1.h"

static int fallos;

static void esperar(const char *nombre, const void *datos, size_t n, const char *esperado)
{
    char hex[41];
    sha1_hex(datos, n, hex);
    if (strcmp(hex, esperado) != 0) {
        fallos++;
        printf("FALLA %s: %s (se esperaba %s)\n", nombre, hex, esperado);
    }
}

/* Los mismos bytes que genera test_sha1.py: ((i * 31 + largo * 7 + 13) & 0xFF) */
static unsigned char *entrada(size_t n)
{
    unsigned char *p = malloc(n ? n : 1);
    if (!p) { fprintf(stderr, "sin memoria\n"); exit(2); }
    for (size_t i = 0; i < n; i++) p[i] = (unsigned char)((i * 31 + n * 7 + 13) & 0xFF);
    return p;
}

int main(int argc, char **argv)
{
    /* Vectores del estándar */
    esperar("vacío", "", 0, "da39a3ee5e6b4b0d3255bfef95601890afd80709");
    esperar("abc", "abc", 3, "a9993e364706816aba3e25717850c26c9cd0d89d");
    esperar("448 bits", "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq", 56, "84983e441c3bd26ebaae4aa1f95129e5e54670f1");
    unsigned char *a = malloc(1000000);
    if (!a) return 2;
    memset(a, 'a', 1000000);
    esperar("un millón de «a»", a, 1000000, "34aa973cd4c4daa4f61eeb2bdbad27316534016f");
    free(a);

    if (argc > 1 && strcmp(argv[1], "--entradas") == 0) {
        static const size_t grandes[] = { 1000, 4096, 65536, 100003 };
        for (size_t n = 0; n <= 300; n++) {
            unsigned char *p = entrada(n);
            char hex[41];
            sha1_hex(p, n, hex);
            printf("%lu %s\n", (unsigned long)n, hex);
            free(p);
        }
        for (size_t k = 0; k < sizeof grandes / sizeof grandes[0]; k++) {
            unsigned char *p = entrada(grandes[k]);
            char hex[41];
            sha1_hex(p, grandes[k], hex);
            printf("%lu %s\n", (unsigned long)grandes[k], hex);
            free(p);
        }
        return fallos ? 1 : 0;
    }

    printf("%d fallos\n", fallos);
    return fallos ? 1 : 0;
}
