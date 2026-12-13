/*
 * Carga del programa de ssriders. Cada archivo es una mitad de la ROM: los de «par» van a
 * 0x000000-0x07FFFF y los de «alto» a 0x080000-0x0BFFFF. Los pares de bytes pares vienen del
 * primer archivo y los impares del segundo.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "sha1.h"
#include "ss_load.h"

#define TAM_PAR  0x40000u   /* 064eac02.8e y 064eac03.8g: 256 KB cada uno */
#define TAM_ALTO 0x20000u   /* 064eab04.10e y 064eab05.10g: 128 KB cada uno */
#define BASE_ALTO 0x80000u

typedef struct {
    const char *nombre;     /* archivo en la carpeta del set */
    size_t tam;
    uint32_t crc;           /* CRC-32 de MAME */
    const char *sha1;       /* SHA-1 de MAME */
} Archivo;

enum { AC02, AC03, AB04, AB05, ARCHIVOS };

static const Archivo programa[ARCHIVOS] = {
    { "064eac02.8e",  TAM_PAR,  0x5a5425f4u, "213226558d772f3ae573ee851b881536ce2faa2a" },
    { "064eac03.8g",  TAM_PAR,  0x093c00fbu, "208a3688504bad3bc23135ceb0f15226dd98558e" },
    { "064eab04.10e", TAM_ALTO, 0xef2315bdu, "2c8b11321cb5fdb78d760fabca666c0d8cc5b298" },
    { "064eab05.10g", TAM_ALTO, 0x51d6fbc4u, "e80de7d155b7f263c48ef4ae2702059be3c18e76" },
};

uint32_t ss_crc32(const void *datos, size_t n)
{
    const u8 *p = datos;
    uint32_t c = 0xFFFFFFFFu;
    for (size_t i = 0; i < n; i++) {
        c ^= p[i];
        for (int k = 0; k < 8; k++) c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1u)));
    }
    return ~c;
}

/* Lee el archivo completo; devuelve el número de bytes leídos (puede ser mayor que tam si sobra) */
static size_t leer(const char *ruta, u8 *buf, size_t tam)
{
    FILE *f = fopen(ruta, "rb");
    if (!f) return (size_t)-1;
    size_t n = fread(buf, 1, tam + 1, f);
    fclose(f);
    return n;
}

void ss_entrelazar(Ss *g, const u8 *ac02, const u8 *ac03, const u8 *ab04, const u8 *ab05)
{
    for (size_t i = 0; i < TAM_PAR; i++) {
        g->rom[2 * i]     = ac02[i];
        g->rom[2 * i + 1] = ac03[i];
    }
    for (size_t i = 0; i < TAM_ALTO; i++) {
        g->rom[BASE_ALTO + 2 * i]     = ab04[i];
        g->rom[BASE_ALTO + 2 * i + 1] = ab05[i];
    }
}

static int fallar(char *err, size_t errn, const char *fmt, const char *nombre, unsigned long a, unsigned long b)
{
    snprintf(err, errn, fmt, nombre, a, b);
    return 1;
}

int ss_cargar_programa(Ss *g, const char *carpeta, char *err, size_t errn)
{
    u8 *buf[ARCHIVOS] = { NULL, NULL, NULL, NULL };
    int malo = 0;

    for (int i = 0; i < ARCHIVOS && !malo; i++) {
        buf[i] = malloc(programa[i].tam);
        if (!buf[i]) { snprintf(err, errn, "sin memoria"); malo = 1; break; }

        char ruta[1024];
        snprintf(ruta, sizeof ruta, "%s/%s", carpeta, programa[i].nombre);
        size_t n = leer(ruta, buf[i], programa[i].tam);
        if (n == (size_t)-1) {
            snprintf(err, errn, "no se pudo abrir %s", ruta);
            malo = 1;
        } else if (n != programa[i].tam) {
            snprintf(err, errn, "%s: tamaño %lu, se esperaba %lu",
                     programa[i].nombre, (unsigned long)n, (unsigned long)programa[i].tam);
            malo = 1;
        } else {
            uint32_t crc = ss_crc32(buf[i], programa[i].tam);
            char hex[41];
            sha1_hex(buf[i], programa[i].tam, hex);
            if (crc != programa[i].crc) {
                fallar(err, errn, "%s: CRC-32 %08lx, se esperaba %08lx", programa[i].nombre,
                       (unsigned long)crc, (unsigned long)programa[i].crc);
                malo = 1;
            } else if (strcmp(hex, programa[i].sha1) != 0) {
                snprintf(err, errn, "%s: SHA-1 %s, se esperaba %s", programa[i].nombre, hex, programa[i].sha1);
                malo = 1;
            }
        }
    }

    if (!malo) ss_entrelazar(g, buf[AC02], buf[AC03], buf[AB04], buf[AB05]);
    for (int i = 0; i < ARCHIVOS; i++) free(buf[i]);
    return malo;
}

/* Lee un archivo de la carpeta y comprueba su tamaño, CRC-32 y SHA-1; si todo coincide lo copia en `destino` */
static int cargar_verificado(const char *carpeta, const Archivo *a, u8 *destino, char *err, size_t errn)
{
    u8 *buf = malloc(a->tam);
    if (!buf) { snprintf(err, errn, "sin memoria"); return 1; }

    char ruta[1024];
    snprintf(ruta, sizeof ruta, "%s/%s", carpeta, a->nombre);
    int malo = 0;
    size_t n = leer(ruta, buf, a->tam);
    if (n == (size_t)-1) {
        snprintf(err, errn, "no se pudo abrir %s", ruta);
        malo = 1;
    } else if (n != a->tam) {
        snprintf(err, errn, "%s: tamaño %lu, se esperaba %lu",
                 a->nombre, (unsigned long)n, (unsigned long)a->tam);
        malo = 1;
    } else {
        uint32_t crc = ss_crc32(buf, a->tam);
        char hex[41];
        sha1_hex(buf, a->tam, hex);
        if (crc != a->crc) {
            fallar(err, errn, "%s: CRC-32 %08lx, se esperaba %08lx", a->nombre,
                   (unsigned long)crc, (unsigned long)a->crc);
            malo = 1;
        } else if (strcmp(hex, a->sha1) != 0) {
            snprintf(err, errn, "%s: SHA-1 %s, se esperaba %s", a->nombre, hex, a->sha1);
            malo = 1;
        }
    }

    if (!malo) memcpy(destino, buf, a->tam);
    free(buf);
    return malo;
}

/* El programa del Z80 (064e01.2f) y las muestras del K053260 (064e06.1d) */
int ss_cargar_sonido(Ss *g, const char *carpeta, char *err, size_t errn)
{
    static const Archivo zprog = { "064e01.2f", 0x10000u, 0x44b9bc52u, "4654d6e14c6956c40a19cb41155accb63f0da338" };
    static const Archivo muestras = { "064e06.1d", 0x100000u, 0x59810df9u, "a0affc6330bdbfab1447dc0cf13c20ff708c2c71" };
    if (cargar_verificado(carpeta, &zprog, g->zrom, err, errn)) return 1;
    return cargar_verificado(carpeta, &muestras, g->kmuestras, err, errn);
}

/* Dónde está en la ROM del 68000 lo que necesita la imagen de fábrica (direcciones del bus, verificadas
 * con el juego): la tabla de valores por defecto y la firma que el juego compara en 0x78-0x7D. */
#define EEPROM_TABLA 0x019A52u
#define EEPROM_FIRMA 0x001DC6u

int ss_eeprom_de_fabrica(const Ss *g, u8 out[128])
{
    static const u8 firma[6] = { 0x90, 0x64, 0x45, 0x41, 0x43, 0x00 };   /* «dEAC» con el cero final */
    if (memcmp(&g->rom[EEPROM_FIRMA], firma, sizeof firma) != 0) return 1;

    memcpy(out, &g->rom[EEPROM_TABLA], 0x76);
    out[0x76] = 0;
    out[0x77] = 0xFF;                    /* el juego no lo comprueba al arrancar */
    memcpy(&out[0x78], firma, sizeof firma);

    /* El juego pide que la suma de los 128 bytes sea igual a la palabra BE de 0x7E-0x7F. Con h = suma / 255
     * y l = 0 se cumple si la suma de 0x00-0x7D es múltiplo de 255 (255h + h = 256h). El ajuste va en 0x76. */
    unsigned suma = 0;
    for (unsigned i = 0; i < 0x7Eu; i++) suma += out[i];
    unsigned c = (255u - suma % 255u) % 255u;
    out[0x76] = (u8)c;
    suma += c;
    out[0x7E] = (u8)(suma / 255u);
    out[0x7F] = 0;
    return 0;
}
