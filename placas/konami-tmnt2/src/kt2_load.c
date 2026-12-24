/*
 * Carga de los sets de la placa konami-tmnt2 (ver kt2_load.h).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "crc32.h"
#include "kt2_load.h"
#include "sha1.h"

void kt2_entrelazar(Kt2 *g, const u8 *a, const u8 *b, const u8 *c, const u8 *d)
{
    size_t primera = kt2_tablas.sets[0].prog[0].tam, segunda = kt2_tablas.sets[0].prog[2].tam;
    memset(g->rom, 0, sizeof g->rom);
    for (size_t i = 0; i < primera; i++) {
        g->rom[2 * i]     = a[i];
        g->rom[2 * i + 1] = b[i];
    }
    for (size_t i = 0; i < segunda; i++) {
        g->rom[2 * primera + 2 * i]     = c[i];
        g->rom[2 * primera + 2 * i + 1] = d[i];
    }
}

int kt2_num_sets(void) { return kt2_tablas.num_sets; }

const char *kt2_nombre_de_set(int i)
{
    return i >= 0 && i < kt2_tablas.num_sets ? kt2_tablas.sets[i].set : NULL;
}

static int indice_set(const char *set)
{
    for (int i = 0; i < kt2_tablas.num_sets; i++)
        if (strcmp(kt2_tablas.sets[i].set, set) == 0) return i;
    return -1;
}

int kt2_controles_de_set(const char *set, int *jugadores, int *start)
{
    for (int i = 0; i < kt2_tablas.num_sets; i++)
        if (strcmp(kt2_tablas.controles[i].set, set) == 0) {
            *jugadores = kt2_tablas.controles[i].jugadores;
            *start = kt2_tablas.controles[i].start;
            return 0;
        }
    return 1;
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
static int cargar_verificado(const char *padre, const char *dir_set, const Kt2Archivo *a, u8 *destino, char *err, size_t errn)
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

/* La carpeta propia del set: la del padre para el padre, y padre/set para los clones */
static void carpeta_del_set(char *dir, size_t n, const char *padre, int idx)
{
    if (idx == 0) snprintf(dir, n, "%s", padre);
    else snprintf(dir, n, "%s/%s", padre, kt2_tablas.sets[idx].set);
}

static int programa_de(Kt2 *g, const char *padre, int idx, char *err, size_t errn)
{
    u8 *buf[4] = { NULL, NULL, NULL, NULL };
    int malo = 0;
    char dir[1024];
    carpeta_del_set(dir, sizeof dir, padre, idx);

    for (int i = 0; i < 4 && !malo; i++) {
        buf[i] = malloc(kt2_tablas.sets[idx].prog[i].tam);
        if (!buf[i]) { snprintf(err, errn, "sin memoria"); malo = 1; break; }
        malo = cargar_verificado(padre, dir, &kt2_tablas.sets[idx].prog[i], buf[i], err, errn);
    }
    if (!malo) kt2_entrelazar(g, buf[0], buf[1], buf[2], buf[3]);
    for (int i = 0; i < 4; i++) free(buf[i]);
    return malo;
}

static int sonido_de(Kt2 *g, const char *padre, int idx, char *err, size_t errn)
{
    char dir[1024];
    carpeta_del_set(dir, sizeof dir, padre, idx);
    if (cargar_verificado(padre, dir, kt2_tablas.audio(idx), g->zrom, err, errn)) return 1;
    return cargar_verificado(padre, dir, kt2_tablas.muestras, g->kmuestras, err, errn);
}

int kt2_cargar_set(Kt2 *g, const char *carpeta, const char *set, u8 eeprom[128], char *err, size_t errn)
{
    int idx = indice_set(set);
    if (idx < 0) { snprintf(err, errn, "set desconocido: %s", set); return 1; }
    if (programa_de(g, carpeta, idx, err, errn)) return 1;
    if (sonido_de(g, carpeta, idx, err, errn)) return 1;

    char dir[1024];
    carpeta_del_set(dir, sizeof dir, carpeta, idx);
    if (eeprom && cargar_verificado(carpeta, dir, &kt2_tablas.sets[idx].nv, eeprom, err, errn)) return 1;
    return 0;
}

int kt2_cargar_programa_de(Kt2 *g, const char *carpeta, const char *set, char *err, size_t errn)
{
    int idx = indice_set(set);
    if (idx < 0) { snprintf(err, errn, "set desconocido: %s", set); return 1; }
    return programa_de(g, carpeta, idx, err, errn);
}

int kt2_cargar_programa(Kt2 *g, const char *carpeta, char *err, size_t errn)
{
    return programa_de(g, carpeta, 0, err, errn);
}

int kt2_cargar_sonido(Kt2 *g, const char *carpeta, char *err, size_t errn)
{
    return sonido_de(g, carpeta, 0, err, errn);
}

int kt2_cargar_imagen(Kt2 *g, const char *ruta, char *err, size_t errn)
{
    u8 *buf = malloc(KT2_ROM_DATOS + 1);
    if (!buf) { snprintf(err, errn, "sin memoria"); return 1; }
    size_t n = leer(ruta, buf, KT2_ROM_DATOS);
    if (n == (size_t)-1) { snprintf(err, errn, "no se pudo abrir %s", ruta); free(buf); return 1; }
    if (n < 8 || n > KT2_ROM_DATOS) {
        snprintf(err, errn, "%s: una imagen del programa mide de 8 a %u bytes, no %lu", ruta, (unsigned)KT2_ROM_DATOS, (unsigned long)n);
        free(buf);
        return 1;
    }
    memset(g->rom, 0, sizeof g->rom);
    memcpy(g->rom, buf, n);
    memset(g->zrom, 0, sizeof g->zrom);
    memset(g->kmuestras, 0, sizeof g->kmuestras);
    free(buf);
    return 0;
}

/* ROM_LOAD32_WORD de MAME: el primer archivo da las palabras de las posiciones 0-1 de cada 4 bytes y el segundo (cargado 2
 * bytes más allá) las de las posiciones 2-3. `tam` es el tamaño de cada archivo; en `dst` entran 2 * tam bytes. */
static void entrelazar_32(u8 *dst, const u8 *a, const u8 *b, size_t tam)
{
    for (size_t i = 0; i < tam / 2; i++) {
        dst[4 * i + 0] = a[2 * i];
        dst[4 * i + 1] = a[2 * i + 1];
        dst[4 * i + 2] = b[2 * i];
        dst[4 * i + 3] = b[2 * i + 1];
    }
}

/* El archivo i-ésimo de los gráficos: los dos de tiles y después los de sprites */
static const Kt2Archivo *grafico(int i)
{
    return i < 2 ? &kt2_tablas.tiles[i] : &kt2_tablas.sprites[i - 2];
}

int kt2_cargar_graficos(const char *carpeta, const char *set, u8 *tiles, u8 *sprites, char *err, size_t errn)
{
    int idx = set ? indice_set(set) : 0;
    if (idx < 0) { snprintf(err, errn, "set desconocido: %s", set); return 1; }
    char dir[1024];
    carpeta_del_set(dir, sizeof dir, carpeta, idx);

    u8 *buf[6] = { NULL };                      /* 2 de tiles y hasta 4 de sprites */
    int malo = 0;
    for (int i = 0; i < 2 + kt2_tablas.n_sprites && !malo; i++) {
        buf[i] = malloc(grafico(i)->tam);
        if (!buf[i]) { snprintf(err, errn, "sin memoria"); malo = 1; break; }
        malo = cargar_verificado(carpeta, dir, grafico(i), buf[i], err, errn);
    }
    if (!malo) {
        memset(tiles, 0, KT2_TILES_TAM);
        memset(sprites, 0, KT2_SPRITES_TAM);    /* lo que sobra de la región queda vacío, como en MAME */
        entrelazar_32(tiles, buf[0], buf[1], kt2_tablas.tiles[0].tam);
        size_t pos = 0;
        for (int i = 0; i < kt2_tablas.n_sprites; i += 2) {
            entrelazar_32(sprites + pos, buf[2 + i], buf[3 + i], kt2_tablas.sprites[i].tam);
            pos += 2 * kt2_tablas.sprites[i].tam;
        }
    }
    for (size_t i = 0; i < sizeof buf / sizeof buf[0]; i++) free(buf[i]);
    return malo;
}

int kt2_verificar_graficos(const char *carpeta, const char *set, char *err, size_t errn)
{
    int idx = indice_set(set);
    if (idx < 0) { snprintf(err, errn, "set desconocido: %s", set); return 1; }
    char dir[1024];
    carpeta_del_set(dir, sizeof dir, carpeta, idx);
    for (int i = 0; i < 2 + kt2_tablas.n_sprites; i++)
        if (cargar_verificado(carpeta, dir, grafico(i), NULL, err, errn)) return 1;
    return 0;
}
