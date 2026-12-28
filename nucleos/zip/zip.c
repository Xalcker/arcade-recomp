/*
 * Lector de .zip (ver zip.h). El inflate es el de retrorecomp, neo/src/runtime/zip.c (ver PROCEDENCIA.md), con una tabla de 10 bits por
 * código para no decodificar bit por bit. Un zip dañado se rechaza: nada se lee ni se escribe fuera de sus límites.
 */
#include "zip.h"

#include <stdlib.h>
#include <string.h>

#include "crc32.h"

/* ---------- inflate (RFC 1951) ---------- */

#define BITS_RAPIDOS 10

typedef struct {
    const uint8_t *entra;
    size_t entra_n, pos;
    uint64_t bits;
    unsigned n_bits;
    size_t de_mas;              /* bits puestos en cero más allá del final */
    uint8_t *sale;
    size_t sale_n, hechos;
    int mal;
} Inflate;

typedef struct {
    uint16_t rapida[1 << BITS_RAPIDOS];     /* por los próximos 10 bits: largo << 9 | símbolo, o 0 si el código es más largo */
    uint16_t cuantos[16];                   /* códigos de cada largo */
    uint16_t simbolo[288];
} Huffman;

static void rellenar(Inflate *s)
{
    while (s->n_bits <= 56) {
        if (s->pos < s->entra_n) s->bits |= (uint64_t)s->entra[s->pos++] << s->n_bits;
        else s->de_mas += 8;
        s->n_bits += 8;
    }
}

static unsigned tomar(Inflate *s, unsigned n)
{
    if (s->n_bits < n) rellenar(s);
    unsigned v = (unsigned)(s->bits & ((1u << n) - 1u));
    s->bits >>= n;
    s->n_bits -= n;
    return v;
}

static void armar(Huffman *h, const uint8_t *largo, int n)
{
    uint16_t sitio[16];
    unsigned siguiente[16], codigo = 0;
    memset(h, 0, sizeof *h);
    for (int i = 0; i < n; i++) h->cuantos[largo[i]]++;
    h->cuantos[0] = 0;
    sitio[1] = 0;
    for (int i = 1; i < 15; i++) sitio[i + 1] = (uint16_t)(sitio[i] + h->cuantos[i]);
    for (int i = 0; i < n; i++)
        if (largo[i]) h->simbolo[sitio[largo[i]]++] = (uint16_t)i;
    /* Los códigos son canónicos: el primero de cada largo sale de cuántos hay más cortos (RFC 1951, 3.2.2) */
    for (int l = 1; l < 16; l++) siguiente[l] = codigo = (codigo + h->cuantos[l - 1]) << 1;
    for (int i = 0; i < n; i++) {
        const unsigned l = largo[i];
        if (!l || l > BITS_RAPIDOS) continue;
        unsigned c = siguiente[l]++, al_reves = 0;
        for (unsigned k = 0; k < l; k++) al_reves |= ((c >> k) & 1u) << (l - 1 - k);
        for (unsigned k = al_reves; k < (1u << BITS_RAPIDOS); k += 1u << l) h->rapida[k] = (uint16_t)(l << 9 | (unsigned)i);
    }
}

static int simbolo(Inflate *s, const Huffman *h)
{
    if (s->n_bits < 16) rellenar(s);
    const unsigned e = h->rapida[s->bits & ((1u << BITS_RAPIDOS) - 1u)];
    if (e) {
        s->bits >>= e >> 9;
        s->n_bits -= e >> 9;
        return (int)(e & 511u);
    }
    int codigo = 0, primero = 0, base = 0;
    for (int l = 1; l < 16; l++) {
        codigo |= (int)tomar(s, 1);
        const int n = h->cuantos[l];
        if (codigo - n < primero) return h->simbolo[base + (codigo - primero)];
        base += n;
        primero = (primero + n) << 1;
        codigo <<= 1;
    }
    s->mal = 1;
    return 0;
}

static void con_codigos(Inflate *s, const Huffman *literales, const Huffman *distancias)
{
    static const uint16_t largo_base[29] = { 3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131,
        163, 195, 227, 258 };
    static const uint8_t largo_mas[29] = { 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0 };
    static const uint16_t dist_base[30] = { 1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049,
        3073, 4097, 6145, 8193, 12289, 16385, 24577 };
    static const uint8_t dist_mas[30] = { 0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13 };
    for (;;) {
        int c = simbolo(s, literales);
        if (s->mal || c == 256) return;
        if (c < 256) {
            if (s->hechos == s->sale_n) { s->mal = 1; return; }
            s->sale[s->hechos++] = (uint8_t)c;
            continue;
        }
        c -= 257;
        if (c >= 29) { s->mal = 1; return; }
        const size_t largo = largo_base[c] + tomar(s, largo_mas[c]);
        c = simbolo(s, distancias);
        if (s->mal || c >= 30) { s->mal = 1; return; }
        const size_t distancia = dist_base[c] + tomar(s, dist_mas[c]);
        if (distancia > s->hechos || largo > s->sale_n - s->hechos) { s->mal = 1; return; }
        uint8_t *o = s->sale + s->hechos;
        for (size_t i = 0; i < largo; i++) o[i] = o[(ptrdiff_t)i - (ptrdiff_t)distancia];     /* se pueden pisar: byte a byte */
        s->hechos += largo;
    }
}

static void sin_comprimir(Inflate *s)
{
    tomar(s, s->n_bits & 7u);                           /* al límite del byte */
    size_t n = tomar(s, 16);
    if ((n ^ 0xFFFFu) != tomar(s, 16) || n > s->sale_n - s->hechos) { s->mal = 1; return; }
    for (; n && s->n_bits >= 8; n--) s->sale[s->hechos++] = (uint8_t)tomar(s, 8);
    if (n > s->entra_n - s->pos) { s->mal = 1; return; }
    memcpy(s->sale + s->hechos, s->entra + s->pos, n);
    s->hechos += n;
    s->pos += n;
}

static void codigos_fijos(Inflate *s)
{
    Huffman literales, distancias;
    uint8_t l[288];
    memset(l, 8, 144);
    memset(l + 144, 9, 112);
    memset(l + 256, 7, 24);
    memset(l + 280, 8, 8);
    armar(&literales, l, 288);
    memset(l, 5, 30);
    armar(&distancias, l, 30);
    con_codigos(s, &literales, &distancias);
}

static void codigos_propios(Inflate *s)
{
    static const uint8_t orden[19] = { 16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15 };
    Huffman largos, literales, distancias;
    uint8_t l[288 + 32] = { 0 };
    const int n_lit = (int)tomar(s, 5) + 257, n_dist = (int)tomar(s, 5) + 1, n_largos = (int)tomar(s, 4) + 4;
    for (int i = 0; i < n_largos; i++) l[orden[i]] = (uint8_t)tomar(s, 3);
    armar(&largos, l, 19);
    for (int i = 0; i < n_lit + n_dist;) {
        const int c = simbolo(s, &largos);
        if (s->mal) return;
        if (c < 16) { l[i++] = (uint8_t)c; continue; }
        if (c == 16 && !i) { s->mal = 1; return; }      /* repite el anterior y no lo hay */
        const uint8_t v = c == 16 ? l[i - 1] : 0;
        int veces = c == 16 ? 3 + (int)tomar(s, 2) : c == 17 ? 3 + (int)tomar(s, 3) : 11 + (int)tomar(s, 7);
        if (veces > n_lit + n_dist - i) { s->mal = 1; return; }
        while (veces--) l[i++] = v;
    }
    armar(&literales, l, n_lit);
    armar(&distancias, l + n_lit, n_dist);
    con_codigos(s, &literales, &distancias);
}

/* 0 si `entra` es un deflate entero que da justo `sale_n` bytes */
static int inflar(const uint8_t *entra, size_t entra_n, uint8_t *sale, size_t sale_n)
{
    Inflate s = { .entra = entra, .entra_n = entra_n, .sale = sale, .sale_n = sale_n };
    unsigned ultimo;
    do {
        ultimo = tomar(&s, 1);
        switch (tomar(&s, 2)) {
        case 0: sin_comprimir(&s); break;
        case 1: codigos_fijos(&s); break;
        case 2: codigos_propios(&s); break;
        default: s.mal = 1;
        }
        if (s.de_mas > s.n_bits) s.mal = 1;             /* usó bits que no había */
    } while (!ultimo && !s.mal);
    return s.mal || s.hechos != sale_n;
}

/* ---------- un zip ---------- */

enum { FIN = 22, ENTRADA = 46, CABECERA = 30 };         /* lo que mide cada registro sin sus textos */
static const char DANADO[] = "está dañado", SIN_MEMORIA[] = "sin memoria";

static uint32_t le16(const uint8_t *p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8; }
static uint32_t le32(const uint8_t *p) { return le16(p) | le16(p + 2) << 16; }

/* `n` bytes desde ahí. 0 si estaban todos */
static int bytes(const Zip *z, uint64_t desde, uint8_t *d, size_t n)
{
    return desde > z->tam || n > z->tam - desde || fseek(z->f, (long)desde, SEEK_SET) || fread(d, 1, n, z->f) != n;
}

static const char *leer_entradas(Zip *z, const uint8_t *d, uint32_t largo, uint32_t n)
{
    z->archivo = calloc(n ? n : 1, sizeof *z->archivo);
    if (!z->archivo) return SIN_MEMORIA;
    for (uint32_t p = 0; (uint32_t)z->n < n; z->n++) {
        if (largo - p < ENTRADA || le32(d + p) != 0x02014B50u) return DANADO;
        const uint32_t textos = le16(d + p + 28) + le16(d + p + 30) + le16(d + p + 32);
        if (textos > largo - p - ENTRADA) return DANADO;
        z->archivo[z->n] = (ZipArchivo){ .banderas = (uint16_t)le16(d + p + 8), .metodo = (uint16_t)le16(d + p + 10),
            .crc = le32(d + p + 16), .comprimido = le32(d + p + 20), .tam = le32(d + p + 24), .desde = le32(d + p + 42) };
        p += ENTRADA + textos;
    }
    return NULL;
}

/* El registro del final dice dónde está el índice. Detrás puede llevar un comentario de hasta 64 KB */
static const char *leer_indice(Zip *z)
{
    const long mide = fseek(z->f, 0, SEEK_END) ? -1 : ftell(z->f);
    if (mide < 0 || (unsigned long)mide > 0x7FFFFFFFul) return "no se pudo leer (¿mide más de 2 GB?)";
    z->tam = (uint32_t)mide;
    if (z->tam < FIN) return "no es un zip";

    const uint32_t cola_n = z->tam < FIN + 0xFFFFu ? z->tam : FIN + 0xFFFFu;
    uint8_t *cola = malloc(cola_n);
    if (!cola) return SIN_MEMORIA;
    const char *mal = bytes(z, z->tam - cola_n, cola, cola_n) ? "no se pudo leer" : NULL;
    uint32_t i = cola_n - FIN;
    while (!mal && (le32(cola + i) != 0x06054B50u || le16(cola + i + 20) > cola_n - FIN - i))
        if (!i--) mal = "no es un zip, o está cortado";
    uint32_t n = 0, largo = 0, desde = 0;
    if (!mal) {
        n = le16(cola + i + 10);
        largo = le32(cola + i + 12);
        desde = le32(cola + i + 16);
        if (n == 0xFFFFu || largo == 0xFFFFFFFFu || desde == 0xFFFFFFFFu) mal = "es zip64, que no se lee";
    }
    free(cola);
    if (mal) return mal;

    if (desde > z->tam || largo > z->tam - desde) return DANADO;
    uint8_t *indice = malloc(largo ? largo : 1);
    if (!indice) return SIN_MEMORIA;
    mal = bytes(z, desde, indice, largo) ? "no se pudo leer" : leer_entradas(z, indice, largo, n);
    free(indice);
    return mal;
}

int zip_abrir(Zip *z, const char *ruta, const char **mal)
{
    memset(z, 0, sizeof *z);
    *mal = NULL;
    z->f = fopen(ruta, "rb");
    if (!z->f) return 0;
    *mal = leer_indice(z);
    if (*mal) zip_cerrar(z);
    return !*mal;
}

void zip_cerrar(Zip *z)
{
    if (z->f) fclose(z->f);
    free(z->archivo);
    memset(z, 0, sizeof *z);
}

int zip_buscar(const Zip *z, uint32_t tam, uint32_t crc)
{
    for (int i = 0; i < z->n; i++)
        if (z->archivo[i].crc == crc && z->archivo[i].tam == tam) return i;
    return -1;
}

const char *zip_leer(Zip *z, int i, uint8_t *datos)
{
    const ZipArchivo *a = &z->archivo[i];
    uint8_t c[CABECERA];
    if (a->banderas & 1u) return "está cifrado";
    if (a->metodo != 0 && a->metodo != 8) return "usa una compresión que no se lee: solo deflate o sin comprimir";
    if (bytes(z, a->desde, c, CABECERA) || le32(c) != 0x04034B50u) return DANADO;
    const uint64_t desde = (uint64_t)a->desde + CABECERA + le16(c + 26) + le16(c + 28);
    if (desde > z->tam || a->comprimido > z->tam - desde) return DANADO;
    if (a->metodo == 0) {
        if (a->comprimido != a->tam || bytes(z, desde, datos, a->tam)) return DANADO;
    } else {
        uint8_t *d = malloc(a->comprimido ? a->comprimido : 1);
        if (!d) return SIN_MEMORIA;
        const int mal = bytes(z, desde, d, a->comprimido) || inflar(d, a->comprimido, datos, a->tam);
        free(d);
        if (mal) return DANADO;
    }
    return crc32_calcular(datos, a->tam) == a->crc ? NULL : DANADO;
}

/* ---------- los de una carpeta ---------- */

void zips_empezar(Zips *z, const char *carpeta)
{
    memset(z, 0, sizeof *z);
    z->carpeta = carpeta;
}

int zips_agregar(Zips *z, const char *nombre)
{
    for (int i = 0; i < z->n; i++)
        if (!strcmp(z->nombre[i], nombre)) return 0;
    const size_t n = (size_t)z->n + 1, largo = strlen(nombre) + 1;
    char **nombres = realloc(z->nombre, n * sizeof *nombres);
    if (nombres) z->nombre = nombres;
    Zip *zip = realloc(z->zip, n * sizeof *zip);
    if (zip) z->zip = zip;
    char *suyo = nombres && zip ? malloc(largo) : NULL;
    if (!suyo) return 1;
    memcpy(suyo, nombre, largo);
    memset(&z->zip[z->n], 0, sizeof *zip);
    z->nombre[z->n++] = suyo;
    return 0;
}

int zips_agregar_dispositivo(Zips *z, const char *archivo)
{
    char nombre[80];
    const char *fin = strchr(archivo, '/');
    if (!fin) return 0;
    snprintf(nombre, sizeof nombre, "../%.*s", (int)(fin - archivo), archivo);
    return zips_agregar(z, nombre + 3) || zips_agregar(z, nombre);
}

static void anotar(Zips *z, int i, const char *mal)
{
    if (!z->motivo[0]) snprintf(z->motivo, sizeof z->motivo, "%s/%s.zip %s", z->carpeta, z->nombre[i], mal);
}

int zips_leer(Zips *z, uint32_t tam, uint32_t crc, uint8_t *datos)
{
    for (int i = 0; i < z->n; i++) {
        const char *mal;
        if (i == z->vistos) {
            char ruta[1200];
            snprintf(ruta, sizeof ruta, "%s/%s.zip", z->carpeta, z->nombre[i]);
            z->vistos++;
            if (zip_abrir(&z->zip[i], ruta, &mal)) z->abiertos++;
            else if (mal) anotar(z, i, mal);
        }
        const int k = zip_buscar(&z->zip[i], tam, crc);     /* el que no se abrió no tiene ninguno */
        if (k < 0) continue;
        if (!datos) return 1;
        mal = zip_leer(&z->zip[i], k, datos);
        if (!mal) return 1;
        anotar(z, i, mal);
    }
    return 0;
}

void zips_libre(Zips *z)
{
    for (int i = 0; i < z->n; i++) {
        zip_cerrar(&z->zip[i]);
        free(z->nombre[i]);
    }
    free(z->nombre);
    free(z->zip);
    memset(z, 0, sizeof *z);
}
