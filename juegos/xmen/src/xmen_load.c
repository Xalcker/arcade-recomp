/*
 * Carga de los sets de X-Men (ver xmen_load.h). Mismo patrón que snowbros_load.c. Las regiones se arman como las arma MAME
 * (comprobado byte a byte con juegos/xmen/mame/volcar_programa.lua).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "crc32.h"
#include "sha1.h"
#include "xmen_load.h"

typedef struct {
    const char *nombre;     /* archivo en la carpeta del set */
    size_t tam;
    uint32_t crc;           /* CRC-32 de MAME */
    const char *sha1;       /* SHA-1 de MAME */
} Archivo;

#define NUM_SETS 11

/* Un set: sus dos archivos del 68000 (primero el de los bytes pares) y la imagen de su EEPROM */
typedef struct {
    const char *set;
    Archivo prog[2];
    Archivo nv;
} SetRom;

/* Los 11 sets de MAME 0.289 (konami/xmen.cpp) que se soportan. Mismos datos que juegos/xmen/ficha.md; la prueba los compara. */
static const SetRom sets[NUM_SETS] = {
    { "xmen",
      {
        { "065-eba04.10d", 0x20000, 0x3588c5ecu, "7966e7259038468845dafd19e5f7fc576c2901fa" },
        { "065-eba05.10f", 0x20000, 0x79ce32f8u, "1a21b38d4a82103d78e246aca68ed3e4afaf60f3" } },
      { "xmen_eba.nv", 0x80, 0x37f8e77au, "0b92caba33486c6fd104806aa96f735743bb2221" } },
    { "xmen2pa",
      {
        { "065-aaa04.10d", 0x20000, 0x7f8b27c2u, "052db1f47671564a440544a41fc397a19d1aff3a" },
        { "065-aaa05.10f", 0x20000, 0x841ed636u, "33f96022ce3dae9b49eb51fd4e8f7387a1777002" } },
      { "xmen_aaa.nv", 0x80, 0x750fd447u, "27884c1ceb0b5174f7d06e1e06bbbd6d6c5b47e7" } },
    { "xmen2pe",
      {
        { "065-eaa04.10d", 0x20000, 0x502861e7u, "f96aab2d2006703065de5bd7e341f929d04f5f60" },
        { "065-eaa05.10f", 0x20000, 0xca6071bfu, "454ddc3b598389e960e87e577a01a7de71d1f591" } },
      { "xmen_eaa.nv", 0x80, 0x1cbcb653u, "a86b4ad34ccbd868662ff8c61eb21ec07e8bf8b1" } },
    { "xmen2pj",
      {
        { "065-jaa04.10d", 0x20000, 0x66746339u, "8cc5f5deb4178b0444ffc5974940a30cb003114e" },
        { "065-jaa05.10f", 0x20000, 0x1215b706u, "b746dedab9c509b5cd941f0f4ddd3709e8a58cce" } },
      { "xmen_jaa.nv", 0x80, 0x849a9e19u, "bd335a2d33bf4433de4fd57b8108b216eb3a2cf1" } },
    { "xmen2pu",
      {
        { "065-uab04.10d", 0x20000, 0xff003db1u, "b8aeb98dc0a38f0bda152d893fb60679bbdbadb3" },
        { "065-uab05.10f", 0x20000, 0x4e99a943u, "66b47de497a116b2002cc5496c1a3f4173a55bc5" } },
      { "xmen_uab.nv", 0x80, 0x79b76593u, "f9921a2963f249fa341bfb57cc9e213e2efed9b9" } },
    { "xmena",
      {
        { "065-aea04.10d", 0x20000, 0x0e8d2e98u, "f58613bd8719566ae04d4b5f03864524a7c86a65" },
        { "065-aea05.10f", 0x20000, 0x0b742a4eu, "ed9c986261e72af7a80b44f9c2c576c265807e90" } },
      { "xmen_aea.nv", 0x80, 0xd73d4f20u, "b39906eb59ecf8f1e8141b467021e0a581186d47" } },
    { "xmenaa",
      {
        { "065-ada04.10d", 0x20000, 0xb8276624u, "5b601393faa4bf578d84b590eb2360ad400368a5" },
        { "065-ada05.10f", 0x20000, 0xc68582adu, "d2ca23cc0ad08e7f3d5c533f6fe43d4c215c114e" } },
      { "xmen_ada.nv", 0x80, 0xa77a3891u, "84ec257790d5c1859ffcbc9371a72ea99d7f8928" } },
    { "xmenj",
      {
        { "065-jba04.10d", 0x20000, 0xd86cf5ebu, "8bf67eb6cdb7187142557c27b058282886984a61" },
        { "065-jba05.10f", 0x20000, 0xabbc8126u, "482a3c9be45b9d77460bd3df94e3c6cf285e63a2" } },
      { "xmen_jba.nv", 0x80, 0x7439cea7u, "d34b8ed0549b0457362159098e5c86b1356e35d0" } },
    { "xmenja",
      {
        { "065-jea04.10d", 0x20000, 0x655a61d6u, "30a50b0a13205252d1cec6b6a6300e25c2f376c6" },
        { "065-jea05.10f", 0x20000, 0x7ea9fc84u, "767f957c0c2f6a2d938d9e37388a17a6bce01dd8" } },
      { "xmen_jea.nv", 0x80, 0xdf5b6bc6u, "42fff0793bb1488bcdd69c39a8c5f58cdf39e1ff" } },
    { "xmenu",
      {
        { "065-ubb04.10d", 0x20000, 0xf896c93bu, "0bee89fe4d36a9b2ded864770198eb2df6903580" },
        { "065-ubb05.10f", 0x20000, 0xe02e5d64u, "9838c1cf9862db3ca70a23ef5f3c5883729c4e0c" } },
      { "xmen_ubb.nv", 0x80, 0x52f334bau, "171c22b5ac41bcbbcfc31528cf49c096f6829a72" } },
    { "xmenua",
      {
        { "065-ueb04.10d", 0x20000, 0xeee4e7efu, "72fe588bc58c692e7f9891f3e89c7d6fcc28c480" },
        { "065-ueb05.10f", 0x20000, 0xc3b2ffdeu, "27b32429c8c35cf15d1e5437535c4c335eee2118" } },
      { "xmen_ueb.nv", 0x80, 0xdb85fef4u, "9387d2f4dbb3cb5cdf59d2304393ac50b3c12ebe" } },
};

/* Lo que los 11 sets tienen en común (los clones lo toman del padre: «merge» en MAME) */
enum { C_PROG_PAR, C_PROG_IMPAR, C_Z80, C_TILES0, C_TILES1, C_SPR0, C_SPR1, C_SPR2, C_SPR3, C_PCM, N_COMUNES };
static const Archivo comunes[N_COMUNES] = {
    { "065-a02.9d", 0x40000, 0xb31dc44cu, "4bdac05826b4d6d4fe46686ede5190e2f73eefc5" },      /* maincpu */
    { "065-a03.9f", 0x40000, 0x13842fe6u, "b61f094eb94336edb8708d3437ead9b853b2d6e6" },      /* maincpu */
    { "065-a01.6f", 0x20000, 0x147d3a4du, "a14409fe991e803b9e7812303e3a9ebd857d8b01" },      /* audiocpu */
    { "065-a08.15l", 0x100000, 0x6b649acau, "2595f314517738e8614facf578cc951a6c36a180" },    /* k052109 */
    { "065-a07.16l", 0x100000, 0xc5dc8fc4u, "9887cb002c8b72be7ce933cb397f00cdc5506c8c" },    /* k052109 */
    { "065-a09.2h", 0x100000, 0xea05d52fu, "7f2c14f907355856fb94e3a67b73aa1919776835" },     /* k053246 */
    { "065-a10.2l", 0x100000, 0x96b91802u, "641943557b59b91f0edd49ec8a73cef7d9268b32" },     /* k053246 */
    { "065-a12.1h", 0x100000, 0x321ed07au, "5b00ed676daeea974bdce6701667cfe573099dad" },     /* k053246 */
    { "065-a11.1l", 0x100000, 0x46da948eu, "168ac9178ee5bad5931557fb549e1237971d7839" },     /* k053246 */
    { "065-a06.1f", 0x200000, 0x5adbcee0u, "435feda697193bc51db80eba46be474cbbc1de4b" },     /* k054539 */
};

int xmen_num_sets(void) { return NUM_SETS; }

const char *xmen_nombre_de_set(int i)
{
    return i >= 0 && i < NUM_SETS ? sets[i].set : NULL;
}

static int indice_set(const char *set)
{
    for (int i = 0; i < NUM_SETS; i++)
        if (strcmp(sets[i].set, set) == 0) return i;
    return -1;
}

void xmen_entrelazar(u8 *destino, const u8 *par, const u8 *impar, size_t tam)
{
    for (size_t i = 0; i < tam; i++) {
        destino[2 * i]     = par[i];
        destino[2 * i + 1] = impar[i];
    }
}

void xmen_entrelazar_palabras(u8 *destino, const u8 *archivo, size_t tam, size_t paso, size_t desp)
{
    for (size_t i = 0; i < tam / 2; i++) {
        destino[i * paso + desp]     = archivo[2 * i];
        destino[i * paso + desp + 1] = archivo[2 * i + 1];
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
 * tamaño, CRC-32 y SHA-1. Devuelve el contenido (lo libera quien llama) o NULL con un mensaje en err. */
static u8 *cargar_verificado(const char *padre, const char *dir_set, const Archivo *a, char *err, size_t errn)
{
    char ruta[1024];
    snprintf(ruta, sizeof ruta, "%s/%s", dir_set, a->nombre);
    if (!existe(ruta)) snprintf(ruta, sizeof ruta, "%s/%s", padre, a->nombre);

    u8 *buf = malloc(a->tam + 1);
    if (!buf) { snprintf(err, errn, "sin memoria"); return NULL; }

    size_t n = leer(ruta, buf, a->tam);
    if (n == (size_t)-1) {
        snprintf(err, errn, "no se pudo abrir %s", ruta);
    } else if (n != a->tam) {
        snprintf(err, errn, "%s: tamaño %lu, se esperaba %lu", a->nombre, (unsigned long)n, (unsigned long)a->tam);
    } else {
        uint32_t crc = crc32_calcular(buf, a->tam);
        char hex[41];
        sha1_hex(buf, a->tam, hex);
        if (crc != a->crc)
            snprintf(err, errn, "%s: CRC-32 %08lx, se esperaba %08lx", a->nombre, (unsigned long)crc, (unsigned long)a->crc);
        else if (strcmp(hex, a->sha1) != 0)
            snprintf(err, errn, "%s: SHA-1 %s, se esperaba %s", a->nombre, hex, a->sha1);
        else
            return buf;
    }
    free(buf);
    return NULL;
}

/* La carpeta propia del set: la del padre para xmen, y padre/set para los clones */
static void carpeta_del_set(char *dir, size_t n, const char *padre, int idx)
{
    if (idx == 0) snprintf(dir, n, "%s", padre);
    else snprintf(dir, n, "%s/%s", padre, sets[idx].set);
}

int xmen_cargar_set(Xmen *g, const char *carpeta, const char *set, char *err, size_t errn)
{
    int idx = indice_set(set);
    if (idx < 0) { snprintf(err, errn, "set desconocido: %s", set); return 1; }
    char dir[1024];
    carpeta_del_set(dir, sizeof dir, carpeta, idx);

    /* Primero se leen y comprueban todos: si uno falla, no se toca la placa */
    u8 *dat[N_COMUNES + 3] = { NULL };
    const Archivo *lista[N_COMUNES + 3];
    for (int i = 0; i < N_COMUNES; i++) lista[i] = &comunes[i];
    lista[N_COMUNES] = &sets[idx].prog[0];
    lista[N_COMUNES + 1] = &sets[idx].prog[1];
    lista[N_COMUNES + 2] = &sets[idx].nv;

    int malo = 0;
    for (int i = 0; i < N_COMUNES + 3 && !malo; i++) {
        dat[i] = cargar_verificado(carpeta, dir, lista[i], err, errn);
        malo = !dat[i];
    }
    if (!malo) {
        memset(g->rom, 0, sizeof g->rom);
        xmen_entrelazar(g->rom, dat[N_COMUNES], dat[N_COMUNES + 1], 0x20000);
        xmen_entrelazar(g->rom + 0x80000, dat[C_PROG_PAR], dat[C_PROG_IMPAR], 0x40000);
        memcpy(g->zrom, dat[C_Z80], XM_ZROM_TAM);
        xmen_entrelazar_palabras(g->tiles, dat[C_TILES0], 0x100000, 4, 0);
        xmen_entrelazar_palabras(g->tiles, dat[C_TILES1], 0x100000, 4, 2);
        for (int k = 0; k < 4; k++)     /* a09, a10, a12, a11: en los bytes 0, 2, 4 y 6 de cada grupo de 8 */
            xmen_entrelazar_palabras(g->sprites, dat[C_SPR0 + k], 0x100000, 8, (size_t)k * 2);
        memcpy(g->pcm, dat[C_PCM], XM_PCM_TAM);
        memcpy(g->nv_fabrica, dat[N_COMUNES + 2], XM_NV_TAM);
    }
    for (int i = 0; i < N_COMUNES + 3; i++) free(dat[i]);
    return malo;
}

int xmen_cargar_imagen(Xmen *g, const char *ruta, char *err, size_t errn)
{
    u8 *buf = malloc(XM_ROM_TAM + 1);
    if (!buf) { snprintf(err, errn, "sin memoria"); return 1; }
    size_t n = leer(ruta, buf, XM_ROM_TAM);
    if (n == (size_t)-1) { snprintf(err, errn, "no se pudo abrir %s", ruta); free(buf); return 1; }
    if (n < 8 || n > XM_ROM_TAM) {
        snprintf(err, errn, "%s: una imagen del programa mide de 8 a %u bytes, no %lu", ruta, (unsigned)XM_ROM_TAM, (unsigned long)n);
        free(buf);
        return 1;
    }
    memset(g->rom, 0, sizeof g->rom);
    memcpy(g->rom, buf, n);
    memset(g->zrom, 0, sizeof g->zrom);
    memset(g->tiles, 0, sizeof g->tiles);
    memset(g->sprites, 0, sizeof g->sprites);
    memset(g->pcm, 0, sizeof g->pcm);
    memset(g->nv_fabrica, 0xFF, sizeof g->nv_fabrica);
    free(buf);
    return 0;
}
