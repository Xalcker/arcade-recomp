/*
 * El programa de cada juego: ventana, audio, teclado, mandos, menú, estados por ranura, rebobinado, avance rápido y memoria no
 * volátil, iguales para todos. El juego pone `arcade_juego` (arcade_juego.h).
 *
 *   <juego> CARPETA_DE_ROMS [--set nombre] [--escala N] [--pantalla-completa] [--datos carpeta] [--interprete] [--sin-sonido]
 *           [--cuadros N] [--guion ARCHIVO] [--sin-ritmo] [--foto ARCHIVO.ppm]
 *
 * La memoria no volátil y los estados van a la carpeta de datos (arcade_datos/<juego> por omisión), un archivo por set: <set>.nv,
 * <set>.sav (la ranura 0) y <set>.1.sav a <set>.9.sav. La configuración común (teclas, volumen y pantalla completa) va en
 * arcade_datos/arcade.ini; con --datos, en esa carpeta. El audio marca el ritmo: la emulación espera cuando hay cuatro cuadros de
 * audio sin reproducir; sin audio, al rebobinar y en el avance rápido se usa el reloj.
 *
 * Para probar sin tocar nada: --cuadros N sale tras N vueltas y no abre avisos; --guion ARCHIVO sustituye al teclado y a los
 * mandos (logica.h); --sin-ritmo corre tan rápido como pueda; --foto guarda al salir lo que se ve en la ventana. Una vuelta es un
 * cuadro jugado, o un paso del menú, de la pausa o del rebobinado, o cuatro cuadros en el avance rápido.
 */
#define SDL_MAIN_HANDLED
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <direct.h>
#define CREAR_CARPETA(r) _mkdir(r)
#else
#include <sys/stat.h>
#define CREAR_CARPETA(r) mkdir(r, 0755)
#endif

#include "arcade_juego.h"
#include "config.h"
#include "logica.h"
#include "menu.h"
#include "rebobinado.h"

#define NV_MAX           65536
#define CUADROS_EN_COLA  4
#define TROZO            1024              /* muestras estéreo que se piden de una vez */
#define UMBRAL_EJE       16000             /* cuánto hay que mover la palanca de un mando */
#define FOTO_CADA        4                 /* cuadros entre instantáneas del rebobinado */
#define REBOBINADO_BYTES (64u << 20)       /* alrededor de un minuto de historia */
#define VUELTAS_POR_PASO 2                 /* vueltas por instantánea que se retrocede: al doble de la velocidad del juego */
#define AVANCE_CUADROS   4                 /* cuadros por vuelta en el avance rápido */
#define NOTA_MS          2000

static struct {
    const ArcadeJuego *j;
    void *m;
    SDL_Window *ventana;
    SDL_Renderer *render;
    SDL_Texture *textura, *capa;
    SDL_AudioStream *audio;
    SDL_Gamepad *mando[ARCADE_JUGADORES];
    const char *set;
    char datos[512], ruta_config[600];
    Config cfg;
    int desatendido, silencio, ranura;
    long cuadro;                /* vueltas que lleva este programa */
    Uint64 proximo;             /* sin audio: cuándo toca la siguiente vuelta (ns); 0 = ya */
    size_t nv_n;
    int en_menu;
    Menu menu;
    char nota[80];              /* el aviso que se ve sobre el juego */
    Uint64 nota_hasta;
    Rebobinado *rebobinado;
    uint8_t *instantanea;
    size_t instantanea_max;
} p;
static uint8_t nv_guardada[NV_MAX], nv_actual[NV_MAX];
static uint32_t capa_pixeles[MENU_ANCHO * MENU_ALTO];

static void fallo(const char *texto)
{
    fprintf(stderr, "%s\n", texto);
    if (!p.desatendido) SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, p.j->id, texto, p.ventana);
}

/* Un aviso corto: en el menú si está abierto; si no, sobre el juego */
static void nota(const char *texto)
{
    if (p.en_menu) { menu_mensaje(&p.menu, texto); return; }
    snprintf(p.nota, sizeof p.nota, "%s", texto);
    p.nota_hasta = SDL_GetTicks() + NOTA_MS;
}

/* ---------- archivos ---------- */
static void ruta_de_datos(char *dst, size_t n, const char *ext)
{
    snprintf(dst, n, "%s/%s.%s", p.datos, p.set, ext);
}

/* La ranura 0 es <set>.sav, como cuando había una sola */
static void ruta_de_ranura(char *dst, size_t n, int ranura)
{
    if (ranura) snprintf(dst, n, "%s/%s.%d.sav", p.datos, p.set, ranura);
    else ruta_de_datos(dst, n, "sav");
}

/* El archivo entero en memoria (para liberar con free), o NULL */
static uint8_t *leer_archivo(const char *ruta, size_t *n)
{
    FILE *f = fopen(ruta, "rb");
    if (!f) return NULL;
    uint8_t *datos = NULL;
    long tam = fseek(f, 0, SEEK_END) ? -1 : ftell(f);
    if (tam >= 0 && !fseek(f, 0, SEEK_SET)) datos = malloc((size_t)tam + 1);
    if (datos && fread(datos, 1, (size_t)tam, f) != (size_t)tam) { free(datos); datos = NULL; }
    fclose(f);
    if (datos) *n = (size_t)tam;
    return datos;
}

/* Escribe aparte y cambia el nombre: si falla a medias, el archivo anterior sigue entero. 0 si va bien */
static int escribir_archivo(const char *ruta, const uint8_t *datos, size_t n)
{
    char aparte[640];
    snprintf(aparte, sizeof aparte, "%s.tmp", ruta);
    FILE *f = fopen(aparte, "wb");
    if (!f) return 1;
    int mal = fwrite(datos, 1, n, f) != n;
    if (fclose(f) != 0) mal = 1;
    if (mal) { remove(aparte); return 1; }
    remove(ruta);
    return rename(aparte, ruta) != 0;
}

static void guardar_config(void)
{
    if (config_guardar(&p.cfg, p.ruta_config)) fprintf(stderr, "no se pudo guardar %s\n", p.ruta_config);
}

static void guardar_nv(void)
{
    size_t n = p.j->nv(p.m, nv_actual, NV_MAX);
    if (!n || (n == p.nv_n && !memcmp(nv_actual, nv_guardada, n))) return;
    char ruta[600];
    ruta_de_datos(ruta, sizeof ruta, "nv");
    if (escribir_archivo(ruta, nv_actual, n)) { fprintf(stderr, "no se pudo guardar %s\n", ruta); return; }
    memcpy(nv_guardada, nv_actual, n);
    p.nv_n = n;
}

static void encender(void)
{
    char ruta[600];
    size_t n = 0;
    ruta_de_datos(ruta, sizeof ruta, "nv");
    uint8_t *nv = leer_archivo(ruta, &n);
    if (nv) fprintf(stderr, "memoria no volátil leída de %s\n", ruta);
    p.j->encender(p.m, nv, n);
    free(nv);
    p.nv_n = p.j->nv(p.m, nv_guardada, NV_MAX);       /* solo se escribe si el juego la cambia */
}

static unsigned ranuras_ocupadas(void)
{
    unsigned ocupadas = 0;
    for (int i = 0; i < MENU_RANURAS; i++) {
        char ruta[600];
        ruta_de_ranura(ruta, sizeof ruta, i);
        FILE *f = fopen(ruta, "rb");
        if (f) { ocupadas |= 1u << i; fclose(f); }
    }
    return ocupadas;
}

static void estado_guardar(void)
{
    char ruta[600], texto[80];
    size_t max = p.j->estado_tam(p.m);
    uint8_t *buf = malloc(max);
    size_t n = buf ? p.j->estado_guardar(p.m, buf, max) : 0;
    ruta_de_ranura(ruta, sizeof ruta, p.ranura);
    snprintf(texto, sizeof texto, "No se pudo guardar la ranura %d", p.ranura);
    if (!n) fprintf(stderr, "no se guardó el estado\n");
    else if (escribir_archivo(ruta, buf, n)) fprintf(stderr, "no se pudo crear %s\n", ruta);
    else {
        printf("estado guardado en el cuadro %ld: %s\n", p.cuadro, ruta);
        snprintf(texto, sizeof texto, "Guardado en la ranura %d", p.ranura);
    }
    nota(texto);
    free(buf);
}

/* 0 si se cargó */
static int estado_cargar(void)
{
    char ruta[600], err[600] = "", texto[80];
    size_t n = 0;
    ruta_de_ranura(ruta, sizeof ruta, p.ranura);
    uint8_t *buf = leer_archivo(ruta, &n);
    int mal = 1;
    snprintf(texto, sizeof texto, "No se pudo cargar la ranura %d", p.ranura);
    if (!buf) {
        fprintf(stderr, "no se cargó: no se pudo abrir %s\n", ruta);
        snprintf(texto, sizeof texto, "La ranura %d está vacía", p.ranura);
    } else if (p.j->estado_cargar(p.m, buf, n, err, sizeof err)) {
        fprintf(stderr, "no se cargó: %s: %s\n", ruta, err);
    } else {
        mal = 0;
        if (p.audio) SDL_ClearAudioStream(p.audio);     /* sin sonido atrasado */
        if (p.rebobinado) rebobinado_olvidar(p.rebobinado);
        printf("estado cargado en el cuadro %ld: %s\n", p.cuadro, ruta);
        snprintf(texto, sizeof texto, "Ranura %d cargada", p.ranura);
    }
    free(buf);
    if (!mal) p.en_menu = 0;
    nota(texto);
    return mal;
}

static void reiniciar(void)
{
    p.j->reiniciar(p.m);
    if (p.rebobinado) rebobinado_olvidar(p.rebobinado);
    p.en_menu = 0;
    nota("Reiniciado");
}

static void cambiar_ranura(int paso)
{
    p.ranura = (p.ranura + paso + MENU_RANURAS) % MENU_RANURAS;
    char texto[80];
    snprintf(texto, sizeof texto, "Ranura %d (%s)", p.ranura, (ranuras_ocupadas() >> p.ranura) & 1 ? "ocupada" : "vacía");
    nota(texto);
}

/* ---------- controles ---------- */
static void mando_abrir(SDL_JoystickID id)
{
    for (int i = 0; i < ARCADE_JUGADORES; i++)
        if (p.mando[i] && SDL_GetGamepadID(p.mando[i]) == id) return;
    for (int i = 0; i < ARCADE_JUGADORES; i++)
        if (!p.mando[i]) { p.mando[i] = SDL_OpenGamepad(id); return; }
}

static void mando_cerrar(SDL_JoystickID id)
{
    for (int i = 0; i < ARCADE_JUGADORES; i++)
        if (p.mando[i] && SDL_GetGamepadID(p.mando[i]) == id) {
            SDL_CloseGamepad(p.mando[i]);
            p.mando[i] = NULL;
        }
}

/* El mando i es el jugador i: cruceta o palanca izquierda; X o B, botón 1; A o Y, botón 2; Start y Back (moneda). Cualquiera abre
 * el menú con LB+RB y lo mueve: A acepta y B vuelve */
static void leer_mando(int i, uint8_t pulsada[AC_TOTAL])
{
    static const struct { int accion; SDL_GamepadButton boton; } botones[] = {
        { AC_ARR, SDL_GAMEPAD_BUTTON_DPAD_UP },     { AC_ABA, SDL_GAMEPAD_BUTTON_DPAD_DOWN },
        { AC_IZQ, SDL_GAMEPAD_BUTTON_DPAD_LEFT },   { AC_DER, SDL_GAMEPAD_BUTTON_DPAD_RIGHT },
        { AC_B1, SDL_GAMEPAD_BUTTON_WEST },         { AC_B1, SDL_GAMEPAD_BUTTON_EAST },
        { AC_B2, SDL_GAMEPAD_BUTTON_SOUTH },        { AC_B2, SDL_GAMEPAD_BUTTON_NORTH },
        { AC_START, SDL_GAMEPAD_BUTTON_START },     { AC_MONEDA, SDL_GAMEPAD_BUTTON_BACK },
    };
    SDL_Gamepad *g = p.mando[i];
    for (size_t b = 0; b < SDL_arraysize(botones); b++)
        if (SDL_GetGamepadButton(g, botones[b].boton)) pulsada[AC_DE(i, botones[b].accion)] = 1;
    int x = SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_LEFTX), y = SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_LEFTY);
    if (x < -UMBRAL_EJE) pulsada[AC_DE(i, AC_IZQ)] = 1;
    if (x > UMBRAL_EJE) pulsada[AC_DE(i, AC_DER)] = 1;
    if (y < -UMBRAL_EJE) pulsada[AC_DE(i, AC_ARR)] = 1;
    if (y > UMBRAL_EJE) pulsada[AC_DE(i, AC_ABA)] = 1;

    if (y < -UMBRAL_EJE || SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_DPAD_UP)) pulsada[AC_M_ARR] = 1;
    if (y > UMBRAL_EJE || SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_DPAD_DOWN)) pulsada[AC_M_ABA] = 1;
    if (x < -UMBRAL_EJE || SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_DPAD_LEFT)) pulsada[AC_M_IZQ] = 1;
    if (x > UMBRAL_EJE || SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_DPAD_RIGHT)) pulsada[AC_M_DER] = 1;
    if (SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_SOUTH)) pulsada[AC_M_ACEPTAR] = 1;
    if (SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_EAST)) pulsada[AC_M_ATRAS] = 1;
    if (SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER) &&
        SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER)) pulsada[AC_MENU] = 1;
}

static void leer_controles(uint8_t pulsada[AC_TOTAL])
{
    int n = 0;
    const bool *estado = SDL_GetKeyboardState(&n);
    SDL_Keymod mod = SDL_GetModState();
    for (int s = 0; s < n; s++)
        if (estado[s]) config_tecla(&p.cfg, (SDL_Scancode)s, (mod & SDL_KMOD_SHIFT) != 0, pulsada);
    if (mod & SDL_KMOD_ALT) pulsada[AC_M_ACEPTAR] = 0;       /* Alt+Enter es la pantalla completa */
    for (int i = 0; i < ARCADE_JUGADORES; i++)
        if (p.mando[i]) leer_mando(i, pulsada);
}

/* El guion en lugar del teclado y los mandos. Devuelve la tecla que empieza a pulsarse en esta vuelta, o ninguna */
static SDL_Scancode leer_guion(const ArcadeGuion *g, uint8_t pulsada[AC_TOTAL])
{
    SDL_Scancode nueva = SDL_SCANCODE_UNKNOWN;
    arcade_guion_aplicar(g, p.cuadro, pulsada);
    for (int i = 0; i < g->n; i++) {
        if (g->linea[i].accion >= 0 || p.cuadro < g->linea[i].desde || p.cuadro >= g->linea[i].hasta) continue;
        SDL_Scancode s = SDL_GetScancodeFromName(g->linea[i].tecla);
        config_tecla(&p.cfg, s, 0, pulsada);
        if (p.cuadro == g->linea[i].desde) nueva = s;
    }
    return nueva;
}

static void alternar_pantalla(void)
{
    p.cfg.completa = !(SDL_GetWindowFlags(p.ventana) & SDL_WINDOW_FULLSCREEN);
    SDL_SetWindowFullscreen(p.ventana, p.cfg.completa);
    if (p.cfg.completa) SDL_HideCursor(); else SDL_ShowCursor();
    p.menu.completa = p.cfg.completa;
    guardar_config();
}

static void volumen(void)
{
    if (p.audio) SDL_SetAudioStreamGain(p.audio, (float)p.cfg.volumen / 100.0f);
}

/* ---------- menú ---------- */
static void abrir_menu(void)
{
    menu_abrir(&p.menu, p.ranura, p.cfg.volumen, (SDL_GetWindowFlags(p.ventana) & SDL_WINDOW_FULLSCREEN) != 0,
               ranuras_ocupadas());
    p.en_menu = 1;
    p.nota_hasta = 0;
}

/* La tecla que se esperaba para un control */
static void asignar(SDL_Scancode s)
{
    int n = 0;
    const int *reservadas = config_reservadas(&n);
    p.menu.esperando = 0;
    menu_mensaje(&p.menu, "");
    if (s == SDL_SCANCODE_ESCAPE) return;
    if (arcade_asignar(p.cfg.tecla, menu_control_elegido(&p.menu), s, reservadas, n))
        menu_mensaje(&p.menu, "Esa tecla la usa el programa");
    else
        guardar_config();
}

/* Devuelve 1 si hay que salir */
static int orden_del_menu(MenuOrden orden)
{
    switch (orden) {
    case MENU_CERRAR: p.en_menu = 0; break;
    case MENU_RANURA: p.ranura = p.menu.ranura; break;
    case MENU_GUARDAR: estado_guardar(); p.menu.ocupadas = ranuras_ocupadas(); break;
    case MENU_CARGAR: estado_cargar(); break;
    case MENU_REINICIAR: reiniciar(); break;
    case MENU_VOLUMEN: p.cfg.volumen = p.menu.volumen; volumen(); guardar_config(); break;
    case MENU_PANTALLA: alternar_pantalla(); break;
    case MENU_FABRICA:
        config_teclas_de_fabrica(&p.cfg);
        guardar_config();
        menu_mensaje(&p.menu, "Teclas de fábrica");
        break;
    case MENU_SALIR: return 1;
    default: break;
    }
    return 0;
}

/* ---------- audio, ritmo e imagen ---------- */
/* Cómo se llama la tecla en este teclado, para el menú. En el archivo de configuración van los nombres por posición de SDL */
static void nombre_de_tecla(int s, char *dst, size_t n)
{
    static const char *const en_espanol[][2] = {
        { "Up", "Flecha arriba" },     { "Down", "Flecha abajo" },    { "Left", "Flecha izq." },
        { "Right", "Flecha der." },    { "Space", "Espacio" },        { "Return", "Enter" },
        { "Left Shift", "Mayús izq." }, { "Right Shift", "Mayús der." }, { "Left Ctrl", "Ctrl izq." },
        { "Right Ctrl", "Ctrl der." }, { "Left Alt", "Alt izq." },    { "Right Alt", "Alt der." },
    };
    if (!s) { snprintf(dst, n, "-"); return; }
    const char *nombre = SDL_GetKeyName(SDL_GetKeyFromScancode((SDL_Scancode)s, SDL_KMOD_NONE, false));
    if (!*nombre) nombre = SDL_GetScancodeName((SDL_Scancode)s);
    for (size_t i = 0; i < SDL_arraysize(en_espanol); i++)
        if (!strcmp(nombre, en_espanol[i][0])) nombre = en_espanol[i][1];
    if (!strncmp(nombre, "Keypad ", 7)) snprintf(dst, n, "Núm %s", nombre + 7);
    else snprintf(dst, n, "%s", nombre);
}

static void sacar_audio(int tirar)
{
    int16_t trozo[2 * TROZO];
    size_t n;
    while ((n = p.j->audio(p.m, trozo, TROZO)) > 0) {
        if (!p.audio || tirar) continue;              /* sin tarjeta, o en el avance rápido */
        if (p.silencio) memset(trozo, 0, n * 4);
        SDL_PutAudioStreamData(p.audio, trozo, (int)(n * 4));
    }
}

static void esperar_reloj(void)
{
    Uint64 periodo = (Uint64)(1e9 / p.j->cuadros_por_segundo), ahora = SDL_GetTicksNS();
    if (!p.proximo || ahora > p.proximo + 5 * periodo) p.proximo = ahora;
    if (ahora < p.proximo) SDL_DelayPrecise(p.proximo - ahora);
    p.proximo += periodo;
}

static void esperar(void)
{
    if (!p.audio) { esperar_reloj(); return; }
    int cuadro_bytes = (int)(p.j->frecuencia_audio / p.j->cuadros_por_segundo) * 4;
    Uint64 desde = SDL_GetTicks();
    p.proximo = 0;
    while (SDL_GetAudioStreamQueued(p.audio) > CUADROS_EN_COLA * cuadro_bytes) {
        SDL_Delay(1);
        if (SDL_GetTicks() - desde > 500) {
            fprintf(stderr, "el audio no avanza: sigo sin sonido\n");
            SDL_DestroyAudioStream(p.audio);
            p.audio = NULL;
            return;
        }
    }
}

static void dibujar(void)
{
    int w = 0, h = 0, x, y, dw, dh;
    SDL_GetCurrentRenderOutputSize(p.render, &w, &h);
    arcade_encajar(w, h, &x, &y, &dw, &dh);
    SDL_FRect destino = { (float)x, (float)y, (float)dw, (float)dh };
    SDL_SetRenderDrawColor(p.render, 0, 0, 0, 255);
    SDL_RenderClear(p.render);
    SDL_RenderTexture(p.render, p.textura, NULL, &destino);

    if (p.en_menu) {
        for (int i = 0; i < MENU_CONTROLES; i++)
            nombre_de_tecla(p.cfg.tecla[menu_control(&p.menu, i)], p.menu.teclas[i], sizeof p.menu.teclas[i]);
        menu_dibujar(&p.menu, capa_pixeles);
    } else if (SDL_GetTicks() < p.nota_hasta) {
        menu_dibujar_aviso(p.nota, capa_pixeles);
    } else {
        return;
    }
    SDL_UpdateTexture(p.capa, NULL, capa_pixeles, MENU_ANCHO * 4);
    SDL_RenderTexture(p.render, p.capa, NULL, &destino);
}

static void presentar(void)
{
    dibujar();
    SDL_RenderPresent(p.render);
}

static void refrescar_imagen(void)
{
    SDL_UpdateTexture(p.textura, NULL, p.j->imagen(p.m), p.j->ancho * 4);
}

static int foto(const char *ruta)
{
    dibujar();
    SDL_Surface *leida = SDL_RenderReadPixels(p.render, NULL);
    SDL_Surface *rgb = leida ? SDL_ConvertSurface(leida, SDL_PIXELFORMAT_RGB24) : NULL;
    FILE *f = rgb ? fopen(ruta, "wb") : NULL;
    int mal = !f;
    if (f) {
        fprintf(f, "P6\n%d %d\n255\n", rgb->w, rgb->h);
        for (int y = 0; y < rgb->h; y++)
            if (fwrite((const uint8_t *)rgb->pixels + (size_t)y * (size_t)rgb->pitch, 3, (size_t)rgb->w, f) != (size_t)rgb->w) mal = 1;
        if (fclose(f) != 0) mal = 1;
    }
    SDL_DestroySurface(rgb);
    SDL_DestroySurface(leida);
    return mal;
}

/* ---------- juego ---------- */
static void jugar_un_cuadro(const ArcadeEntradas *e, int tirar_audio)
{
    p.j->cuadro(p.m, e);
    sacar_audio(tirar_audio);
    if (p.rebobinado && rebobinado_cuadro(p.rebobinado, e))
        rebobinado_guardar(p.rebobinado, p.instantanea, p.j->estado_guardar(p.m, p.instantanea, p.instantanea_max));
}

static void paso_atras(void)
{
    const uint8_t *estado;
    const ArcadeEntradas *entradas;
    size_t n;
    int cuantas;
    char err[200] = "";
    if (!rebobinado_atras(p.rebobinado, &estado, &n, &entradas, &cuantas)) return;
    if (p.j->estado_cargar(p.m, estado, n, err, sizeof err)) {
        fprintf(stderr, "no se pudo rebobinar: %s\n", err);
        rebobinado_olvidar(p.rebobinado);
        return;
    }
    for (int i = 0; i < cuantas; i++) {
        p.j->cuadro(p.m, &entradas[i]);
        sacar_audio(1);
    }
    refrescar_imagen();
}

/* ---------- programa ---------- */
int main(int argc, char **argv)
{
    const char *roms = NULL, *datos = NULL, *ruta_guion = NULL, *ruta_foto = NULL;
    int escala = 3, interprete = 0, sin_sonido = 0, sin_ritmo = 0, completa = 0, mal_uso = 0;
    long cuadros_max = 0;
    p.j = &arcade_juego;
    p.set = p.j->set;
    for (int i = 1; i < argc; i++) {
        int con_valor = i + 1 < argc;
        if (con_valor && !strcmp(argv[i], "--set")) p.set = argv[++i];
        else if (con_valor && !strcmp(argv[i], "--escala")) escala = atoi(argv[++i]);
        else if (con_valor && !strcmp(argv[i], "--datos")) datos = argv[++i];
        else if (con_valor && !strcmp(argv[i], "--cuadros")) cuadros_max = strtol(argv[++i], NULL, 10);
        else if (con_valor && !strcmp(argv[i], "--guion")) ruta_guion = argv[++i];
        else if (con_valor && !strcmp(argv[i], "--foto")) ruta_foto = argv[++i];
        else if (!strcmp(argv[i], "--interprete")) interprete = 1;
        else if (!strcmp(argv[i], "--sin-sonido")) sin_sonido = 1;
        else if (!strcmp(argv[i], "--sin-ritmo")) sin_ritmo = 1;
        else if (!strcmp(argv[i], "--pantalla-completa")) completa = 1;
        else if (argv[i][0] != '-' && !roms) roms = argv[i];
        else { fprintf(stderr, "argumento no válido: %s\n", argv[i]); mal_uso = 1; }
    }
    if (mal_uso || !roms) {
        fprintf(stderr,
                "uso: %s CARPETA_DE_ROMS [--set nombre] [--escala N] [--pantalla-completa] [--datos carpeta] [--interprete]\n"
                "     [--sin-sonido] [--cuadros N] [--guion ARCHIVO] [--sin-ritmo] [--foto ARCHIVO.ppm]\n", p.j->id);
        return 2;
    }
    p.desatendido = cuadros_max > 0 || ruta_guion != NULL;
    if (escala < 1 || escala > 8) escala = 3;

    static ArcadeGuion guion;
    char err[600] = "";
    if (ruta_guion && arcade_guion_leer(&guion, ruta_guion, err, sizeof err)) { fallo(err); return 1; }

    p.m = p.j->abrir(roms, p.set, interprete, err, sizeof err);
    if (!p.m) { fallo(err); return 1; }

    if (datos) {
        snprintf(p.datos, sizeof p.datos, "%s", datos);
        snprintf(p.ruta_config, sizeof p.ruta_config, "%s/arcade.ini", datos);
    } else {
        CREAR_CARPETA("arcade_datos");
        snprintf(p.datos, sizeof p.datos, "arcade_datos/%s", p.j->id);
        snprintf(p.ruta_config, sizeof p.ruta_config, "arcade_datos/arcade.ini");
    }
    CREAR_CARPETA(p.datos);
    encender();

    SDL_SetMainReady();
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) { fallo(SDL_GetError()); p.j->cerrar(p.m); return 1; }
    config_fabrica(&p.cfg);
    config_leer(&p.cfg, p.ruta_config);
    char titulo[160];
    snprintf(titulo, sizeof titulo, "%s (%s) - %s", p.j->id, p.set, p.j->recompilado(p.m) ? "recompilado" : "intérprete");
    int alto = p.j->alto * escala;
    completa = completa || p.cfg.completa;
    SDL_WindowFlags marcas = SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY | (completa ? SDL_WINDOW_FULLSCREEN : 0);
    if (!SDL_CreateWindowAndRenderer(titulo, alto * 4 / 3, alto, marcas, &p.ventana, &p.render) ||
        !(p.textura = SDL_CreateTexture(p.render, SDL_PIXELFORMAT_XRGB8888, SDL_TEXTUREACCESS_STREAMING, p.j->ancho, p.j->alto)) ||
        !(p.capa = SDL_CreateTexture(p.render, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, MENU_ANCHO, MENU_ALTO))) {
        fallo(SDL_GetError());
        SDL_Quit();
        p.j->cerrar(p.m);
        return 1;
    }
    SDL_SetTextureScaleMode(p.textura, SDL_SCALEMODE_NEAREST);
    SDL_SetTextureScaleMode(p.capa, SDL_SCALEMODE_NEAREST);
    SDL_SetTextureBlendMode(p.capa, SDL_BLENDMODE_BLEND);
    if (completa) SDL_HideCursor();
    if (!sin_sonido && SDL_InitSubSystem(SDL_INIT_AUDIO)) {
        SDL_AudioSpec spec = { SDL_AUDIO_S16, 2, p.j->frecuencia_audio };
        p.audio = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, NULL, NULL);
        if (p.audio) SDL_ResumeAudioStreamDevice(p.audio);
        else fprintf(stderr, "sin audio: %s\n", SDL_GetError());
    }
    volumen();
    int con_audio = p.audio != NULL;

    p.instantanea_max = p.j->estado_tam(p.m);
    p.instantanea = malloc(p.instantanea_max);
    if (p.instantanea) p.rebobinado = rebobinado_nuevo(FOTO_CADA, REBOBINADO_BYTES);

    static uint8_t antes[AC_TOTAL];
    ArcadeRepeticion repeticion = { { 0 }, { 0 } };
    int salir = 0, pausa = 0, soltar = 0, vueltas_atras = 0;
    Uint64 inicio = SDL_GetTicksNS();
    while (!salir && (cuadros_max <= 0 || p.cuadro < cuadros_max)) {
        SDL_Event ev;
        SDL_Scancode nueva = SDL_SCANCODE_UNKNOWN;     /* la tecla que se acaba de pulsar, para asignarla */
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_EVENT_QUIT) salir = 1;
            else if (ev.type == SDL_EVENT_GAMEPAD_ADDED) mando_abrir(ev.gdevice.which);
            else if (ev.type == SDL_EVENT_GAMEPAD_REMOVED) mando_cerrar(ev.gdevice.which);
            else if (ev.type == SDL_EVENT_KEY_DOWN && !ev.key.repeat) {
                if (ev.key.scancode == SDL_SCANCODE_RETURN && (ev.key.mod & SDL_KMOD_ALT)) alternar_pantalla();
                else if (!ruta_guion) nueva = ev.key.scancode;
            }
        }
        if (salir) break;

        uint8_t pulsada[AC_TOTAL] = { 0 };
        if (ruta_guion) nueva = leer_guion(&guion, pulsada);
        else leer_controles(pulsada);
        unsigned ordenes = arcade_ordenes(antes, pulsada);
        double ahora = ruta_guion ? (double)p.cuadro / p.j->cuadros_por_segundo : (double)SDL_GetTicks() / 1000.0;
        if (ordenes & AC_ORDEN(AC_SALIR)) break;

        if (p.en_menu && p.menu.esperando) {           /* nada más que la tecla nueva, o cancelar */
            arcade_menu_teclas(&repeticion, pulsada, ahora);
            if (nueva != SDL_SCANCODE_UNKNOWN) asignar(nueva);
            else if (ordenes & AC_ORDEN(AC_M_ATRAS)) asignar(SDL_SCANCODE_ESCAPE);
        } else {
            if (ordenes & AC_ORDEN(AC_SILENCIO)) p.silencio = !p.silencio;
            if (ordenes & AC_ORDEN(AC_PANTALLA)) alternar_pantalla();
            if (p.en_menu) {
                unsigned teclas = arcade_menu_teclas(&repeticion, pulsada, ahora);
                if ((ordenes & AC_ORDEN(AC_MENU)) && !pulsada[AC_M_ATRAS]) p.en_menu = 0;     /* LB+RB también cierra */
                else if (orden_del_menu(menu_entrada(&p.menu, teclas))) break;
            } else if (ordenes & AC_ORDEN(AC_MENU)) {
                abrir_menu();
                arcade_menu_reiniciar(&repeticion, pulsada, ahora);
            } else {
                if (ordenes & AC_ORDEN(AC_GUARDAR)) estado_guardar();
                if (ordenes & AC_ORDEN(AC_CARGAR)) estado_cargar();
                if (ordenes & AC_ORDEN(AC_REINICIAR)) reiniciar();
                if (ordenes & AC_ORDEN(AC_RANURA_SIG)) cambiar_ranura(1);
                if (ordenes & AC_ORDEN(AC_RANURA_ANT)) cambiar_ranura(-1);
                if (ordenes & AC_ORDEN(AC_PAUSA)) pausa = !pausa;
            }
        }

        if (p.en_menu || pausa) {
            if (p.en_menu) soltar = 1;    /* al cerrar, lo que siga pulsado no llega al juego */
            presentar();
            SDL_Delay(10);
            p.proximo = 0;
            if (ruta_guion) p.cuadro++;       /* con guion el tiempo sigue: si no, la pausa no acabaría */
            continue;
        }

        if (pulsada[AC_REBOBINAR] && p.rebobinado) {
            if (!vueltas_atras && p.audio) SDL_ClearAudioStream(p.audio);
            if (vueltas_atras++ % VUELTAS_POR_PASO == 0) paso_atras();
            if (!sin_ritmo) esperar_reloj();
            presentar();
            p.cuadro++;
            continue;
        }
        vueltas_atras = 0;

        int avance = pulsada[AC_AVANCE];
        if (!sin_ritmo) { if (avance) esperar_reloj(); else esperar(); }
        ArcadeEntradas entradas;
        arcade_entradas_de(pulsada, &entradas);
        if (soltar) {
            static const ArcadeEntradas nada;
            if (memcmp(&entradas, &nada, sizeof nada)) entradas = nada;
            else soltar = 0;
        }
        for (int i = 0; i < (avance ? AVANCE_CUADROS : 1); i++) jugar_un_cuadro(&entradas, avance);
        refrescar_imagen();
        presentar();
        if (++p.cuadro % 600 == 0) guardar_nv();
    }

    double s = (double)(SDL_GetTicksNS() - inicio) / 1e9;
    printf("%s: %ld cuadros en %.2f s (%.2f cuadros/s), %s, audio %s\n", p.j->id, p.cuadro, s,
           s > 0 ? (double)p.cuadro / s : 0.0, p.j->recompilado(p.m) ? "recompilado" : "intérprete", con_audio ? "sí" : "no");
    if (p.j->resumen) {
        char linea[256];
        p.j->resumen(p.m, linea, sizeof linea);
        printf("%s\n", linea);
    }
    int salida = 0;
    if (ruta_foto && foto(ruta_foto)) { fprintf(stderr, "no se pudo guardar %s\n", ruta_foto); salida = 1; }
    guardar_nv();
    rebobinado_libre(p.rebobinado);
    free(p.instantanea);
    for (int i = 0; i < ARCADE_JUGADORES; i++)
        if (p.mando[i]) SDL_CloseGamepad(p.mando[i]);
    if (p.audio) SDL_DestroyAudioStream(p.audio);
    SDL_DestroyTexture(p.capa);
    SDL_DestroyTexture(p.textura);
    SDL_DestroyRenderer(p.render);
    SDL_DestroyWindow(p.ventana);
    SDL_Quit();
    p.j->cerrar(p.m);
    return salida;
}
