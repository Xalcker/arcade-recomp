#include <stdio.h>
#include <string.h>

#include "logica.h"

#define REPITE_A_LOS 0.4
#define REPITE_CADA  0.07

int arcade_accion_de_nombre(const char *nombre)
{
    static const char *const de_jugador[AC_POR_JUGADOR] = {
        "izq", "der", "arr", "aba", "b1", "b2", "b3", "b4", "start", "b5", "b6", "moneda"
    };
    static const char *const ordenes[AC_TOTAL - AC_SALIR] = {
        "salir", "guardar", "cargar", "reiniciar", "pausa", "silencio", "pantalla",
        "menu", "ranura_sig", "ranura_ant", "rebobinar", "avance", "servicio",
        "m_arr", "m_aba", "m_izq", "m_der", "m_aceptar", "m_atras"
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
        for (int a = AC_IZQ; a <= AC_B6; a++)
            if (pulsada[AC_DE(j, a)]) e->jugador[j] |= (uint16_t)(1u << a);
        if (pulsada[AC_DE(j, AC_MONEDA)]) e->monedas |= (uint8_t)(1u << j);
    }
}

int arcade_botones(int declarados)
{
    return declarados <= 0 ? 2 : declarados > ARCADE_BOTONES ? ARCADE_BOTONES : declarados;
}

unsigned arcade_mando_botones(int botones, unsigned mando)
{
    static const unsigned pocos[2] = { MANDO_OESTE | MANDO_ESTE, MANDO_SUR | MANDO_NORTE };
    static const unsigned muchos[ARCADE_BOTONES] = {
        MANDO_OESTE, MANDO_NORTE, MANDO_DERECHO, MANDO_SUR, MANDO_ESTE, MANDO_GATILLO
    };
    int n = arcade_botones(botones);
    const unsigned *de = n <= 2 ? pocos : muchos;
    unsigned salen = 0;
    for (int k = 0; k < n; k++)
        if (mando & de[k]) salen |= 1u << k;
    return salen;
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

void arcade_menu_reiniciar(ArcadeRepeticion *r, const uint8_t pulsada[AC_TOTAL], double ahora)
{
    for (int i = 0; i < 6; i++) {
        r->antes[i] = pulsada[AC_M_ARR + i];
        r->cuando[i] = ahora + REPITE_A_LOS;
    }
}

unsigned arcade_menu_teclas(ArcadeRepeticion *r, const uint8_t pulsada[AC_TOTAL], double ahora)
{
    unsigned salen = 0;
    for (int i = 0; i < 6; i++) {
        uint8_t abajo = pulsada[AC_M_ARR + i];
        if (abajo && !r->antes[i]) {
            salen |= 1u << i;
            r->cuando[i] = ahora + REPITE_A_LOS;
        } else if (abajo && (1u << i) <= MI_DER && ahora >= r->cuando[i]) {   /* solo las direcciones repiten */
            salen |= 1u << i;
            r->cuando[i] = ahora + REPITE_CADA;
        }
        r->antes[i] = abajo;
    }
    return salen;
}

int arcade_asignar(int codigo[AC_TOTAL], int accion, int nueva, const int *reservadas, int n)
{
    for (int i = 0; i < n; i++)
        if (reservadas[i] == nueva) return -1;
    for (int a = 0; a < AC_SALIR; a++)
        if (a != accion && codigo[a] == nueva) codigo[a] = codigo[accion];
    codigo[accion] = nueva;
    return 0;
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
        int resto = 0;
        numero++;
        if (linea[0] == '#' || linea[0] == '\n' || linea[0] == '\r') continue;
        size_t largo = strlen(linea);
        while (largo && (linea[largo - 1] == '\n' || linea[largo - 1] == '\r' || linea[largo - 1] == ' ')) linea[--largo] = 0;
        int accion = -1, vale = 0;
        const char *nombre = "";
        if (sscanf(linea, "%ld %ld %n", &desde, &hasta, &resto) == 2 && resto) {
            nombre = linea + resto;
            if (!strncmp(nombre, "t:", 2)) {
                nombre += 2;
                vale = *nombre != 0 && strlen(nombre) < sizeof g->linea[0].tecla;
            } else {
                accion = arcade_accion_de_nombre(nombre);
                vale = accion >= 0;
                nombre = "";
            }
        }
        if (!vale || g->n >= ARCADE_GUION_MAX) {
            snprintf(err, errn, "guion %s: la línea %d no vale", ruta, numero);
            mal = 1;
        } else {
            g->linea[g->n].desde = desde;
            g->linea[g->n].hasta = hasta;
            g->linea[g->n].accion = accion;
            snprintf(g->linea[g->n].tecla, sizeof g->linea[0].tecla, "%s", nombre);
            g->n++;
        }
    }
    fclose(f);
    return mal;
}

void arcade_guion_aplicar(const ArcadeGuion *g, long cuadro, uint8_t pulsada[AC_TOTAL])
{
    for (int i = 0; i < g->n; i++)
        if (g->linea[i].accion >= 0 && cuadro >= g->linea[i].desde && cuadro < g->linea[i].hasta)
            pulsada[g->linea[i].accion] = 1;
}

void arcade_encajar(int w, int h, int *x, int *y, int *ancho, int *alto)
{
    arcade_encajar_en(w, h, 4, 3, x, y, ancho, alto);
}

void arcade_encajar_en(int w, int h, int num, int den, int *x, int *y, int *ancho, int *alto)
{
    int dw = w, dh = (int)((long long)w * den / num);
    if (dh > h) { dh = h; dw = (int)((long long)h * num / den); }
    *x = (w - dw) / 2;
    *y = (h - dh) / 2;
    *ancho = dw;
    *alto = dh;
}
