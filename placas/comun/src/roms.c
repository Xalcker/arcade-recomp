/*
 * Carga de los sets de una placa (ver roms.h). Las formas de carga se dedujeron comparando cada archivo con las regiones que
 * arma MAME 0.289; las pruebas de cada placa repiten esa comparación set por set.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "crc32.h"
#include "roms.h"
#include "sha1.h"
#include "zip.h"

const char *roms_nombre(const ArcadeSets *j, int i)
{
    return i >= 0 && i < j->n ? j->sets[i].set : NULL;
}

/* El trozo i-ésimo de un set, en el orden en que se aplican: los comunes y después los suyos */
static const RomTrozo *trozo(const ArcadeSets *j, const ArcadeSet *s, int i)
{
    return i < j->n_comunes ? &j->comunes[i] : &s->trozos[i - j->n_comunes];
}

/* ¿Son el mismo archivo? Dos filas pueden pedir el mismo nombre con otro contenido */
static int mismo_archivo(const RomTrozo *a, const RomTrozo *b)
{
    return a->tam == b->tam && strcmp(a->nombre, b->nombre) == 0 && strcmp(a->sha1, b->sha1) == 0;
}

int roms_archivos(const ArcadeSets *j, const ArcadeSet *s)
{
    int n = 0;
    for (int i = 0; i < j->n_comunes + s->n; i++) {
        int k = 0;
        while (k < i && !mismo_archivo(trozo(j, s, k), trozo(j, s, i))) k++;
        n += k == i;
    }
    return n;
}

/* Dirección, desde el principio del trozo, donde queda su byte k */
static uint64_t destino(int modo, uint32_t k)
{
    switch (modo) {
    case ROM_INTERCAMBIO:   return k ^ 1u;
    case ROM_BYTE:          return 2u * (uint64_t)k;
    case ROM_PALABRA32:     return 2u * (uint64_t)(k & ~1u) + (k & 1u);
    case ROM_PALABRA64:     return 4u * (uint64_t)(k & ~1u) + (k & 1u);
    case ROM_BYTE64:        return 8u * (uint64_t)k;
    case ROM_PARES64:       return 4u * (uint64_t)(k & ~1u) + 2u * (k & 1u);
    default:                return k;
    }
}

/* El byte de su región que queda más lejos: el del último byte, salvo en el intercambio, que cambia de sitio los dos últimos */
static uint64_t ultimo(const RomTrozo *t)
{
    return t->desp + (t->modo == ROM_INTERCAMBIO ? t->largo - 1u : destino(t->modo, t->largo - 1u));
}

static int cabe(const RomTrozo *t, uint32_t tam_region)
{
    return t->modo < ROM_MODOS && t->largo >= 2 && !(t->largo & 1) && t->desde <= t->tam && t->largo <= t->tam - t->desde &&
           ultimo(t) < tam_region;
}

int roms_colocar(uint8_t *region, uint32_t tam_region, const RomTrozo *t, const uint8_t *datos)
{
    if (!cabe(t, tam_region)) return 1;
    const uint8_t *d = datos + t->desde;
    uint8_t *o = region + t->desp;
    for (uint32_t k = 0; k < t->largo; k++) {
        uint8_t v = d[k];
        if (t->bits07) v = (uint8_t)((v & 0x7Eu) | (v >> 7) | (v << 7));
        o[destino(t->modo, k)] = v;
    }
    return 0;
}

uint32_t roms_fin(const ArcadeSets *j, const ArcadeSet *s, int region)
{
    uint64_t fin = 0;
    for (int i = 0; i < j->n_comunes + s->n; i++) {
        const RomTrozo *t = trozo(j, s, i);
        if (t->region == region && ultimo(t) + 1 > fin) fin = ultimo(t) + 1;
    }
    return (uint32_t)((fin + 1) & ~(uint64_t)1);
}

/* Lee el archivo en `d`, hasta `maximo` bytes, y lo cierra. Devuelve cuánto mide, que puede ser más */
static unsigned long leer(FILE *f, uint8_t *d, uint32_t maximo)
{
    unsigned long n = (unsigned long)fread(d, 1, maximo, f);
    if (n == maximo && fgetc(f) != EOF) {
        long fin = fseek(f, 0, SEEK_END) ? -1 : ftell(f);
        n = fin > (long)n ? (unsigned long)fin : n + 1;
    }
    fclose(f);
    return n;
}

/* 1 si los bytes de `d`, que ya son los del CRC-32 de la tabla, tienen también su SHA-1; si no, -1 y el motivo en err */
static int probar_sha1(const uint8_t *d, const RomTrozo *a, const char *ruta, char *err, size_t errn)
{
    char sha[41];
    sha1_hex(d, a->tam, sha);
    if (strcmp(sha, a->sha1) == 0) return 1;
    snprintf(err, errn, "%s: SHA-1 %s, se esperaba %s (%s)", a->nombre, sha, a->sha1, ruta);
    return -1;
}

/* Comprueba lo que hay en `ruta` contra el archivo de la tabla. Deja los bytes en `d` (a->tam bytes). 1 si coincide; 0 si no
 * existe; -1 si existe y no coincide (con el motivo en err). */
static int probar(const char *ruta, const RomTrozo *a, uint8_t *d, char *err, size_t errn)
{
    FILE *f = fopen(ruta, "rb");
    if (!f) return 0;
    unsigned long n = leer(f, d, a->tam);
    if (n != a->tam) {
        snprintf(err, errn, "%s: tamaño %lu, se esperaba %lu (%s)", a->nombre, n, (unsigned long)a->tam, ruta);
        return -1;
    }
    uint32_t crc = crc32_calcular(d, n);
    if (crc != a->crc) {
        snprintf(err, errn, "%s: CRC-32 %08lx, se esperaba %08lx (%s)", a->nombre, (unsigned long)crc, (unsigned long)a->crc, ruta);
        return -1;
    }
    return probar_sha1(d, a, ruta, err, errn);
}

/* La i-ésima carpeta donde puede estar un archivo del set: la del clon, la del padre y las de los demás sets. Devuelve 0
 * cuando ya no hay más. */
static int carpeta_candidata(const ArcadeSets *j, const char *carpeta, const char *set, int i, char *dir, size_t dirn)
{
    if (i == 0) snprintf(dir, dirn, "%s/%s", carpeta, set);
    else if (i == 1) snprintf(dir, dirn, "%s", carpeta);
    else if (i - 2 < j->n) snprintf(dir, dirn, "%s/%s", carpeta, j->sets[i - 2].set);
    else return 0;
    return 1;
}

/* Con qué nombres puede estar un archivo: el suyo, el que tiene en el padre y los que lleva en los demás sets, que a veces es el mismo
 * con otro. El de un dispositivo, además, a secas y junto a la carpeta (se arma en `junto`). Devuelve cuántos son */
#define NOMBRES 32
static int nombres_de(const ArcadeSets *j, const RomTrozo *a, const char *nombre[NOMBRES], char *junto, size_t junton)
{
    const char *de_dispositivo = strchr(a->nombre, '/');
    int n = 0;
    nombre[n++] = a->nombre;
    if (a->merge) nombre[n++] = a->merge;
    if (de_dispositivo) {
        snprintf(junto, junton, "../%s", a->nombre);
        nombre[n++] = de_dispositivo + 1;
        nombre[n++] = junto;
    }
    for (int s = 0; s < j->n; s++)
        for (int i = 0; i < j->sets[s].n && n < NOMBRES; i++) {
            const RomTrozo *t = &j->sets[s].trozos[i];
            if (t->crc != a->crc || t->tam != a->tam || strcmp(t->sha1, a->sha1)) continue;
            int k = 0;
            while (k < n && strcmp(nombre[k], t->nombre)) k++;
            if (k == n) nombre[n++] = t->nombre;
        }
    return n;
}

/* Los .zip donde puede estar un archivo del set: el suyo, el del padre, los de los demás sets y los de sus dispositivos. 0 si va bien */
static int zips_de(Zips *z, const ArcadeSets *j, const char *carpeta, const ArcadeSet *s)
{
    zips_empezar(z, carpeta);
    int mal = zips_agregar(z, s->set);
    for (int i = 0; i < j->n; i++) mal |= zips_agregar(z, j->sets[i].set);
    for (int i = 0; i < j->n_comunes + s->n; i++) mal |= zips_agregar_dispositivo(z, trozo(j, s, i)->nombre);
    return mal;
}

/* Busca y comprueba un archivo, suelto y después en los .zip; devuelve sus bytes (que hay que liberar) o NULL con el mensaje en err.
 * Se queda con el primero que coincide: el mismo nombre puede tener otro contenido en la carpeta de otro clon. */
static uint8_t *leer_verificado(const ArcadeSets *j, const char *carpeta, const char *set, const RomTrozo *a, Zips *zips, char *err,
                                size_t errn)
{
    uint8_t *d = malloc(a->tam);
    if (!d) { snprintf(err, errn, "sin memoria"); return NULL; }

    char dir[1024], ruta[1200], motivo[1500] = "", junto[200];
    const char *nombre[NOMBRES];
    const int nombres = nombres_de(j, a, nombre, junto, sizeof junto);
    for (int i = 0; carpeta_candidata(j, carpeta, set, i, dir, sizeof dir); i++) {
        for (int k = 0; k < nombres; k++) {
            snprintf(ruta, sizeof ruta, "%s/%s", dir, nombre[k]);
            char este[1500];
            int r = probar(ruta, a, d, este, sizeof este);
            if (r == 1) return d;
            if (r < 0 && !motivo[0]) snprintf(motivo, sizeof motivo, "%s", este);
        }
    }
    if (zips_leer(zips, a->tam, a->crc, d)) {
        char este[1500];
        if (probar_sha1(d, a, "en un .zip", este, sizeof este) == 1) return d;
        if (!motivo[0]) snprintf(motivo, sizeof motivo, "%s", este);
    }
    if (motivo[0]) snprintf(err, errn, "%s", motivo);
    else if (zips->motivo[0]) snprintf(err, errn, "%s: no está, y %s", a->nombre, zips->motivo);
    else if (zips->abiertos) snprintf(err, errn, "%s (CRC-32 %08lx): no está en %s, ni suelto ni en los .zip del juego", a->nombre,
                                      (unsigned long)a->crc, carpeta);
    else snprintf(err, errn, "no se pudo abrir %s/%s/%s", carpeta, set, a->nombre);
    free(d);
    return NULL;
}

int roms_cargar(const ArcadeSets *j, const char *carpeta, const char *set, const RomRegion *regiones, int n_regiones, char *err,
                size_t errn)
{
    const ArcadeSet *s = arcade_set(j, set, err, errn);
    if (!s) return 1;
    int n = j->n_comunes + s->n, malo = 0;
    /* Los bytes del archivo de cada trozo; los de un archivo que ya se leyó son los mismos, y los suelta quien los leyó */
    struct { uint8_t *datos; int leido; } *archivo = calloc((size_t)n, sizeof *archivo);
    Zips zips;
    if (zips_de(&zips, j, carpeta, s) || !archivo) { snprintf(err, errn, "sin memoria"); malo = 1; }

    for (int i = 0; i < n && !malo; i++) {
        const RomTrozo *t = trozo(j, s, i);
        if (t->region >= n_regiones || (regiones[t->region].tam && !cabe(t, regiones[t->region].tam))) {
            snprintf(err, errn, "%s: no cabe en su región (tabla mal formada)", t->nombre);
            malo = 1;
        } else if (regiones[t->region].tam) {
            int k = 0;
            while (k < i && !(archivo[k].datos && mismo_archivo(trozo(j, s, k), t))) k++;
            archivo[i].leido = k == i;
            archivo[i].datos = k < i ? archivo[k].datos : leer_verificado(j, carpeta, set, t, &zips, err, errn);
            malo = !archivo[i].datos;
        }
    }

    if (!malo) {
        for (int r = 0; r < n_regiones; r++)
            if (regiones[r].datos && regiones[r].tam) memset(regiones[r].datos, 0, regiones[r].tam);
        for (int i = 0; i < n; i++) {
            const RomTrozo *t = trozo(j, s, i);
            const RomRegion *r = &regiones[t->region];
            if (r->datos && r->tam) roms_colocar(r->datos, r->tam, t, archivo[i].datos);
        }
    }
    for (int i = 0; archivo && i < n; i++)
        if (archivo[i].leido) free(archivo[i].datos);
    free(archivo);
    zips_libre(&zips);
    return malo;
}

int roms_imagen(const char *ruta, uint32_t maximo, const RomRegion *regiones, int n_regiones, char *err, size_t errn)
{
    uint8_t *d = malloc(maximo);
    if (!d) { snprintf(err, errn, "sin memoria"); return 1; }
    FILE *f = fopen(ruta, "rb");
    if (!f) { snprintf(err, errn, "no se pudo abrir %s", ruta); free(d); return 1; }
    unsigned long n = leer(f, d, maximo);
    if (n < 8 || n > maximo) {
        snprintf(err, errn, "%s: una imagen del programa mide de 8 a %lu bytes, no %lu", ruta, (unsigned long)maximo, n);
        free(d);
        return 1;
    }
    for (int r = 0; r < n_regiones; r++)
        if (regiones[r].datos && regiones[r].tam) memset(regiones[r].datos, 0, regiones[r].tam);
    memcpy(regiones[0].datos, d, n);
    free(d);
    return 0;
}
