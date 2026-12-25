#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "carpetas.h"
#include "dibujo.h"
#include "lista.h"
#include "logica.h"

#define FILA_H    12
#define FILAS     17                    /* las que se ven a la vez */
#define LISTA_Y   30
#define PANEL_Y   (LISTA_Y + FILAS * FILA_H + 8)
#define COLUMNAS  ((LISTA_ANCHO - 24) / 8)
#define COL_MALO  0xFFFFB080u
#define COL_FONDO 0xFF080B1Cu

/* Las filas que van después de los juegos y de las carpetas */
enum { FILA_CARPETAS, FILA_SALIR, FILAS_DE_MAS };
enum { FILA_AGREGAR, FILA_VOLVER };

int lista_nueva(Lista *l, const Catalogo *cat, const char *roms)
{
    memset(l, 0, sizeof *l);
    l->cat = cat;
    l->roms = roms;
    l->estado = calloc((size_t)cat->n + 1, sizeof *l->estado);
    for (int j = 0; l->estado && j < cat->n; j++)
        if (!(l->estado[j] = calloc((size_t)cat->juego[j].n, 1))) { lista_libre(l); return 1; }
    return !l->estado;
}

void lista_libre(Lista *l)
{
    for (int j = 0; l->estado && j < l->cat->n; j++) free(l->estado[j]);
    free(l->estado);
    l->estado = NULL;
}

static int filas(const Lista *l)
{
    switch (l->pagina) {
    case LISTA_JUEGOS: return l->cat->n + FILAS_DE_MAS;
    case LISTA_VERSIONES: return l->cat->juego[l->elegido].n;
    case LISTA_CARPETAS: return carpetas_cuantas(l->roms) + FILAS_DE_MAS;
    default: return 0;
    }
}

int lista_juego(const Lista *l)
{
    if (l->pagina == LISTA_VERSIONES) return l->elegido;
    return l->pagina == LISTA_JUEGOS && l->sel[LISTA_JUEGOS] < l->cat->n ? l->sel[LISTA_JUEGOS] : -1;
}

int lista_version(const Lista *l)
{
    int j = lista_juego(l);
    if (j < 0) return -1;
    if (l->pagina == LISTA_VERSIONES) return l->sel[LISTA_VERSIONES];
    for (int i = 0; i < l->cat->juego[j].n; i++)
        if (l->estado[j][i] >= SET_COMPLETO) return i;
    return 0;
}

static ListaOrden aceptar(Lista *l)
{
    int sel = l->sel[l->pagina];
    if (l->pagina == LISTA_VERSIONES) return LISTA_ABRIR;
    if (l->pagina == LISTA_CARPETAS) {
        int n = carpetas_cuantas(l->roms);
        if (sel < n) return LISTA_QUITAR;
        if (sel == n + FILA_AGREGAR) return LISTA_AGREGAR;
        l->pagina = LISTA_JUEGOS;
        return LISTA_NADA;
    }
    if (sel < l->cat->n) return LISTA_ABRIR;
    if (sel == l->cat->n + FILA_SALIR) return LISTA_SALIR;
    l->pagina = LISTA_CARPETAS;
    l->sel[LISTA_CARPETAS] = 0;
    return LISTA_NADA;
}

static ListaOrden atras(Lista *l)
{
    int salir = l->cat->n + FILA_SALIR;
    if (l->pagina != LISTA_JUEGOS) { l->pagina = LISTA_JUEGOS; return LISTA_NADA; }
    if (l->sel[LISTA_JUEGOS] == salir) return LISTA_SALIR;
    l->sel[LISTA_JUEGOS] = salir;       /* la primera vez solo lleva a «Salir»: el Esc de más al cerrar un juego no cierra el programa */
    return LISTA_NADA;
}

ListaOrden lista_entrada(Lista *l, unsigned teclas)
{
    if (!teclas) return LISTA_NADA;
    if (l->pagina == LISTA_OCUPADA) return teclas & MI_ATRAS ? LISTA_CANCELAR : LISTA_NADA;
    lista_mensaje(l, 0, "");
    if (l->pagina == LISTA_FALLO) {
        if (teclas & (MI_ACEPTAR | MI_ATRAS)) lista_volver(l);
        return LISTA_NADA;
    }
    int n = filas(l), *sel = &l->sel[l->pagina];
    if (*sel >= n) *sel = n - 1;        /* se quitó una carpeta */
    if (teclas & MI_ARR) *sel = (*sel + n - 1) % n;
    if (teclas & MI_ABA) *sel = (*sel + 1) % n;
    if (teclas & MI_ATRAS) return atras(l);
    if (teclas & MI_ACEPTAR) return aceptar(l);
    if ((teclas & MI_IZQ) && l->pagina == LISTA_VERSIONES) l->pagina = LISTA_JUEGOS;
    else if ((teclas & MI_DER) && l->pagina == LISTA_JUEGOS && *sel < l->cat->n) {
        l->sel[LISTA_VERSIONES] = lista_version(l);
        l->elegido = *sel;
        l->pagina = LISTA_VERSIONES;
    }
    return LISTA_NADA;
}

void lista_mensaje(Lista *l, int malo, const char *texto)
{
    l->malo = malo;
    snprintf(l->mensaje, sizeof l->mensaje, "%s", texto);
}

void lista_ocupar(Lista *l, const char *titulo)
{
    l->antes = l->pagina;
    l->pagina = LISTA_OCUPADA;
    l->hechos = l->total = l->n_detalle = 0;
    snprintf(l->titulo, sizeof l->titulo, "%s", titulo);
}

void lista_volver(Lista *l) { l->pagina = l->antes; }

/* ---------- dibujo ---------- */

/* Cuántos bytes ocupan las primeras `letras` letras (UTF-8), o todas si hay menos */
static size_t bytes_de(const char *s, int letras)
{
    size_t n = 0;
    while (s[n] && letras-- > 0) {
        n++;
        while (((unsigned char)s[n] & 0xC0) == 0x80) n++;
    }
    return n;
}

/* Hasta `letras` letras; lo que no cabe se corta y se nota */
static void corto(const Lienzo *t, int x, int y, const char *s, int letras, uint32_t color)
{
    char b[4 * COLUMNAS + 8];
    if (letras > COLUMNAS) letras = COLUMNAS;
    size_t todo = strlen(s), cabe = bytes_de(s, letras);
    if (cabe < todo) snprintf(b, sizeof b, "%.*s..", (int)bytes_de(s, letras - 2), s);
    else snprintf(b, sizeof b, "%s", s);
    dibujo_texto(t, x, y, b, color);
}

/* En varios renglones, cortando por los espacios si puede. Devuelve cuántos usó */
static int parrafo(const Lienzo *t, int x, int y, const char *s, int letras, int renglones, uint32_t color)
{
    int r = 0;
    for (; *s && r < renglones; r++) {
        char b[4 * COLUMNAS + 8];
        size_t n = bytes_de(s, letras);
        if (r == renglones - 1) { corto(t, x, y + r * FILA_H, s, letras, color); return renglones; }
        if (s[n]) {
            size_t k = n;
            while (k > 0 && s[k] != ' ') k--;
            if (k > n / 2) n = k;
        }
        snprintf(b, sizeof b, "%.*s", (int)n, s);
        dibujo_texto(t, x, y + r * FILA_H, b, color);
        s += n;
        while (*s == ' ') s++;
    }
    return r;
}

static const char *nombre_de_estado(int estado, uint32_t *color)
{
    static const struct { const char *nombre; uint32_t color; } de[] = {
        { "...", COL_PISTA }, { "sin ROM", COL_PISTA }, { "incompleto", COL_PISTA }, { "por preparar", COL_VALOR }, { "listo", COL_MENSAJE },
    };
    *color = de[estado].color;
    return de[estado].nombre;
}

/* Una fila: el texto y, a la derecha, un dato */
static void fila(const Lienzo *t, int renglon, int elegida, const char *texto, const char *dato, uint32_t color)
{
    int y = LISTA_Y + renglon * FILA_H, w = dibujo_largo(dato);
    if (elegida) {
        dibujo_rectangulo(t, 6, y - 2, LISTA_ANCHO - 12, FILA_H, COL_ELEGIDA);
        dibujo_texto(t, 10, y, ">", COL_BLANCO);
    }
    corto(t, 22, y, texto, (LISTA_ANCHO - 22 - 12 - w) / 8 - (w > 0), elegida ? COL_BLANCO : COL_TEXTO);
    dibujo_texto(t, LISTA_ANCHO - 12 - w, y, dato, elegida ? COL_BLANCO : color);
}

static void fila_de_juegos(const Lista *l, const Lienzo *t, int i, int renglon, int elegida)
{
    char titulo[160];
    uint32_t color = COL_VALOR;
    const char *dato = "";
    int k = i - l->cat->n;
    if (k < 0) {
        int mejor = SET_SIN_MIRAR;
        for (int s = 0; s < l->cat->juego[i].n; s++)
            if (l->estado[i][s] > mejor) mejor = l->estado[i][s];
        catalogo_titulo_corto(&l->cat->juego[i].sets[0], titulo, sizeof titulo);
        dato = nombre_de_estado(mejor, &color);
    } else {
        snprintf(titulo, sizeof titulo, "%s", k == FILA_CARPETAS ? "Carpetas de ROM" : "Salir");
    }
    fila(t, renglon, elegida, titulo, dato, color);
}

static void fila_de_versiones(const Lista *l, const Lienzo *t, int i, int renglon, int elegida)
{
    const CatJuego *j = &l->cat->juego[l->elegido];
    char version[160], texto[200];
    uint32_t color;
    const char *dato = nombre_de_estado(l->estado[l->elegido][i], &color);
    catalogo_version(j, &j->sets[i], version, sizeof version);
    snprintf(texto, sizeof texto, "%-11s %s", j->sets[i].set, version);
    fila(t, renglon, elegida, texto, dato, color);
}

static void fila_de_carpetas(const Lista *l, const Lienzo *t, int i, int renglon, int elegida)
{
    char ruta[RUTA_MAX];
    int k = i - carpetas_cuantas(l->roms);
    if (k >= 0) fila(t, renglon, elegida, k == FILA_AGREGAR ? "Agregar una carpeta..." : "Volver", "", COL_VALOR);
    else if (!carpetas_dame(l->roms, i, ruta, sizeof ruta)) fila(t, renglon, elegida, ruta, elegida ? "Enter la quita" : "", COL_VALOR);
}

/* La ficha del set en el que se está */
static void ficha(const Lista *l, const Lienzo *t)
{
    int j = lista_juego(l), i = lista_version(l), y = PANEL_Y + 8;
    if (j < 0) return;
    const CatJuego *juego = &l->cat->juego[j];
    const CatSet *s = &juego->sets[i];
    char texto[300];
    int tiene = 0;
    for (int k = 0; k < juego->n; k++) tiene += l->estado[j][k] >= SET_COMPLETO;
    corto(t, 12, y, s->titulo, COLUMNAS, COL_BLANCO);
    snprintf(texto, sizeof texto, "%s, %s. Set %s", s->fabricante, s->anio, s->set);
    corto(t, 12, y + FILA_H, texto, COLUMNAS, COL_VALOR);
    snprintf(texto, sizeof texto, "%d %s, %d %s. %d de %d versiones con sus ROM", s->jugadores, s->jugadores == 1 ? "jugador" : "jugadores",
             s->botones, s->botones == 1 ? "botón" : "botones", tiene, juego->n);
    corto(t, 12, y + 2 * FILA_H, texto, COLUMNAS, COL_TEXTO);
    const char *nota = l->falta[0] ? l->falta : s->sin_volcado ? "A este set le falta un chip que nadie ha volcado: puede no arrancar" : "";
    if (!l->mensaje[0]) parrafo(t, 12, y + 3 * FILA_H + 4, nota, COLUMNAS, 3, COL_MALO);
}

static void preparando(const Lista *l, const Lienzo *t)
{
    char texto[80];
    int y = LISTA_ALTO / 2 - 40, ancho = LISTA_ANCHO - 80;
    dibujo_centrado(t, y, "Preparando", COL_BORDE);
    corto(t, 12 + (COLUMNAS * 8 - (dibujo_largo(l->titulo) < COLUMNAS * 8 ? dibujo_largo(l->titulo) : COLUMNAS * 8)) / 2, y + 16, l->titulo,
          COLUMNAS, COL_BLANCO);
    dibujo_marco(t, 40, y + 36, ancho, 12, COL_BORDE);
    if (l->total) dibujo_rectangulo(t, 42, y + 38, (ancho - 4) * l->hechos / l->total, 8, COL_VALOR);
    if (l->total) snprintf(texto, sizeof texto, "%d de %d", l->hechos, l->total);
    else snprintf(texto, sizeof texto, "Revisando qué hay que compilar");
    dibujo_centrado(t, y + 56, texto, COL_TEXTO);
    dibujo_centrado(t, y + 80, "La primera vez tarda más: recompila el juego desde tus ROM", COL_PISTA);
}

static void fallo(const Lista *l, const Lienzo *t)
{
    int y = LISTA_Y + FILA_H * parrafo(t, 12, LISTA_Y, l->mensaje, COLUMNAS, 3, COL_MALO) + 6;
    int caben = (LISTA_ALTO - 20 - y) / FILA_H, renglones[LISTA_DETALLE], primera = l->n_detalle;
    while (primera > 0) {                /* si no caben todas, las últimas: ahí está el error */
        const char *s = l->detalle[primera - 1];
        int r = 1 + (s[bytes_de(s, COLUMNAS)] != 0) + (s[bytes_de(s, 2 * COLUMNAS - 10)] != 0);
        if (r > caben) break;
        caben -= r;
        renglones[--primera] = r;
    }
    for (int i = primera; i < l->n_detalle; i++)
        y += FILA_H * parrafo(t, 12, y, l->detalle[i], COLUMNAS, renglones[i], COL_TEXTO);
}

void lista_dibujar(const Lista *l, uint32_t *capa)
{
    static const char *const pistas[LISTA_PAGINAS] = {
        "Enter juega   Derecha: versiones   F11 pantalla   Esc sale", "Enter juega   Izquierda: vuelve a los juegos",
        "Enter elige   Esc vuelve", "Esc cancela", "Enter vuelve"
    };
    const Lienzo lienzo = { capa, LISTA_ANCHO, LISTA_ALTO }, *t = &lienzo;
    char titulo[160] = "ARCADE";
    dibujo_rectangulo(t, 0, 0, LISTA_ANCHO, LISTA_ALTO, COL_FONDO);
    if (l->pagina == LISTA_VERSIONES) catalogo_titulo_corto(&l->cat->juego[l->elegido].sets[0], titulo, sizeof titulo);
    if (l->pagina == LISTA_CARPETAS) snprintf(titulo, sizeof titulo, "Carpetas de ROM");
    dibujo_centrado(t, 10, titulo, COL_BORDE);
    dibujo_rectangulo(t, 8, 22, LISTA_ANCHO - 16, 1, COL_ELEGIDA);
    dibujo_centrado(t, LISTA_ALTO - 14, pistas[l->pagina], COL_PISTA);
    if (l->pagina == LISTA_OCUPADA) { preparando(l, t); return; }
    if (l->pagina == LISTA_FALLO) { fallo(l, t); return; }

    int n = filas(l), sel = l->sel[l->pagina] < n ? l->sel[l->pagina] : n - 1, primera = sel - FILAS / 2;
    if (primera > n - FILAS) primera = n - FILAS;
    if (primera < 0) primera = 0;
    for (int i = primera; i < n && i < primera + FILAS; i++) {
        if (l->pagina == LISTA_JUEGOS) fila_de_juegos(l, t, i, i - primera, i == sel);
        else if (l->pagina == LISTA_VERSIONES) fila_de_versiones(l, t, i, i - primera, i == sel);
        else fila_de_carpetas(l, t, i, i - primera, i == sel);
    }
    if (n > FILAS) {                    /* por dónde va, a la derecha */
        int alto = FILAS * FILA_H, barra = alto * FILAS / n;
        dibujo_rectangulo(t, LISTA_ANCHO - 4, LISTA_Y - 2 + (alto - barra) * primera / (n - FILAS), 2, barra, COL_BORDE);
    }
    dibujo_rectangulo(t, 8, PANEL_Y, LISTA_ANCHO - 16, 1, COL_ELEGIDA);
    ficha(l, t);
    if (l->mensaje[0])
        parrafo(t, 12, PANEL_Y + 8 + (lista_juego(l) < 0 ? 0 : 3 * FILA_H + 4), l->mensaje, COLUMNAS, 3, l->malo ? COL_MALO : COL_MENSAJE);
}
