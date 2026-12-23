/*
 * Carga de los sets de CPS1 (ver cps1_load.h). Las formas de carga se dedujeron comparando cada archivo con las regiones que
 * arma MAME 0.289 (placas/cps1/mame/volcar_regiones.lua); las pruebas repiten esa comparación set por set.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cps1_es.h"
#include "cps1_load.h"
#include "cps1_sonido.h"
#include "cps1_video.h"
#include "crc32.h"
#include "sha1.h"

const Cps1Set *cps1_buscar_set(const Cps1Juego *j, const char *set)
{
    for (int i = 0; i < j->n; i++)
        if (strcmp(j->sets[i].set, set) == 0) return &j->sets[i];
    return NULL;
}

/* ¿Son el mismo archivo? Dos filas pueden pedir el mismo nombre con otro contenido */
static int mismo_archivo(const Cps1Trozo *a, const Cps1Trozo *b)
{
    return a->tam == b->tam && strcmp(a->nombre, b->nombre) == 0 && strcmp(a->sha1, b->sha1) == 0;
}

int cps1_archivos(const Cps1Set *s)
{
    int n = 0;
    for (int i = 0; i < s->n; i++) {
        int k = 0;
        while (k < i && !mismo_archivo(&s->trozos[k], &s->trozos[i])) k++;
        n += k == i;
    }
    return n;
}

/* Dirección, desde el principio del trozo, donde queda su byte k */
static uint64_t destino(int modo, uint32_t k)
{
    switch (modo) {
    case CPS1_INTERCAMBIO:   return k ^ 1u;
    case CPS1_BYTE:          return 2u * (uint64_t)k;
    case CPS1_PALABRA64:     return 4u * (uint64_t)(k & ~1u) + (k & 1u);
    case CPS1_BYTE64:        return 8u * (uint64_t)k;
    case CPS1_PARES64:       return 4u * (uint64_t)(k & ~1u) + 2u * (k & 1u);
    default:                 return k;
    }
}

int cps1_colocar(uint8_t *region, uint32_t tam_region, const Cps1Trozo *t, const uint8_t *datos)
{
    if (t->modo > CPS1_PARES64 || t->largo < 2 || (t->largo & 1) || t->desde > t->tam || t->largo > t->tam - t->desde) return 1;
    /* el byte que queda más lejos es el último, salvo en el intercambio, que cambia de sitio los dos últimos */
    uint64_t ultimo = t->modo == CPS1_INTERCAMBIO ? t->largo - 1u : destino(t->modo, t->largo - 1u);
    if ((uint64_t)t->desp + ultimo >= tam_region) return 1;

    const uint8_t *d = datos + t->desde;
    uint8_t *o = region + t->desp;
    for (uint32_t k = 0; k < t->largo; k++) {
        uint8_t v = d[k];
        if (t->bits07) v = (uint8_t)((v & 0x7Eu) | (v >> 7) | (v << 7));
        o[destino(t->modo, k)] = v;
    }
    return 0;
}

uint32_t cps1_tam_programa(const Cps1Set *s)
{
    uint64_t fin = 0;
    for (int i = 0; i < s->n; i++) {
        const Cps1Trozo *t = &s->trozos[i];
        if (t->region != CPS1_REG_PROG) continue;
        uint64_t ultimo = t->modo == CPS1_INTERCAMBIO ? t->largo - 1u : destino(t->modo, t->largo - 1u);
        if (t->desp + ultimo + 1 > fin) fin = t->desp + ultimo + 1;
    }
    return (uint32_t)((fin + 1) & ~(uint64_t)1);
}

/* Comprueba lo que hay en `ruta` contra el archivo de la tabla. Deja los bytes en `d` (a->tam + 1 bytes). 1 si coincide;
 * 0 si no existe; -1 si existe y no coincide (con el motivo en err). */
static int probar(const char *ruta, const Cps1Trozo *a, uint8_t *d, char *err, size_t errn)
{
    FILE *f = fopen(ruta, "rb");
    if (!f) return 0;
    size_t n = fread(d, 1, (size_t)a->tam + 1, f);
    fclose(f);

    if (n != a->tam) {
        snprintf(err, errn, "%s: se esperaban %u bytes y %s", ruta, (unsigned)a->tam, n > a->tam ? "sobran" : "faltan");
        return -1;
    }
    uint32_t crc = crc32_calcular(d, n);
    if (crc != a->crc) {
        snprintf(err, errn, "%s: CRC-32 %08x, se esperaba %08x", ruta, (unsigned)crc, (unsigned)a->crc);
        return -1;
    }
    char sha[41];
    sha1_hex(d, n, sha);
    if (strcmp(sha, a->sha1) != 0) {
        snprintf(err, errn, "%s: SHA-1 %s, se esperaba %s", ruta, sha, a->sha1);
        return -1;
    }
    return 1;
}

/* La i-ésima carpeta donde puede estar un archivo del set: la del clon, la del padre y las de los demás sets (hay clones que
 * comparten archivos entre sí). Devuelve 0 cuando ya no hay más. */
static int carpeta_candidata(const Cps1Juego *j, const char *carpeta, const char *set, int i, char *dir, size_t dirn)
{
    if (i == 0) snprintf(dir, dirn, "%s/%s", carpeta, set);
    else if (i == 1) snprintf(dir, dirn, "%s", carpeta);
    else if (i - 2 < j->n) snprintf(dir, dirn, "%s/%s", carpeta, j->sets[i - 2].set);
    else return 0;
    return 1;
}

/* Busca y comprueba un archivo; devuelve sus bytes (que hay que liberar) o NULL con el mensaje en err. Se queda con el
 * primero cuyo tamaño, CRC-32 y SHA-1 coinciden: el mismo nombre puede tener otro contenido en la carpeta de otro clon. */
static uint8_t *leer_verificado(const Cps1Juego *j, const char *carpeta, const char *set, const Cps1Trozo *a, char *err,
                                size_t errn)
{
    uint8_t *d = malloc((size_t)a->tam + 1);
    if (!d) { snprintf(err, errn, "sin memoria"); return NULL; }

    char dir[1024], ruta[1200], motivo[1300] = "";
    const char *nombres[2] = { a->nombre, a->merge };
    for (int i = 0; carpeta_candidata(j, carpeta, set, i, dir, sizeof dir); i++) {
        for (int k = 0; k < 2; k++) {
            if (!nombres[k]) continue;
            snprintf(ruta, sizeof ruta, "%s/%s", dir, nombres[k]);
            char este[1300];
            int r = probar(ruta, a, d, este, sizeof este);
            if (r == 1) return d;
            if (r < 0 && !motivo[0]) snprintf(motivo, sizeof motivo, "%s", este);
        }
    }
    if (motivo[0]) snprintf(err, errn, "%s", motivo);
    else snprintf(err, errn, "no se pudo abrir %s/%s/%s", carpeta, set, a->nombre);
    free(d);
    return NULL;
}

int cps1_cargar_set(Cps1 *g, const Cps1Juego *j, const char *carpeta, const char *set, char *err, size_t errn)
{
    const Cps1Set *s = cps1_buscar_set(j, set);
    if (!s) {
        snprintf(err, errn, "%s no es un set de %s", set, j->id);
        return 1;
    }

    cps1_liberar(g);
    g->placa = cps1_es_placa(set);
    if (!g->placa) {
        snprintf(err, errn, "%s: no tiene perfil de E/S (placas/cps1/src/cps1_es.c)", set);
        return 1;
    }
    g->video = cps1_video_cfg(set);
    if (!g->video) {
        snprintf(err, errn, "%s: no tiene perfil de vídeo (placas/cps1/src/cps1_video.c)", set);
        return 1;
    }
    g->linea = 64u * (u32)j->mhz;           /* una línea dura 64 µs */
    g->gfx = calloc(s->gfx_tam, 1);
    if (s->ram_extra) g->ext = calloc(CPS1_EXT_TAM + CPS1_EXT2_TAM, 1);
    if (!g->gfx || (s->ram_extra && !g->ext) || cps1_sonido_crear(g)) {
        snprintf(err, errn, "sin memoria");
        cps1_liberar(g);
        return 1;
    }
    g->gfx_tam = s->gfx_tam;
    memset(g->rom, 0, sizeof g->rom);
    memset(g->zrom, 0, sizeof g->zrom);
    memset(g->oki, 0, sizeof g->oki);

    uint8_t *d = NULL;                  /* el último archivo leído: sus trozos van seguidos en la tabla */
    const Cps1Trozo *leido = NULL;
    int malo = 0;
    for (int i = 0; !malo && i < s->n; i++) {
        const Cps1Trozo *t = &s->trozos[i];
        uint8_t *region = NULL;
        uint32_t tam_region = 0;
        switch (t->region) {
        case CPS1_REG_PROG: region = g->rom;  tam_region = CPS1_PROG_TAM; break;
        case CPS1_REG_GFX:  region = g->gfx;  tam_region = g->gfx_tam;    break;
        case CPS1_REG_Z80:  region = g->zrom; tam_region = CPS1_Z80_TAM;  break;
        case CPS1_REG_OKI:  region = g->oki;  tam_region = CPS1_OKI_TAM;  break;
        }
        if (!region) {
            snprintf(err, errn, "%s: región desconocida en la tabla", t->nombre);
            malo = 1;
            break;
        }
        if (!leido || !mismo_archivo(leido, t)) {
            free(d);
            d = leer_verificado(j, carpeta, set, t, err, errn);
            leido = t;
            if (!d) { malo = 1; break; }
        }
        if (cps1_colocar(region, tam_region, t, d)) {
            snprintf(err, errn, "%s: no cabe en su región (tabla mal formada)", t->nombre);
            malo = 1;
        }
    }
    free(d);
    if (malo) cps1_liberar(g);
    return malo;
}

int cps1_cargar_imagen(Cps1 *g, const char *ruta, char *err, size_t errn)
{
    FILE *f = fopen(ruta, "rb");
    if (!f) { snprintf(err, errn, "no se pudo abrir %s", ruta); return 1; }
    memset(g->rom, 0, sizeof g->rom);
    size_t n = fread(g->rom, 1, sizeof g->rom, f);
    int sobra = fgetc(f) != EOF;
    fclose(f);
    if (n < 8 || sobra) { snprintf(err, errn, "%s: la imagen debe medir entre 8 bytes y 4 MiB", ruta); return 1; }
    return 0;
}

void cps1_liberar(Cps1 *g)
{
    free(g->gfx);
    free(g->ext);
    cps1_sonido_destruir(g);
    g->gfx = NULL;
    g->gfx_tam = 0;
    g->ext = NULL;
}
