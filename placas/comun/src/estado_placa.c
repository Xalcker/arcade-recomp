/*
 * El estado guardado de una placa. Ver estado_placa.h.
 *
 * El archivo lleva un solo bloque: los tramos, uno detrás de otro. Se arma en una copia (los apartes a cero y los anillos
 * recortados) y se carga al revés: se desempaqueta en una copia, se le ponen los apartes que tiene la placa y solo entonces se
 * escribe encima.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "crc32.h"
#include "estado.h"
#include "estado_placa.h"

#define PASADO 64u      /* muestras de un chip anteriores a la mezcla que el remuestreador todavía mira */

void estado_tramo(EstadoPlaca *e, void *dir, size_t tam)
{
    if (e->n_tramos == ESTADO_TRAMOS) { e->sobran++; return; }
    e->tramos[e->n_tramos].dir = dir;
    e->tramos[e->n_tramos++].tam = tam;
}

static void aparte(EstadoPlaca *e, void *dir, size_t tam, int se_escribe)
{
    if (e->n_apartes == ESTADO_APARTES) { e->sobran++; return; }
    e->apartes[e->n_apartes].dir = dir;
    e->apartes[e->n_apartes].tam = tam;
    e->apartes[e->n_apartes++].se_escribe = se_escribe;
}

void estado_aparte(EstadoPlaca *e, void *dir, size_t tam) { aparte(e, dir, tam, 0); }
void estado_del_gabinete(EstadoPlaca *e, void *dir, size_t tam) { aparte(e, dir, tam, 1); }

void estado_anillo(EstadoPlaca *e, void *dir, size_t elem, uint32_t n, uint64_t desde, uint64_t hasta)
{
    if (e->n_anillos == ESTADO_ANILLOS) { e->sobran++; return; }
    e->anillos[e->n_anillos].dir = dir;
    e->anillos[e->n_anillos].elem = elem;
    e->anillos[e->n_anillos].n = n;
    e->anillos[e->n_anillos].desde = desde;
    e->anillos[e->n_anillos++].hasta = hasta;
}

uint64_t estado_flujo_desde(uint64_t mezcladas, uint64_t fs, uint64_t ft)
{
    const uint64_t usadas = ft ? mezcladas * fs / ft : 0;
    return usadas > PASADO ? usadas - PASADO : 0;
}

static size_t tam_bloque(const EstadoPlaca *e)
{
    size_t n = 0;
    for (int i = 0; i < e->n_tramos; i++) n += e->tramos[i].tam;
    return n;
}

/* Dónde está en el bloque b lo que la placa tiene en `dir`, o NULL si los `tam` bytes no son de un tramo */
static uint8_t *en_el_bloque(const EstadoPlaca *e, uint8_t *b, const void *dir, size_t tam)
{
    const uintptr_t d = (uintptr_t)dir;
    for (int i = 0; i < e->n_tramos; i++) {
        const uintptr_t t = (uintptr_t)e->tramos[i].dir;
        if (d >= t && d - t < e->tramos[i].tam && tam <= e->tramos[i].tam - (d - t)) return b + (d - t);
        b += e->tramos[i].tam;
    }
    return NULL;
}

/* Pone a cero los elementos del anillo que no están en [desde, hasta) */
static void recortar(uint8_t *anillo, size_t elem, uint32_t n, uint64_t desde, uint64_t hasta)
{
    if (hasta > desde && hasta - desde >= n) return;
    const uint32_t vivos = hasta > desde ? (uint32_t)(hasta - desde) : 0;
    const uint32_t ini = (uint32_t)(hasta % n), sobran = n - vivos;        /* desde el siguiente al último, dando la vuelta */
    const uint32_t hasta_el_final = sobran < n - ini ? sobran : n - ini;
    memset(anillo + ini * elem, 0, hasta_el_final * elem);
    memset(anillo, 0, (sobran - hasta_el_final) * elem);
}

static uint32_t programa(const EstadoPlaca *e) { return e->rom ? crc32_calcular(e->rom, e->rom_tam) : e->programa; }

size_t estado_placa_tam(const EstadoPlaca *e)
{
    const size_t n = tam_bloque(e);
    return e->formato ? e->formato->cota(n) : estado_cota(n);
}

size_t estado_placa_escribir(const EstadoPlaca *e, uint8_t *dst, size_t cabe)
{
    if (e->sobran || cabe < estado_placa_tam(e)) return 0;
    const size_t n = tam_bloque(e);
    uint8_t *b = malloc(n);
    if (!b) return 0;
    size_t o = 0, escritos = 0;
    int mal = 0;
    for (int i = 0; i < e->n_tramos; i++) {
        memcpy(b + o, e->tramos[i].dir, e->tramos[i].tam);
        o += e->tramos[i].tam;
    }
    for (int i = 0; i < e->n_apartes; i++) {
        uint8_t *p = en_el_bloque(e, b, e->apartes[i].dir, e->apartes[i].tam);
        if (!p) mal = 1;
        else if (!e->apartes[i].se_escribe) memset(p, 0, e->apartes[i].tam);
    }
    for (int i = 0; i < e->n_anillos; i++) {
        uint8_t *p = en_el_bloque(e, b, e->anillos[i].dir, e->anillos[i].n * e->anillos[i].elem);
        if (!p) mal = 1;
        else recortar(p, e->anillos[i].elem, e->anillos[i].n, e->anillos[i].desde, e->anillos[i].hasta);
    }
    if (!mal)
        escritos = e->formato ? e->formato->escribir(dst, cabe, programa(e), b, n)
                              : estado_empaquetar(dst, cabe, e->magia, e->version, programa(e), b, n);
    free(b);
    return escritos;
}

int estado_placa_leer(const EstadoPlaca *e, const uint8_t *src, size_t tam, char *err, size_t errn)
{
    if (e->sobran) { snprintf(err, errn, "la placa describe mal su estado"); return 1; }
    const size_t n = tam_bloque(e);
    uint8_t *b = malloc(n);
    if (!b) { snprintf(err, errn, "sin memoria"); return 1; }
    int mal = e->formato ? e->formato->leer(b, n, src, tam, programa(e), err, errn)
                         : estado_desempaquetar(b, n, src, tam, e->magia, e->version, programa(e), err, errn);
    for (int i = 0; i < e->n_apartes && !mal; i++) {
        uint8_t *p = en_el_bloque(e, b, e->apartes[i].dir, e->apartes[i].tam);
        if (p) memcpy(p, e->apartes[i].dir, e->apartes[i].tam);
        else { snprintf(err, errn, "la placa describe mal su estado"); mal = 1; }
    }
    size_t o = 0;
    for (int i = 0; i < e->n_tramos && !mal; i++) {
        memcpy(e->tramos[i].dir, b + o, e->tramos[i].tam);
        o += e->tramos[i].tam;
    }
    free(b);
    return mal;
}

int estado_placa_guardar(const EstadoPlaca *e, const char *ruta, char *err, size_t errn)
{
    const size_t cabe = estado_placa_tam(e);
    uint8_t *buf = malloc(cabe);
    const size_t n = buf ? estado_placa_escribir(e, buf, cabe) : 0;
    if (!n) {
        snprintf(err, errn, buf ? "sin memoria, o la placa describe mal su estado" : "sin memoria");
        free(buf);
        return 1;
    }
    int mal = 0;
    FILE *f = fopen(ruta, "wb");
    if (!f) { snprintf(err, errn, "no se pudo crear %s", ruta); mal = 1; }
    else {
        if (fwrite(buf, 1, n, f) != n) mal = 1;
        if (fclose(f) != 0) mal = 1;
        if (mal) snprintf(err, errn, "no se pudo escribir %s", ruta);
    }
    free(buf);
    return mal;
}

int estado_placa_cargar(const EstadoPlaca *e, const char *ruta, char *err, size_t errn)
{
    FILE *f = fopen(ruta, "rb");
    if (!f) { snprintf(err, errn, "no se pudo abrir %s", ruta); return 1; }
    const size_t cabe = estado_placa_tam(e) + 1u;       /* un byte de más: a uno demasiado grande se le nota */
    uint8_t *buf = malloc(cabe);
    const size_t n = buf ? fread(buf, 1, cabe, f) : 0;
    fclose(f);
    char mal[200] = "sin memoria";
    const int res = buf ? estado_placa_leer(e, buf, n, mal, sizeof mal) : 1;
    if (res) snprintf(err, errn, "%s: %s", ruta, mal);
    free(buf);
    return res;
}
