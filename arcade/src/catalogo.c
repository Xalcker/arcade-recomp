#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "catalogo.h"
#include "json.h"

static int cuantos(const Json *lista)
{
    int n = 0;
    for (const Json *j = lista->hijo; j; j = j->sigue) n++;
    return n;
}

static int leer_roms(CatSet *s, const Json *lista)
{
    s->n_roms = cuantos(lista);
    s->roms = calloc((size_t)s->n_roms + 1, sizeof *s->roms);
    if (!s->roms) return 1;
    CatRom *r = s->roms;
    for (const Json *j = lista->hijo; j; j = j->sigue, r++) {
        const char *crc = json_texto(j, "crc");
        const Json *tambien = json_de(j, "tambien");
        char *fin = NULL;
        long tam = json_entero(j, "tam", 0);
        r->nombre = json_texto(j, "nombre");
        r->tam = (uint32_t)tam;
        r->crc = crc ? (uint32_t)strtoul(crc, &fin, 16) : 0;
        if (!r->nombre || tam <= 0 || !crc || strlen(crc) != 8 || *fin) return 1;
        if (!tambien) continue;
        if (tambien->tipo != JSON_LISTA || !(r->tambien = calloc((size_t)cuantos(tambien) + 1, sizeof *r->tambien))) return 1;
        for (const Json *n = tambien->hijo; n; n = n->sigue) {
            if (n->tipo != JSON_TEXTO) return 1;
            r->tambien[r->n_tambien++] = n->texto;
        }
    }
    return 0;
}

static void sets_libres(CatJuego *j)
{
    for (int i = 0; i < j->n; i++) {
        for (int k = 0; j->sets[i].roms && k < j->sets[i].n_roms; k++) free((void *)j->sets[i].roms[k].tambien);
        free(j->sets[i].roms);
    }
    free(j->sets);
    json_libre(j->datos);
}

int catalogo_agregar(Catalogo *c, const char *id, const char *texto, char *err, size_t errn)
{
    char motivo[160];
    Json *raiz = json_leer(texto, motivo, sizeof motivo);
    if (!raiz) { snprintf(err, errn, "%s: %s", id, motivo); return 1; }
    CatJuego j = { json_texto(raiz, "id"), NULL, 0, raiz };
    const Json *sets = json_de(raiz, "sets");
    const char *mal = NULL;
    if (!j.id || strcmp(j.id, id)) mal = "su «id» no es el nombre de la carpeta";
    else if (!sets || sets->tipo != JSON_LISTA || !sets->hijo) mal = "no trae «sets»";
    else if (!(j.sets = calloc((size_t)cuantos(sets), sizeof *j.sets))) mal = "sin memoria";
    for (const Json *f = sets && !mal ? sets->hijo : NULL; f && !mal; f = f->sigue) {
        CatSet *s = &j.sets[j.n++];
        const Json *roms = json_de(f, "roms");
        s->set = json_texto(f, "set");
        s->padre = json_texto(f, "padre");
        s->anio = json_texto(f, "anio");
        s->fabricante = json_texto(f, "fabricante");
        s->titulo = json_texto(f, "titulo");
        s->jugadores = (int)json_entero(f, "jugadores", 0);
        s->botones = (int)json_entero(f, "botones", 0);
        s->sin_volcado = (int)json_entero(f, "sin_volcado", 0);
        if (!s->set || !s->anio || !s->fabricante || !s->titulo || s->jugadores < 1 || !roms || roms->tipo != JSON_LISTA)
            mal = "a un set le falta un dato";
        else if (leer_roms(s, roms)) mal = "un archivo de ROM mal descrito";
        else if (j.n == 1 ? s->padre || strcmp(s->set, id) : !s->padre || strcmp(s->padre, id))
            mal = "el primer set tiene que ser el padre, con el nombre del juego, y los demás sus clones";
    }
    CatJuego *mas = mal ? NULL : realloc(c->juego, (size_t)(c->n + 1) * sizeof *c->juego);
    if (!mas) {
        snprintf(err, errn, "%s: %s", id, mal ? mal : "sin memoria");
        sets_libres(&j);
        return 1;
    }
    c->juego = mas;
    c->juego[c->n++] = j;
    return 0;
}

static int por_titulo(const void *a, const void *b)
{
    const CatJuego *x = a, *y = b;
    return strcmp(x->sets[0].titulo, y->sets[0].titulo);
}

static int por_nombre(const void *a, const void *b)
{
    const CatSet *x = a, *y = b;
    if (!x->padre != !y->padre) return x->padre ? 1 : -1;
    return strcmp(x->set, y->set);
}

void catalogo_ordenar(Catalogo *c)
{
    if (c->n) qsort(c->juego, (size_t)c->n, sizeof *c->juego, por_titulo);
    for (int i = 0; i < c->n; i++) qsort(c->juego[i].sets, (size_t)c->juego[i].n, sizeof *c->juego[i].sets, por_nombre);
}

void catalogo_libre(Catalogo *c)
{
    for (int i = 0; i < c->n; i++) sets_libres(&c->juego[i]);
    free(c->juego);
    c->juego = NULL;
    c->n = 0;
}

int catalogo_buscar(const Catalogo *c, const char *set, int *juego, int *i)
{
    for (*juego = 0; *juego < c->n; ++*juego)
        for (*i = 0; *i < c->juego[*juego].n; ++*i)
            if (!strcmp(c->juego[*juego].sets[*i].set, set)) return 0;
    return 1;
}

static int minuscula(int c) { return c >= 'A' && c <= 'Z' ? c + 'a' - 'A' : c; }

static int contiene(const char *s, const char *texto)
{
    for (;; s++) {
        size_t k = 0;
        while (texto[k] && minuscula((unsigned char)s[k]) == minuscula((unsigned char)texto[k])) k++;
        if (!texto[k]) return 1;
        if (!*s) return 0;
    }
}

int catalogo_coincide(const CatSet *s, const char *texto) { return contiene(s->set, texto) || contiene(s->titulo, texto); }

/* Hasta dónde llega el título sin su último paréntesis; todo, si no lo tiene */
static size_t corto(const char *titulo)
{
    size_t n = strlen(titulo);
    const char *p = strrchr(titulo, '(');
    return p && p > titulo + 1 && p[-1] == ' ' && titulo[n - 1] == ')' ? (size_t)(p - titulo) - 1 : n;
}

void catalogo_titulo_corto(const CatSet *s, char *dst, size_t n) { snprintf(dst, n, "%.*s", (int)corto(s->titulo), s->titulo); }

void catalogo_version(const CatJuego *j, const CatSet *s, char *dst, size_t n)
{
    size_t base = corto(j->sets[0].titulo), largo = strlen(s->titulo);
    if (largo > base + 3 && !strncmp(s->titulo, j->sets[0].titulo, base) && !strncmp(s->titulo + base, " (", 2) && corto(s->titulo) == base)
        snprintf(dst, n, "%.*s", (int)(largo - base - 3), s->titulo + base + 2);
    else
        snprintf(dst, n, "%s", s->titulo);
}
