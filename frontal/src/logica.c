#include <stdio.h>
#include <string.h>

#include "logica.h"

int arcade_accion_de_nombre(const char *nombre)
{
    static const char *const de_jugador[AC_POR_JUGADOR] = {
        "izq", "der", "arr", "aba", "b1", "b2", "b3", "b4", "start", "moneda"
    };
    static const char *const ordenes[AC_TOTAL - AC_SALIR] = {
        "salir", "guardar", "cargar", "reiniciar", "pausa", "silencio", "pantalla"
    };
    if (nombre[0] == 'j' && nombre[1] >= '1' && nombre[1] < '1' + ARCADE_JUGADORES && nombre[2] == '_') {
        for (int a = 0; a < AC_POR_JUGADOR; a++)
            if (!strcmp(nombre + 3, de_jugador[a])) return AC_DE(nombre[1] - '1', a);
        return -1;
    }
    for (int i = 0; i < AC_TOTAL - AC_SALIR; i++)
        if (!strcmp(nombre, ordenes[i])) return AC_SALIR + i;
    return -1;
}

void arcade_entradas_de(const uint8_t pulsada[AC_TOTAL], ArcadeEntradas *e)
{
    memset(e, 0, sizeof *e);
    for (int j = 0; j < ARCADE_JUGADORES; j++) {
        for (int a = AC_IZQ; a <= AC_START; a++)
            if (pulsada[AC_DE(j, a)]) e->jugador[j] |= (uint16_t)(1u << a);
        if (pulsada[AC_DE(j, AC_MONEDA)]) e->monedas |= (uint8_t)(1u << j);
    }
}

unsigned arcade_ordenes(uint8_t antes[AC_TOTAL], const uint8_t pulsada[AC_TOTAL])
{
    unsigned nuevas = 0;
    for (int a = AC_SALIR; a < AC_TOTAL; a++) {
        if (pulsada[a] && !antes[a]) nuevas |= AC_ORDEN(a);
        antes[a] = pulsada[a];
    }
    return nuevas;
}

int arcade_guion_leer(ArcadeGuion *g, const char *ruta, char *err, size_t errn)
{
    FILE *f = fopen(ruta, "r");
    if (!f) { snprintf(err, errn, "no se pudo abrir el guion %s", ruta); return 1; }
    char linea[128];
    int numero = 0, mal = 0;
    g->n = 0;
    while (!mal && fgets(linea, sizeof linea, f)) {
        long desde, hasta;
        char nombre[24];
        numero++;
        if (linea[0] == '#' || linea[0] == '\n' || linea[0] == '\r') continue;
        int accion = sscanf(linea, "%ld %ld %23s", &desde, &hasta, nombre) == 3 ? arcade_accion_de_nombre(nombre) : -1;
        if (accion < 0 || g->n >= ARCADE_GUION_MAX) {
            snprintf(err, errn, "guion %s: la línea %d no vale", ruta, numero);
            mal = 1;
        } else {
            g->linea[g->n].desde = desde;
            g->linea[g->n].hasta = hasta;
            g->linea[g->n].accion = accion;
            g->n++;
        }
    }
    fclose(f);
    return mal;
}

void arcade_guion_aplicar(const ArcadeGuion *g, long cuadro, uint8_t pulsada[AC_TOTAL])
{
    for (int i = 0; i < g->n; i++)
        if (cuadro >= g->linea[i].desde && cuadro < g->linea[i].hasta) pulsada[g->linea[i].accion] = 1;
}

void arcade_encajar(int w, int h, int *x, int *y, int *ancho, int *alto)
{
    int dw = w, dh = w * 3 / 4;
    if (dh > h) { dh = h; dw = h * 4 / 3; }
    *x = (w - dw) / 2;
    *y = (h - dh) / 2;
    *ancho = dw;
    *alto = dh;
}
