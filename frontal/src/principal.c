/*
 * El programa de cada juego: ventana, audio, teclado, mandos, estados y memoria no volátil, iguales para todos. El juego pone
 * `arcade_juego` (arcade_juego.h).
 *
 *   <juego> CARPETA_DE_ROMS [--set nombre] [--escala N] [--pantalla-completa] [--datos carpeta] [--interprete] [--sin-sonido]
 *           [--cuadros N] [--guion ARCHIVO] [--sin-ritmo] [--foto ARCHIVO.ppm]
 *
 * La memoria no volátil y el estado guardado van a la carpeta de datos (arcade_datos/<juego> por omisión), un archivo por set:
 * <set>.nv y <set>.sav. El audio marca el ritmo: la emulación espera cuando hay cuatro cuadros de audio sin reproducir; sin
 * audio se usa el reloj.
 *
 * Para probar sin tocar nada: --cuadros N sale tras N cuadros y no abre avisos; --guion ARCHIVO sustituye al teclado y a los
 * mandos (logica.h); --sin-ritmo corre tan rápido como pueda; --foto guarda al salir lo que se ve en la ventana.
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
#include "logica.h"

#define NV_MAX          65536
#define CUADROS_EN_COLA 4
#define TROZO           1024      /* muestras estéreo que se piden de una vez */
#define UMBRAL_EJE      16000     /* cuánto hay que mover la palanca de un mando */

/* Las teclas, iguales en todos los juegos (las de The Simpsons). Por su posición física, no por la letra que traiga el teclado */
static const struct { int accion; SDL_Scancode tecla; } teclas[] = {
    { AC_DE(0, AC_ARR), SDL_SCANCODE_UP },   { AC_DE(0, AC_ABA), SDL_SCANCODE_DOWN },
    { AC_DE(0, AC_IZQ), SDL_SCANCODE_LEFT }, { AC_DE(0, AC_DER), SDL_SCANCODE_RIGHT },
    { AC_DE(0, AC_B1), SDL_SCANCODE_Z },     { AC_DE(0, AC_B2), SDL_SCANCODE_X },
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

    { AC_SALIR, SDL_SCANCODE_ESCAPE },       { AC_GUARDAR, SDL_SCANCODE_F5 },
    { AC_CARGAR, SDL_SCANCODE_F8 },          { AC_REINICIAR, SDL_SCANCODE_F3 },
    { AC_PAUSA, SDL_SCANCODE_P },            { AC_SILENCIO, SDL_SCANCODE_F9 },
    { AC_PANTALLA, SDL_SCANCODE_F11 },
};

static struct {
    const ArcadeJuego *j;
    void *m;
    SDL_Window *ventana;
    SDL_Renderer *render;
    SDL_Texture *textura;
    SDL_AudioStream *audio;
    SDL_Gamepad *mando[ARCADE_JUGADORES];
    const char *set;
    char datos[512];
    int desatendido, silencio;
    long cuadro;                /* cuadros que ha corrido este programa */
    Uint64 proximo;             /* sin audio: cuándo toca el siguiente cuadro (ns); 0 = ya */
    size_t nv_n;
} p;
static uint8_t nv_guardada[NV_MAX], nv_actual[NV_MAX];

static void aviso(const char *texto)
{
    fprintf(stderr, "%s\n", texto);
    if (!p.desatendido) SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, p.j->id, texto, p.ventana);
}

/* ---------- archivos ---------- */
static void ruta_de_datos(char *dst, size_t n, const char *ext)
{
    snprintf(dst, n, "%s/%s.%s", p.datos, p.set, ext);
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

static void estado_guardar(void)
{
    char ruta[600];
    size_t max = p.j->estado_tam(p.m);
    uint8_t *buf = malloc(max);
    size_t n = buf ? p.j->estado_guardar(p.m, buf, max) : 0;
    ruta_de_datos(ruta, sizeof ruta, "sav");
    if (!n) fprintf(stderr, "no se guardó el estado\n");
    else if (escribir_archivo(ruta, buf, n)) fprintf(stderr, "no se pudo crear %s\n", ruta);
    else printf("estado guardado en el cuadro %ld: %s\n", p.cuadro, ruta);
    free(buf);
}

static void estado_cargar(void)
{
    char ruta[600], err[600] = "";
    size_t n = 0;
    ruta_de_datos(ruta, sizeof ruta, "sav");
    uint8_t *buf = leer_archivo(ruta, &n);
    if (!buf) fprintf(stderr, "no se cargó: no se pudo abrir %s\n", ruta);
    else if (p.j->estado_cargar(p.m, buf, n, err, sizeof err)) fprintf(stderr, "no se cargó: %s: %s\n", ruta, err);
    else {
        if (p.audio) SDL_ClearAudioStream(p.audio);     /* sin sonido atrasado */
        printf("estado cargado en el cuadro %ld: %s\n", p.cuadro, ruta);
    }
    free(buf);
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

/* El mando i es el jugador i: cruceta o palanca izquierda; X o B, botón 1; A o Y, botón 2; Start y Back (moneda) */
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
}

static void leer_controles(uint8_t pulsada[AC_TOTAL])
{
    const bool *estado = SDL_GetKeyboardState(NULL);
    for (size_t i = 0; i < SDL_arraysize(teclas); i++)
        if (estado[teclas[i].tecla]) pulsada[teclas[i].accion] = 1;
    for (int i = 0; i < ARCADE_JUGADORES; i++)
        if (p.mando[i]) leer_mando(i, pulsada);
}

static void alternar_pantalla(void)
{
    bool completa = !(SDL_GetWindowFlags(p.ventana) & SDL_WINDOW_FULLSCREEN);
    SDL_SetWindowFullscreen(p.ventana, completa);
    if (completa) SDL_HideCursor(); else SDL_ShowCursor();
}

/* ---------- audio, ritmo e imagen ---------- */
static void sacar_audio(void)
{
    int16_t trozo[2 * TROZO];
    size_t n;
    while ((n = p.j->audio(p.m, trozo, TROZO)) > 0) {
        if (!p.audio) continue;                       /* sin tarjeta: se tira */
        if (p.silencio) memset(trozo, 0, n * 4);
        SDL_PutAudioStreamData(p.audio, trozo, (int)(n * 4));
    }
}

static void esperar(void)
{
    if (p.audio) {
        int cuadro_bytes = (int)(p.j->frecuencia_audio / p.j->cuadros_por_segundo) * 4;
        Uint64 desde = SDL_GetTicks();
        while (SDL_GetAudioStreamQueued(p.audio) > CUADROS_EN_COLA * cuadro_bytes) {
            SDL_Delay(1);
            if (SDL_GetTicks() - desde > 500) {
                fprintf(stderr, "el audio no avanza: sigo sin sonido\n");
                SDL_DestroyAudioStream(p.audio);
                p.audio = NULL;
                return;
            }
        }
        return;
    }
    Uint64 periodo = (Uint64)(1e9 / p.j->cuadros_por_segundo), ahora = SDL_GetTicksNS();
    if (!p.proximo || ahora > p.proximo + 5 * periodo) p.proximo = ahora;
    if (ahora < p.proximo) SDL_DelayPrecise(p.proximo - ahora);
    p.proximo += periodo;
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
    if (ruta_guion && arcade_guion_leer(&guion, ruta_guion, err, sizeof err)) { aviso(err); return 1; }

    p.m = p.j->abrir(roms, p.set, interprete, err, sizeof err);
    if (!p.m) { aviso(err); return 1; }

    if (datos) snprintf(p.datos, sizeof p.datos, "%s", datos);
    else {
        CREAR_CARPETA("arcade_datos");
        snprintf(p.datos, sizeof p.datos, "arcade_datos/%s", p.j->id);
    }
    CREAR_CARPETA(p.datos);
    encender();

    SDL_SetMainReady();
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) { aviso(SDL_GetError()); p.j->cerrar(p.m); return 1; }
    char titulo[160];
    snprintf(titulo, sizeof titulo, "%s (%s) - %s", p.j->id, p.set, p.j->recompilado(p.m) ? "recompilado" : "intérprete");
    int alto = p.j->alto * escala;
    SDL_WindowFlags marcas = SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY | (completa ? SDL_WINDOW_FULLSCREEN : 0);
    if (!SDL_CreateWindowAndRenderer(titulo, alto * 4 / 3, alto, marcas, &p.ventana, &p.render) ||
        !(p.textura = SDL_CreateTexture(p.render, SDL_PIXELFORMAT_XRGB8888, SDL_TEXTUREACCESS_STREAMING, p.j->ancho, p.j->alto))) {
        aviso(SDL_GetError());
        SDL_Quit();
        p.j->cerrar(p.m);
        return 1;
    }
    SDL_SetTextureScaleMode(p.textura, SDL_SCALEMODE_NEAREST);
    if (completa) SDL_HideCursor();
    if (!sin_sonido && SDL_InitSubSystem(SDL_INIT_AUDIO)) {
        SDL_AudioSpec spec = { SDL_AUDIO_S16, 2, p.j->frecuencia_audio };
        p.audio = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, NULL, NULL);
        if (p.audio) SDL_ResumeAudioStreamDevice(p.audio);
        else fprintf(stderr, "sin audio: %s\n", SDL_GetError());
    }
    int con_audio = p.audio != NULL;

    static uint8_t antes[AC_TOTAL];
    int salir = 0, pausa = 0;
    Uint64 inicio = SDL_GetTicksNS();
    while (!salir && (cuadros_max <= 0 || p.cuadro < cuadros_max)) {
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_EVENT_QUIT) salir = 1;
            else if (ev.type == SDL_EVENT_GAMEPAD_ADDED) mando_abrir(ev.gdevice.which);
            else if (ev.type == SDL_EVENT_GAMEPAD_REMOVED) mando_cerrar(ev.gdevice.which);
            else if (ev.type == SDL_EVENT_KEY_DOWN && !ev.key.repeat && ev.key.scancode == SDL_SCANCODE_RETURN &&
                     (ev.key.mod & SDL_KMOD_ALT)) alternar_pantalla();
        }
        if (salir) break;

        uint8_t pulsada[AC_TOTAL] = { 0 };
        if (ruta_guion) arcade_guion_aplicar(&guion, p.cuadro, pulsada);
        else leer_controles(pulsada);
        unsigned ordenes = arcade_ordenes(antes, pulsada);
        if (ordenes & AC_ORDEN(AC_SALIR)) break;
        if (ordenes & AC_ORDEN(AC_GUARDAR)) estado_guardar();
        if (ordenes & AC_ORDEN(AC_CARGAR)) estado_cargar();
        if (ordenes & AC_ORDEN(AC_REINICIAR)) p.j->reiniciar(p.m);
        if (ordenes & AC_ORDEN(AC_PAUSA)) pausa = !pausa;
        if (ordenes & AC_ORDEN(AC_SILENCIO)) p.silencio = !p.silencio;
        if (ordenes & AC_ORDEN(AC_PANTALLA)) alternar_pantalla();
        if (pausa) {
            dibujar();
            SDL_RenderPresent(p.render);
            SDL_Delay(10);
            p.proximo = 0;
            if (ruta_guion) p.cuadro++;       /* con guion el tiempo sigue: si no, la pausa no acabaría */
            continue;
        }

        if (!sin_ritmo) esperar();
        ArcadeEntradas entradas;
        arcade_entradas_de(pulsada, &entradas);
        p.j->cuadro(p.m, &entradas);
        sacar_audio();
        SDL_UpdateTexture(p.textura, NULL, p.j->imagen(p.m), p.j->ancho * 4);
        dibujar();
        SDL_RenderPresent(p.render);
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
    for (int i = 0; i < ARCADE_JUGADORES; i++)
        if (p.mando[i]) SDL_CloseGamepad(p.mando[i]);
    if (p.audio) SDL_DestroyAudioStream(p.audio);
    SDL_DestroyTexture(p.textura);
    SDL_DestroyRenderer(p.render);
    SDL_DestroyWindow(p.ventana);
    SDL_Quit();
    p.j->cerrar(p.m);
    return salida;
}
