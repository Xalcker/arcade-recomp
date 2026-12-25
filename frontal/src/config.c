#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "config.h"

/* Las de fábrica son las de The Simpsons. Los botones 3 a 6 solo las tiene el jugador 1: a los demás se les asignan en el menú */
static const struct { int accion; SDL_Scancode tecla; } fabrica[] = {
    { AC_DE(0, AC_ARR), SDL_SCANCODE_UP },   { AC_DE(0, AC_ABA), SDL_SCANCODE_DOWN },
    { AC_DE(0, AC_IZQ), SDL_SCANCODE_LEFT }, { AC_DE(0, AC_DER), SDL_SCANCODE_RIGHT },
    { AC_DE(0, AC_B1), SDL_SCANCODE_Z },     { AC_DE(0, AC_B2), SDL_SCANCODE_X },
    { AC_DE(0, AC_B3), SDL_SCANCODE_C },     { AC_DE(0, AC_B4), SDL_SCANCODE_Q },
    { AC_DE(0, AC_B5), SDL_SCANCODE_W },     { AC_DE(0, AC_B6), SDL_SCANCODE_E },
    { AC_DE(0, AC_START), SDL_SCANCODE_1 },  { AC_DE(0, AC_MONEDA), SDL_SCANCODE_5 },

    { AC_DE(1, AC_ARR), SDL_SCANCODE_R },    { AC_DE(1, AC_ABA), SDL_SCANCODE_F },
    { AC_DE(1, AC_IZQ), SDL_SCANCODE_D },    { AC_DE(1, AC_DER), SDL_SCANCODE_G },
    { AC_DE(1, AC_B1), SDL_SCANCODE_A },     { AC_DE(1, AC_B2), SDL_SCANCODE_S },
    { AC_DE(1, AC_START), SDL_SCANCODE_2 },  { AC_DE(1, AC_MONEDA), SDL_SCANCODE_6 },

    { AC_DE(2, AC_ARR), SDL_SCANCODE_I },    { AC_DE(2, AC_ABA), SDL_SCANCODE_K },
    { AC_DE(2, AC_IZQ), SDL_SCANCODE_J },    { AC_DE(2, AC_DER), SDL_SCANCODE_L },
    { AC_DE(2, AC_B1), SDL_SCANCODE_N },     { AC_DE(2, AC_B2), SDL_SCANCODE_M },
    { AC_DE(2, AC_START), SDL_SCANCODE_3 },  { AC_DE(2, AC_MONEDA), SDL_SCANCODE_7 },

    { AC_DE(3, AC_ARR), SDL_SCANCODE_KP_8 }, { AC_DE(3, AC_ABA), SDL_SCANCODE_KP_5 },
    { AC_DE(3, AC_IZQ), SDL_SCANCODE_KP_4 }, { AC_DE(3, AC_DER), SDL_SCANCODE_KP_6 },
    { AC_DE(3, AC_B1), SDL_SCANCODE_KP_1 },  { AC_DE(3, AC_B2), SDL_SCANCODE_KP_2 },
    { AC_DE(3, AC_START), SDL_SCANCODE_4 },  { AC_DE(3, AC_MONEDA), SDL_SCANCODE_8 },
};

/* Fijas: las órdenes del programa y las que mueven el menú */
static const struct { int accion; SDL_Scancode tecla; } fijas[] = {
    { AC_MENU, SDL_SCANCODE_ESCAPE },        { AC_M_ATRAS, SDL_SCANCODE_ESCAPE },
    { AC_GUARDAR, SDL_SCANCODE_F5 },         { AC_CARGAR, SDL_SCANCODE_F8 },
    { AC_RANURA_SIG, SDL_SCANCODE_F6 },      { AC_REINICIAR, SDL_SCANCODE_F3 },
    { AC_PAUSA, SDL_SCANCODE_P },            { AC_SILENCIO, SDL_SCANCODE_F9 },
    { AC_PANTALLA, SDL_SCANCODE_F11 },       { AC_REBOBINAR, SDL_SCANCODE_BACKSPACE },
    { AC_AVANCE, SDL_SCANCODE_TAB },         { AC_SERVICIO, SDL_SCANCODE_F2 },
    { AC_M_ARR, SDL_SCANCODE_UP },           { AC_M_ABA, SDL_SCANCODE_DOWN },
    { AC_M_IZQ, SDL_SCANCODE_LEFT },         { AC_M_DER, SDL_SCANCODE_RIGHT },
    { AC_M_ACEPTAR, SDL_SCANCODE_RETURN },   { AC_M_ACEPTAR, SDL_SCANCODE_KP_ENTER },
    { AC_M_ACEPTAR, SDL_SCANCODE_SPACE },
};

static const int reservadas[] = {
    SDL_SCANCODE_ESCAPE, SDL_SCANCODE_F2, SDL_SCANCODE_F3, SDL_SCANCODE_F5, SDL_SCANCODE_F6, SDL_SCANCODE_F8, SDL_SCANCODE_F9,
    SDL_SCANCODE_F11, SDL_SCANCODE_P, SDL_SCANCODE_BACKSPACE, SDL_SCANCODE_TAB
};

void config_teclas_de_fabrica(Config *c)
{
    memset(c->tecla, 0, sizeof c->tecla);
    for (size_t i = 0; i < SDL_arraysize(fabrica); i++) c->tecla[fabrica[i].accion] = fabrica[i].tecla;
}

void config_fabrica(Config *c)
{
    config_teclas_de_fabrica(c);
    c->volumen = 100;
    c->completa = 0;
    c->suave = 0;
    c->roms[0] = 0;
}

/* "j1_arr" ... para las líneas del archivo */
static void nombre_de(int accion, char *dst, size_t n)
{
    static const char *const de_jugador[AC_POR_JUGADOR] = {
        "izq", "der", "arr", "aba", "b1", "b2", "b3", "b4", "start", "b5", "b6", "moneda"
    };
    snprintf(dst, n, "j%d_%s", accion / AC_POR_JUGADOR + 1, de_jugador[accion % AC_POR_JUGADOR]);
}

void config_leer(Config *c, const char *ruta)
{
    FILE *f = fopen(ruta, "r");
    if (!f) return;
    char linea[CONFIG_ROMS + 16];
    int numero = 0;
    uint8_t dicho[AC_SALIR] = { 0 };    /* las acciones que el archivo menciona */
    while (fgets(linea, sizeof linea, f)) {
        numero++;
        linea[strcspn(linea, "\r\n")] = 0;
        if (!linea[0] || linea[0] == '#') continue;
        char *valor = strchr(linea, '=');
        int bien = 0;
        if (valor) {
            *valor++ = 0;
            if (!strcmp(linea, "volumen")) {
                int v = atoi(valor);
                c->volumen = v < 0 ? 0 : v > 100 ? 100 : v;
                bien = 1;
            } else if (!strcmp(linea, "pantalla_completa")) {
                c->completa = atoi(valor) != 0;
                bien = 1;
            } else if (!strcmp(linea, "filtro_suave")) {
                c->suave = atoi(valor) != 0;
                bien = 1;
            } else if (!strcmp(linea, "roms")) {
                snprintf(c->roms, sizeof c->roms, "%s", valor);
                bien = 1;
            } else {
                int a = arcade_accion_de_nombre(linea);
                SDL_Scancode s = *valor ? SDL_GetScancodeFromName(valor) : SDL_SCANCODE_UNKNOWN;
                if (a >= 0 && a < AC_SALIR && (s != SDL_SCANCODE_UNKNOWN || !*valor)) {
                    c->tecla[a] = s;
                    dicho[a] = 1;
                    bien = 1;
                }
            }
        }
        if (!bien) fprintf(stderr, "%s: no se entiende la línea %d\n", ruta, numero);
    }
    fclose(f);
    /* Un archivo de antes no menciona los botones 3 a 6: si su tecla de fábrica ya la usa otro control del archivo, se quedan sin
     * tecla, para que una sola no pulse dos */
    for (int a = 0; a < AC_SALIR; a++) {
        int en_jugador = a % AC_POR_JUGADOR;
        int nuevo = en_jugador == AC_B3 || en_jugador == AC_B4 || en_jugador == AC_B5 || en_jugador == AC_B6;
        if (!nuevo || dicho[a] || !c->tecla[a]) continue;
        for (int b = 0; b < AC_SALIR; b++)
            if (dicho[b] && c->tecla[b] == c->tecla[a]) {
                c->tecla[a] = 0;
                break;
            }
    }
}

int config_guardar(const Config *c, const char *ruta)
{
    FILE *f = fopen(ruta, "w");
    if (!f) return 1;
    fprintf(f, "# Configuración común de arcade-recomp. Las teclas son por posición física (teclado en inglés)\n");
    fprintf(f, "volumen=%d\npantalla_completa=%d\nfiltro_suave=%d\n", c->volumen, c->completa, c->suave);
    if (c->roms[0]) fprintf(f, "roms=%s\n", c->roms);
    Config de_fabrica;
    config_teclas_de_fabrica(&de_fabrica);
    for (int a = 0; a < AC_SALIR; a++) {
        if (!c->tecla[a] && !de_fabrica.tecla[a]) continue;    /* sin tecla y sin tenerla de fábrica: no hay qué decir */
        char nombre[16];
        nombre_de(a, nombre, sizeof nombre);
        fprintf(f, "%s=%s\n", nombre, c->tecla[a] ? SDL_GetScancodeName((SDL_Scancode)c->tecla[a]) : "");
    }
    int mal = ferror(f);
    if (fclose(f) != 0) mal = 1;
    return mal ? 1 : 0;
}

void config_tecla(const Config *c, SDL_Scancode s, int mayus, uint8_t pulsada[AC_TOTAL])
{
    if (s == SDL_SCANCODE_UNKNOWN) return;
    for (int a = 0; a < AC_SALIR; a++)
        if (c->tecla[a] == (int)s) pulsada[a] = 1;
    for (size_t i = 0; i < SDL_arraysize(fijas); i++)
        if (fijas[i].tecla == s) pulsada[fijas[i].accion == AC_RANURA_SIG && mayus ? AC_RANURA_ANT : fijas[i].accion] = 1;
}

const int *config_reservadas(int *n)
{
    *n = (int)SDL_arraysize(reservadas);
    return reservadas;
}
