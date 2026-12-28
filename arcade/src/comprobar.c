#include <SDL3/SDL.h>
#include <stdio.h>
#include <string.h>

#include "comprobar.h"
#include "crc32.h"
#include "zip.h"

int hay_carpeta(const char *ruta)
{
    SDL_PathInfo info;
    return SDL_GetPathInfo(ruta, &info) && info.type == SDL_PATHTYPE_DIRECTORY;
}

int hay_archivo(const char *ruta)
{
    SDL_PathInfo info;
    return SDL_GetPathInfo(ruta, &info) && info.type == SDL_PATHTYPE_FILE;
}

/* Dónde mira el cargador, en su orden: la carpeta del set, la que se le da y las de los demás sets. Solo las que existen */
typedef struct {
    const char *nombre[256];    /* NULL: la que se le da */
    int n;
} Sitios;

static void sitio(Sitios *t, const char *carpeta, const char *set)
{
    char ruta[RUTA_MAX + 64];
    snprintf(ruta, sizeof ruta, "%s/%s", carpeta, set);
    if (t->n < (int)SDL_arraysize(t->nombre) && hay_carpeta(ruta)) t->nombre[t->n++] = set;
}

static void sitios_de(Sitios *t, const CatJuego *j, const CatSet *s, const char *carpeta)
{
    t->n = 0;
    sitio(t, carpeta, s->set);
    t->nombre[t->n++] = NULL;
    for (int i = 0; i < j->n; i++)
        if (&j->sets[i] != s) sitio(t, carpeta, j->sets[i].set);
}

/* 1 si es el archivo de la ficha; 0 si no existe o es otro, y entonces dice en `otro` qué tiene de distinto */
static int mirar(const char *ruta, const CatRom *r, int a_fondo, char *otro, size_t n)
{
    SDL_PathInfo info;
    if (!SDL_GetPathInfo(ruta, &info) || info.type != SDL_PATHTYPE_FILE) return 0;
    if (info.size != r->tam) {
        snprintf(otro, n, "%s mide %llu bytes y debería medir %lu", ruta, (unsigned long long)info.size, (unsigned long)r->tam);
        return 0;
    }
    if (!a_fondo) return 1;
    size_t leidos = 0;
    void *datos = SDL_LoadFile(ruta, &leidos);
    if (!datos) { snprintf(otro, n, "no se pudo leer %s", ruta); return 0; }
    uint32_t crc = crc32_calcular(datos, leidos);
    SDL_free(datos);
    if (leidos == r->tam && crc == r->crc) return 1;
    snprintf(otro, n, "%s tiene el CRC %08lx y debería ser %08lx", ruta, (unsigned long)crc, (unsigned long)r->crc);
    return 0;
}

/* 1 si lo trae alguno de los .zip */
static int en_un_zip(Zips *zips, const CatRom *r, int a_fondo)
{
    if (!a_fondo) return zips_leer(zips, r->tam, r->crc, NULL);
    uint8_t *datos = SDL_malloc(r->tam ? r->tam : 1);
    const int si = datos && zips_leer(zips, r->tam, r->crc, datos);
    SDL_free(datos);
    return si;
}

/* 1 si está; si no, `otro` dice qué tiene de distinto el primero que se llama igual o qué .zip no se pudo leer, o queda vacío */
static int esta(const char *carpeta, const Sitios *t, Zips *zips, const CatRom *r, int a_fondo, char *otro, size_t n)
{
    char ruta[RUTA_MAX + 256], este[400];
    otro[0] = 0;
    for (int i = 0; i < t->n; i++)
        for (int k = -1; k < r->n_tambien; k++) {
            const char *nombre = k < 0 ? r->nombre : r->tambien[k];
            if (t->nombre[i]) snprintf(ruta, sizeof ruta, "%s/%s/%s", carpeta, t->nombre[i], nombre);
            else snprintf(ruta, sizeof ruta, "%s/%s", carpeta, nombre);
            este[0] = 0;
            if (mirar(ruta, r, a_fondo, este, sizeof este)) return 1;
            if (!otro[0]) snprintf(otro, n, "%s", este);
        }
    if (en_un_zip(zips, r, a_fondo)) return 1;
    if (!otro[0]) snprintf(otro, n, "%s", zips->motivo);
    return 0;
}

/* Lo que falta si al juego se le da esa carpeta. Devuelve 1 si ahí hay algo de este set: un archivo suyo, uno que se llama como uno de los que
 * faltan y es otro, o su .zip o el de su padre. La ROM de un dispositivo (qsound/dl-1425.bin) no cuenta: la comparten otros juegos */
static int probar_carpeta(const CatJuego *j, const CatSet *s, const char *carpeta, int a_fondo, Comprobacion *r)
{
    Sitios t;
    Zips zips;
    char nombres[200] = "", distinto[400] = "", otro[400];
    sitios_de(&t, j, s, carpeta);
    zips_empezar(&zips, carpeta);                /* en el orden del cargador: el del set, el del padre y los demás */
    int mal = zips_agregar(&zips, s->set);
    for (int i = 0; i < j->n && !mal; i++) mal = zips_agregar(&zips, j->sets[i].set);
    for (int i = 0; i < s->n_roms && !mal; i++) mal = zips_agregar_dispositivo(&zips, s->roms[i].nombre);
    snprintf(r->carpeta, sizeof r->carpeta, "%s", carpeta);
    r->motivo[0] = 0;
    r->faltan = 0;
    r->total = s->n_roms;
    int hay = 0;
    for (int i = 0; i < s->n_roms; i++) {
        if (esta(carpeta, &t, &zips, &s->roms[i], a_fondo, otro, sizeof otro)) {
            hay |= !strchr(s->roms[i].nombre, '/');
            continue;
        }
        if (!distinto[0]) snprintf(distinto, sizeof distinto, "%s", otro);
        size_t n = strlen(nombres);
        if (++r->faltan <= 4) snprintf(nombres + n, sizeof nombres - n, "%s%s", n ? ", " : "", s->roms[i].nombre);
    }
    if (distinto[0])
        snprintf(r->motivo, sizeof r->motivo, "faltan %d de %d archivos: %s", r->faltan, r->total, distinto);
    else if (r->faltan)
        snprintf(r->motivo, sizeof r->motivo, "faltan %d de %d archivos en %s: %s%s", r->faltan, r->total, carpeta, nombres,
                 r->faltan > 4 ? "..." : "");
    const int suyos = s->padre ? 2 : 1;
    hay |= distinto[0] != 0;
    for (int i = 0; i < suyos && i < zips.n; i++) hay |= zips.zip[i].f != NULL;
    zips_libre(&zips);
    return hay;
}

int comprobar_set(const CatJuego *j, const CatSet *s, const char *roms, int a_fondo, Comprobacion *r)
{
    const char *padre = j->sets[0].set;
    char una[RUTA_MAX], ruta[RUTA_MAX + 64], en_7z[RUTA_MAX + 64] = "";
    int algo = 0;                                /* si lo que se dice en `r` es de una carpeta con algo de este set */
    memset(r, 0, sizeof *r);
    r->faltan = r->total = s->n_roms;
    for (int i = 0; !carpetas_dame(roms, i, una, sizeof una); i++) {
        if (!hay_carpeta(una)) continue;
        /* Primero, con los clones dentro del padre; después, cada set en su carpeta o en su .zip */
        for (int k = 0; k < 2; k++) {
            Comprobacion esta_vez;
            if (k) snprintf(ruta, sizeof ruta, "%s", una);
            else snprintf(ruta, sizeof ruta, "%s/%s", una, padre);
            if (strlen(ruta) >= RUTA_MAX || (!k && !hay_carpeta(ruta))) continue;
            int hay = probar_carpeta(j, s, ruta, a_fondo, &esta_vez);
            if (!esta_vez.faltan) { *r = esta_vez; return 0; }
            if (hay && (esta_vez.faltan < r->faltan || !algo)) { *r = esta_vez; algo = 1; }
        }
        const char *suyos[2] = { s->set, padre };
        for (int k = 0; k < 2 && !en_7z[0]; k++) {
            snprintf(ruta, sizeof ruta, "%s/%s.7z", una, suyos[k]);
            if (hay_archivo(ruta)) snprintf(en_7z, sizeof en_7z, "%s", ruta);
        }
    }
    if (algo) return 1;
    if (en_7z[0])
        snprintf(r->motivo, sizeof r->motivo, "%s es un .7z, que no se lee: pásalo a .zip o descomprímelo en una carpeta con su mismo "
                 "nombre", en_7z);
    else
        snprintf(r->motivo, sizeof r->motivo, "no se encontraron las ROM: van en una carpeta llamada %s, o en %s.zip, dentro de una de "
                 "tus carpetas de ROM", padre, padre);
    return 1;
}
