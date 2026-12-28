/*
 * Lo que corre test_zip.py:
 *
 *   test_zip leer ARCHIVO                  una línea por archivo del zip: tamaño, CRC-32 y «bien» o el motivo
 *   test_zip maltratar ARCHIVO TEMPORAL CAMBIO
 *                                          lo corta en cada sitio (CAMBIO «cortar») o le cambia cada byte (XOR con CAMBIO, en
 *                                          hexadecimal): tiene que rechazarlo o leerlo bien, sin salirse
 *   test_zip buscar CARPETA TAM CRC SET... busca en CARPETA/SET.zip, en ese orden. Con «chip/archivo», en los del dispositivo
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "zip.h"

static int leer(const char *ruta, int decir)
{
    Zip z;
    const char *mal;
    if (!zip_abrir(&z, ruta, &mal)) {
        if (decir) printf("no abre: %s\n", mal ? mal : "no existe");
        return -1;
    }
    int bien = 0;
    for (int i = 0; i < z.n; i++) {
        const ZipArchivo *a = &z.archivo[i];
        if (a->tam > 1u << 24) continue;                    /* un tamaño maltratado: el cargador no pide lo que no conoce */
        uint8_t *d = malloc(a->tam ? a->tam : 1);           /* justo lo que mide: si escribe de más, se nota */
        if (!d) return -1;
        mal = zip_leer(&z, i, d);
        bien += !mal;
        if (decir) printf("%lu %08lx %s\n", (unsigned long)a->tam, (unsigned long)a->crc, mal ? mal : "bien");
        free(d);
    }
    zip_cerrar(&z);
    return bien;
}

static int probar(const char *ruta, const uint8_t *d, size_t n)
{
    FILE *f = fopen(ruta, "wb");
    if (!f || fwrite(d, 1, n, f) != n || fclose(f)) { printf("no se pudo escribir\n"); exit(1); }
    return leer(ruta, 0);
}

static int maltratar(const char *ruta, const char *temporal, const char *cambio)
{
    static uint8_t d[1 << 16];
    const uint8_t x = (uint8_t)strtoul(cambio, NULL, 16);
    const int cortar = !strcmp(cambio, "cortar");
    FILE *f = fopen(ruta, "rb");
    if (!f) return 1;
    const size_t n = fread(d, 1, sizeof d, f);
    fclose(f);
    const int todos = leer(ruta, 0);
    int abren = 0, iguales = 0;
    for (size_t k = 0; k < n; k++) {
        if (!cortar) d[k] ^= x;
        const int bien = probar(temporal, d, cortar ? k : n);
        if (!cortar) d[k] ^= x;
        abren += bien >= 0;
        iguales += bien == todos;
    }
    printf("%lu casos, %d como el bueno, %d abren\n", (unsigned long)n, iguales, abren);
    return 0;
}

static int buscar(const char *carpeta, uint32_t tam, uint32_t crc, char **set, int n)
{
    Zips z;
    zips_empezar(&z, carpeta);
    for (int i = 0; i < n; i++)
        if (zips_agregar_dispositivo(&z, set[i]) || (!strchr(set[i], '/') && zips_agregar(&z, set[i]))) return 1;
    uint8_t *d = malloc(tam ? tam : 1);
    if (!d) return 1;
    const int esta = zips_leer(&z, tam, crc, NULL), leido = zips_leer(&z, tam, crc, d);
    printf("%d %d de %d, vistos %d, abiertos %d: %s\n", esta, leido, z.n, z.vistos, z.abiertos, z.motivo);
    free(d);
    zips_libre(&z);
    return 0;
}

int main(int argc, char **argv)
{
    if (argc == 3 && !strcmp(argv[1], "leer")) return leer(argv[2], 1) < 0;
    if (argc == 5 && !strcmp(argv[1], "maltratar")) return maltratar(argv[2], argv[3], argv[4]);
    if (argc > 5 && !strcmp(argv[1], "buscar"))
        return buscar(argv[2], (uint32_t)strtoul(argv[3], NULL, 10), (uint32_t)strtoul(argv[4], NULL, 16), argv + 5, argc - 5);
    return 2;
}
