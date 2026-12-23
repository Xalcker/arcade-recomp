/*
 * Carga de los sets de Snow Bros (ver snowbros_load.h). Mismo patrón que tmnt2_load.c de TMNT2.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "crc32.h"
#include "sha1.h"
#include "snowbros_load.h"

#define TAM_MITAD 0x20000u   /* cada archivo del 68000: 128 KB */

typedef struct {
    const char *nombre;     /* archivo en la carpeta del set */
    size_t tam;
    uint32_t crc;           /* CRC-32 de MAME */
    const char *sha1;       /* SHA-1 de MAME */
} Archivo;

#define NUM_SETS 6

/* Un set: los dos archivos del 68000, primero el de los bytes pares (lo único que cambia entre los sets) */
typedef struct {
    const char *set;
    Archivo prog[2];
} SetRom;

/* Los 6 sets de MAME 0.289 (kaneko/snowbros.cpp). Mismos datos que juegos/snowbros/ficha.md; la prueba los compara. */
static const SetRom sets[NUM_SETS] = {
    { "snowbros",
      {
        { "sn6.bin", 0x20000, 0x4899ddcfu, "47d750d3022a80e47ffabe47566bb2556cc8d477" },
        { "sn5.bin", 0x20000, 0xad310d3fu, "f39295b38d99087dbb9c5b00bf9cb963337a50e2" } } },
    { "snowbrosa",
      {
        { "sbros-3a.5", 0x20000, 0x10cb37e1u, "786be4640f8df2c81a32decc189ea7657ace00c6" },
        { "sbros-2a.6", 0x20000, 0xab91cc1eu, "8cff61539dc7d35fcbf110d3e54fc1883e7b8509" } } },
    { "snowbrosb",
      {
        { "sbros3-a", 0x20000, 0x301627d6u, "0d1dc70091c87e9c27916d4232ff31b7381a64e1" },
        { "sbros2-a", 0x20000, 0xf6689f41u, "e4fd27b930a31479c0d99e0ddd23d5db34044666" } } },
    { "snowbrosc",
      {
        { "3-a.ic5", 0x20000, 0xe1bc346bu, "a20c343d9ed2ad4f785d21076499008edad251f9" },
        { "2-a.ic6", 0x20000, 0x1be27f9du, "76dd14480b9274831e51016f7bb57459d7b15cf9" } } },
    { "snowbrosd",
      {
        { "sbk_3-a.bin", 0x20000, 0x97174d40u, "481e8c680af8b03d4bcf97b87ca0ba5a3ffca0d7" },
        { "sbk_2-a.bin", 0x20000, 0x80cc80e5u, "1eeca0924c93e9f0536683160e80c59871569088" } } },
    { "snowbrosj",
      {
        { "snowbros.3", 0x20000, 0x3f504f9eu, "700758b114c3fde6ea8f84222af0850dba13cd3b" },
        { "snowbros.2", 0x20000, 0x854b02bcu, "4ad1548eef94dcb95119cb4a7dcdefa037591b5b" } } },
};

/* Lo que los 6 sets tienen en común (los clones lo toman del padre: «merge» en MAME) */
static const Archivo comunes[2] = {
    { "sbros-4.29", 0x8000, 0xe6eab4e4u, "d08187d03b21192e188784cb840a37a7bdb5ad32" },    /* soundcpu */
    { "sbros-1.41", 0x80000, 0x16f06b3au, "c64d3b2d32f0f0fcf1d8c5f02f8589d59ddfd428" },   /* sprites (gfx1) */
};

int snowbros_num_sets(void) { return NUM_SETS; }

const char *snowbros_nombre_de_set(int i)
{
    return i >= 0 && i < NUM_SETS ? sets[i].set : NULL;
}

static int indice_set(const char *set)
{
    for (int i = 0; i < NUM_SETS; i++)
        if (strcmp(sets[i].set, set) == 0) return i;
    return -1;
}

void snowbros_entrelazar(Snowbros *g, const u8 *par, const u8 *impar)
{
    memset(g->rom, 0, sizeof g->rom);
    for (size_t i = 0; i < TAM_MITAD; i++) {
        g->rom[2 * i]     = par[i];
        g->rom[2 * i + 1] = impar[i];
    }
}

/* Lee el archivo completo; devuelve el número de bytes leídos (puede ser mayor que tam si sobra) o -1 si no se abre */
static size_t leer(const char *ruta, u8 *buf, size_t tam)
{
    FILE *f = fopen(ruta, "rb");
    if (!f) return (size_t)-1;
    size_t n = fread(buf, 1, tam + 1, f);
    fclose(f);
    return n;
}

static int existe(const char *ruta)
{
    FILE *f = fopen(ruta, "rb");
    if (!f) return 0;
    fclose(f);
    return 1;
}

/* Lee un archivo del set (primero en la carpeta del clon y, si no está allí, en la carpeta del padre) y comprueba su
 * tamaño, CRC-32 y SHA-1. Si `destino` no es NULL y todo coincide, lo copia allí (a->tam bytes). */
static int cargar_verificado(const char *padre, const char *dir_set, const Archivo *a, u8 *destino, char *err, size_t errn)
{
    char ruta[1024];
    snprintf(ruta, sizeof ruta, "%s/%s", dir_set, a->nombre);
    if (!existe(ruta)) snprintf(ruta, sizeof ruta, "%s/%s", padre, a->nombre);

    u8 *buf = malloc(a->tam + 1);
    if (!buf) { snprintf(err, errn, "sin memoria"); return 1; }

    int malo = 0;
    size_t n = leer(ruta, buf, a->tam);
    if (n == (size_t)-1) {
        snprintf(err, errn, "no se pudo abrir %s", ruta);
        malo = 1;
    } else if (n != a->tam) {
        snprintf(err, errn, "%s: tamaño %lu, se esperaba %lu", a->nombre, (unsigned long)n, (unsigned long)a->tam);
        malo = 1;
    } else {
        uint32_t crc = crc32_calcular(buf, a->tam);
        char hex[41];
        sha1_hex(buf, a->tam, hex);
        if (crc != a->crc) {
            snprintf(err, errn, "%s: CRC-32 %08lx, se esperaba %08lx", a->nombre, (unsigned long)crc, (unsigned long)a->crc);
            malo = 1;
        } else if (strcmp(hex, a->sha1) != 0) {
            snprintf(err, errn, "%s: SHA-1 %s, se esperaba %s", a->nombre, hex, a->sha1);
            malo = 1;
        }
    }

    if (!malo && destino) memcpy(destino, buf, a->tam);
    free(buf);
    return malo;
}

/* La carpeta propia del set: la del padre para snowbros, y padre/set para los clones */
static void carpeta_del_set(char *dir, size_t n, const char *padre, int idx)
{
    if (idx == 0) snprintf(dir, n, "%s", padre);
    else snprintf(dir, n, "%s/%s", padre, sets[idx].set);
}

/* Los DIP de fábrica (MAME): el bit 0 de DSW1 es la región, Europa = 0, salvo en snowbrosd y snowbrosj, donde es «Unknown»
 * y vale 1 */
static void dips_de_fabrica(Snowbros *g, const char *set)
{
    g->dip_a = (u8)(set && (!strcmp(set, "snowbrosd") || !strcmp(set, "snowbrosj")) ? 0xFF : 0xFE);
    g->dip_b = 0xFF;
}

int snowbros_cargar_set(Snowbros *g, const char *carpeta, const char *set, char *err, size_t errn)
{
    int idx = indice_set(set);
    if (idx < 0) { snprintf(err, errn, "set desconocido: %s", set); return 1; }
    char dir[1024];
    carpeta_del_set(dir, sizeof dir, carpeta, idx);

    u8 *mitad[2] = { NULL, NULL };
    int malo = 0;
    for (int i = 0; i < 2 && !malo; i++) {
        mitad[i] = malloc(sets[idx].prog[i].tam);
        if (!mitad[i]) { snprintf(err, errn, "sin memoria"); malo = 1; break; }
        malo = cargar_verificado(carpeta, dir, &sets[idx].prog[i], mitad[i], err, errn);
    }
    if (!malo) snowbros_entrelazar(g, mitad[0], mitad[1]);
    free(mitad[0]);
    free(mitad[1]);
    if (malo) return 1;

    if (cargar_verificado(carpeta, dir, &comunes[0], g->zrom, err, errn)) return 1;
    if (cargar_verificado(carpeta, dir, &comunes[1], g->gfx, err, errn)) return 1;
    dips_de_fabrica(g, set);
    return 0;
}

int snowbros_cargar_imagen(Snowbros *g, const char *ruta, char *err, size_t errn)
{
    u8 *buf = malloc(SB_ROM_TAM + 1);
    if (!buf) { snprintf(err, errn, "sin memoria"); return 1; }
    size_t n = leer(ruta, buf, SB_ROM_TAM);
    if (n == (size_t)-1) { snprintf(err, errn, "no se pudo abrir %s", ruta); free(buf); return 1; }
    if (n < 8 || n > SB_ROM_TAM) {
        snprintf(err, errn, "%s: una imagen del programa mide de 8 a %u bytes, no %lu", ruta, (unsigned)SB_ROM_TAM, (unsigned long)n);
        free(buf);
        return 1;
    }
    memset(g->rom, 0, sizeof g->rom);
    memcpy(g->rom, buf, n);
    memset(g->zrom, 0, sizeof g->zrom);
    memset(g->gfx, 0, sizeof g->gfx);
    dips_de_fabrica(g, NULL);
    free(buf);
    return 0;
}
