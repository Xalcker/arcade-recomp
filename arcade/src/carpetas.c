#include <stdio.h>
#include <string.h>

#include "carpetas.h"

/* Avanza hasta la siguiente que no esté vacía y dice cuánto mide; NULL si no hay más */
static const char *siguiente(const char *p, size_t *largo)
{
    while (*p == ';') p++;
    *largo = strcspn(p, ";");
    return *largo ? p : NULL;
}

/* Dónde empieza la i-ésima, o NULL */
static const char *buscar(const char *lista, int i, size_t *largo)
{
    const char *p = siguiente(lista, largo);
    while (p && i-- > 0) p = siguiente(p + *largo, largo);
    return p;
}

int carpetas_cuantas(const char *lista)
{
    int n = 0;
    size_t largo;
    for (const char *p = siguiente(lista, &largo); p; p = siguiente(p + largo, &largo)) n++;
    return n;
}

int carpetas_dame(const char *lista, int i, char *dst, size_t n)
{
    size_t largo;
    const char *p = i < 0 ? NULL : buscar(lista, i, &largo);
    if (!p || largo >= n) return 1;
    memcpy(dst, p, largo);
    dst[largo] = 0;
    return 0;
}

int carpetas_agregar(char *lista, size_t n, const char *ruta)
{
    size_t largo = strlen(ruta), usado = strlen(lista), este;
    if (!largo || largo >= RUTA_MAX || strchr(ruta, ';')) return 1;
    for (const char *p = siguiente(lista, &este); p; p = siguiente(p + este, &este))
        if (este == largo && !memcmp(p, ruta, largo)) return 0;
    if (usado + (usado > 0) + largo >= n) return 1;
    snprintf(lista + usado, n - usado, "%s%s", usado ? ";" : "", ruta);
    return 0;
}

void carpetas_quitar(char *lista, int i)
{
    size_t largo;
    char *p = i < 0 ? NULL : (char *)buscar(lista, i, &largo);
    if (!p) return;
    char *sigue = p + largo;
    if (*sigue == ';') sigue++;
    else if (p > lista) p--;              /* era la última: también sobra el «;» de antes */
    memmove(p, sigue, strlen(sigue) + 1);
}
