#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "json.h"

#define HONDURA 32          /* cuántos niveles se admiten */

typedef struct {
    const char *inicio, *p;
    const char *mal;        /* el motivo del fallo, o NULL */
} Lector;

static void blancos(Lector *l)
{
    while (*l->p == ' ' || *l->p == '\t' || *l->p == '\n' || *l->p == '\r') l->p++;
}

static int cuatro_hex(Lector *l, uint32_t *v)
{
    *v = 0;
    for (int i = 0; i < 4; i++, l->p++) {
        char c = *l->p;
        int d = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
        if (d < 0) { l->mal = "\\u necesita cuatro cifras hexadecimales"; return 1; }
        *v = *v << 4 | (uint32_t)d;
    }
    return 0;
}

static char *en_utf8(char *o, uint32_t c)
{
    if (c < 0x80) { *o++ = (char)c; return o; }
    if (c < 0x800) *o++ = (char)(0xC0 | c >> 6);
    else {
        if (c < 0x10000) *o++ = (char)(0xE0 | c >> 12);
        else {
            *o++ = (char)(0xF0 | c >> 18);
            *o++ = (char)(0x80 | (c >> 12 & 0x3F));
        }
        *o++ = (char)(0x80 | (c >> 6 & 0x3F));
    }
    *o++ = (char)(0x80 | (c & 0x3F));
    return o;
}

/* Un texto entre comillas, desde la primera. Sin escapes nunca crece, así que cabe en lo que ocupa escrito */
static char *cadena(Lector *l)
{
    const char *fin = l->p + 1;
    while (*fin && *fin != '"') fin += fin[0] == '\\' && fin[1] ? 2 : 1;
    if (*l->p != '"' || !*fin) { l->mal = *l->p == '"' ? "un texto sin cerrar" : "se esperaba un texto"; return NULL; }
    char *s = malloc((size_t)(fin - l->p)), *o = s;
    if (!s) { l->mal = "sin memoria"; return NULL; }
    l->p++;
    while (*l->p != '"') {
        static const char escapes[] = "\"\\/bfnrt", valen[] = "\"\\/\b\f\n\r\t";
        if ((unsigned char)*l->p < 0x20) { l->mal = "un carácter de control dentro de un texto"; break; }
        if (*l->p != '\\') { *o++ = *l->p++; continue; }
        const char *e = strchr(escapes, *++l->p);
        if (e) { *o++ = valen[e - escapes]; l->p++; continue; }
        uint32_t c, baja;
        if (*l->p++ != 'u') { l->mal = "un escape que no existe"; break; }
        if (cuatro_hex(l, &c)) break;
        if (c >= 0xD800 && c < 0xDC00) {        /* la primera mitad de un par de UTF-16 */
            if (l->p[0] != '\\' || l->p[1] != 'u') { l->mal = "medio par de UTF-16"; break; }
            l->p += 2;
            if (cuatro_hex(l, &baja)) break;
            if (baja < 0xDC00 || baja > 0xDFFF) { l->mal = "medio par de UTF-16"; break; }
            c = 0x10000 + ((c - 0xD800) << 10 | (baja - 0xDC00));
        }
        o = en_utf8(o, c);
    }
    if (l->mal) { free(s); return NULL; }
    l->p++;
    *o = 0;
    return s;
}

static Json *valor(Lector *l, int hondura);

/* Lo que va entre corchetes o entre llaves, desde el que abre */
static void contenido(Lector *l, Json *padre, char cierra, int hondura)
{
    Json **ultimo = &padre->hijo;
    l->p++;
    blancos(l);
    if (*l->p == cierra) { l->p++; return; }
    for (;;) {
        char *clave = NULL;
        blancos(l);
        if (padre->tipo == JSON_OBJETO) {
            clave = cadena(l);
            if (!clave) return;
            blancos(l);
            if (*l->p != ':') { l->mal = "falta «:» después de una clave"; free(clave); return; }
            l->p++;
        }
        Json *j = valor(l, hondura + 1);
        if (!j) { free(clave); return; }
        j->clave = clave;
        *ultimo = j;
        ultimo = &j->sigue;
        blancos(l);
        if (*l->p == cierra) { l->p++; return; }
        if (*l->p != ',') { l->mal = "falta una coma o cerrar"; return; }
        l->p++;
    }
}

static int palabra(Lector *l, const char *w)
{
    size_t n = strlen(w);
    if (strncmp(l->p, w, n)) return 0;
    l->p += n;
    return 1;
}

static Json *valor(Lector *l, int hondura)
{
    if (hondura > HONDURA) { l->mal = "demasiados niveles"; return NULL; }
    Json *j = calloc(1, sizeof *j);
    if (!j) { l->mal = "sin memoria"; return NULL; }
    blancos(l);
    char c = *l->p;
    if (c == '{' || c == '[') {
        j->tipo = c == '{' ? JSON_OBJETO : JSON_LISTA;
        contenido(l, j, c == '{' ? '}' : ']', hondura);
    } else if (c == '"') {
        j->tipo = JSON_TEXTO;
        j->texto = cadena(l);
    } else if (c == '-' || (c >= '0' && c <= '9')) {
        char *fin;
        j->tipo = JSON_NUMERO;
        j->numero = strtod(l->p, &fin);
        l->p = fin;
    } else if (palabra(l, "true")) {
        j->tipo = JSON_LOGICO;
        j->numero = 1;
    } else if (palabra(l, "false")) {
        j->tipo = JSON_LOGICO;
    } else if (!palabra(l, "null")) {
        l->mal = c ? "un valor que no se entiende" : "se acaba antes de tiempo";
    }
    if (l->mal) { json_libre(j); return NULL; }
    return j;
}

Json *json_leer(const char *texto, char *err, size_t errn)
{
    Lector l = { texto, texto, NULL };
    Json *j = valor(&l, 0);
    if (j) {
        blancos(&l);
        if (*l.p) l.mal = "sobra algo al final";
    }
    if (!l.mal) return j;
    int linea = 1;
    for (const char *q = texto; q < l.p; q++) linea += *q == '\n';
    snprintf(err, errn, "línea %d: %s", linea, l.mal);
    json_libre(j);
    return NULL;
}

void json_libre(Json *j)
{
    while (j) {
        Json *sigue = j->sigue;
        json_libre(j->hijo);
        free(j->clave);
        free(j->texto);
        free(j);
        j = sigue;
    }
}

const Json *json_de(const Json *objeto, const char *clave)
{
    if (!objeto || objeto->tipo != JSON_OBJETO) return NULL;
    const Json *j = objeto->hijo;
    while (j && strcmp(j->clave, clave)) j = j->sigue;
    return j;
}

const char *json_texto(const Json *objeto, const char *clave)
{
    const Json *j = json_de(objeto, clave);
    return j && j->tipo == JSON_TEXTO ? j->texto : NULL;
}

long json_entero(const Json *objeto, const char *clave, long si_no)
{
    const Json *j = json_de(objeto, clave);
    return j && j->tipo == JSON_NUMERO && j->numero >= -2147483648.0 && j->numero <= 2147483647.0 ? (long)j->numero : si_no;
}
