/*
 * El programa que se abre: lista los juegos del repo, busca sus ROM, los recompila y los lanza (docs/ESTANDAR.md).
 *
 *   arcade                              la lista, en una ventana
 *   arcade SET [opciones del juego]     prepara ese set si hace falta y lo abre
 *   arcade --lista [TEXTO]              los juegos, o los sets que llevan ese texto en el nombre o en el título
 *   arcade --verificar [SET|JUEGO]...   comprueba las ROM, también su contenido; sin nada, todas
 *   arcade --preparar SET...            prepara sin abrir
 *
 *   --roms CARPETA[;CARPETA]...         dónde están las ROM; se recuerda
 *   --repo CARPETA                      la raíz de arcade-recomp, si no es la de donde salió este programa
 *   --escala N, --pantalla-completa     de la ventana de la lista
 *   -- OPCIONES                         las que se le dan a todo juego que se abra desde la lista
 *
 * Trabaja en la raíz del repo, así que los juegos guardan en arcade_datos/ como cuando se abren a mano, y comparten arcade.ini.
 *
 * Para probar sin tocar nada, como los juegos: --cuadros N sale tras N vueltas, --guion ARCHIVO sustituye al teclado y a los mandos
 * (frontal/src/logica.h) y --foto ARCHIVO.ppm guarda al salir lo que se ve. Mientras se prepara o se juega las vueltas no pasan:
 * el guion sigue contando aparte solo para poder cancelar.
 */
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <direct.h>
#include <locale.h>
__declspec(dllimport) int __stdcall SetConsoleOutputCP(unsigned int codigo);      /* de kernel32, sin incluir windows.h */
#else
#include <unistd.h>
#endif

#include "carpetas.h"
#include "catalogo.h"
#include "comprobar.h"
#include "config.h"
#include "controles.h"
#include "foto.h"
#include "lista.h"
#include "logica.h"
#include "preparar.h"

#define RUTA_CONFIG "arcade_datos/arcade.ini"
#define AL_JUEGO    64                  /* cuántas opciones se admiten para el juego */

static struct {
    Catalogo cat;
    Config cfg;
    char raiz[RUTA_MAX], roms[CONFIG_ROMS];
    const char *al_juego[AL_JUEGO];
    int n_al_juego;
} a;

/* ---------- carpetas y configuración ---------- */

/* La ruta completa, con «/» y sin la última. 0 si cabe */
static int completar(const char *ruta, char *dst, size_t n)
{
    int entera = ruta[0] == '/' || ruta[0] == '\\' || (ruta[0] && ruta[1] == ':');
    char *aqui = entera ? NULL : SDL_GetCurrentDirectory();       /* acaba en «/» o «\» */
    int largo = snprintf(dst, n, "%s%s", aqui ? aqui : "", strcmp(ruta, ".") ? ruta : "");
    SDL_free(aqui);
    if (largo < 0 || (size_t)largo >= n) return 1;
#ifdef _WIN32
    for (char *c = dst; *c; c++) if (*c == '\\') *c = '/';
#endif
    while (largo > 1 && dst[largo - 1] == '/' && dst[largo - 2] != ':') dst[--largo] = 0;
    return 0;
}

static int ir_a(const char *carpeta)
{
#ifdef _WIN32
    wchar_t *w = (wchar_t *)SDL_iconv_string("UTF-16LE", "UTF-8", carpeta, strlen(carpeta) + 1);
    int mal = !w || _wchdir(w) != 0;
    SDL_free(w);
    return mal;
#else
    return chdir(carpeta) != 0;
#endif
}

/* La raíz del repo: la que contiene a este programa o, si se compiló en otra parte, la de sus fuentes. 0 si se encuentra */
static int buscar_repo(void)
{
    char ruta[RUTA_MAX + 32];
    const char *base = SDL_GetBasePath();
    for (char *corte = base && !completar(base, a.raiz, sizeof a.raiz) ? a.raiz + strlen(a.raiz) : NULL; corte; corte = strrchr(a.raiz, '/')) {
        *corte = 0;
        snprintf(ruta, sizeof ruta, "%s/frontal/frontal.cmake", a.raiz);
        if (hay_archivo(ruta)) return 0;
    }
    snprintf(ruta, sizeof ruta, "%s/juegos", ARCADE_REPO);
    return completar(ARCADE_REPO, a.raiz, sizeof a.raiz) || !hay_carpeta(ruta);
}

static SDL_EnumerationResult SDLCALL un_juego(void *nada, const char *carpeta, const char *nombre)
{
    char ruta[RUTA_MAX], err[200];
    (void)nada;
    snprintf(ruta, sizeof ruta, "%s%s/juego.json", carpeta, nombre);
    char *texto = hay_archivo(ruta) ? SDL_LoadFile(ruta, NULL) : NULL;
    if (texto && catalogo_agregar(&a.cat, nombre, texto, err, sizeof err)) fprintf(stderr, "no se pudo leer %s: %s\n", ruta, err);
    SDL_free(texto);
    return SDL_ENUM_CONTINUE;
}

/* La configuración es de todos los juegos: se lee antes de cambiarla, por si uno escribió en ella desde la última vez */
static void leer_config(void)
{
    config_fabrica(&a.cfg);
    config_leer(&a.cfg, RUTA_CONFIG);
}

static void guardar_config(void)
{
    if (!SDL_CreateDirectory("arcade_datos") || config_guardar(&a.cfg, RUTA_CONFIG)) fprintf(stderr, "no se pudo guardar %s\n", RUTA_CONFIG);
}

static void guardar_roms(void)
{
    leer_config();
    snprintf(a.cfg.roms, sizeof a.cfg.roms, "%s", a.roms);
    guardar_config();
}

/* Las de --roms: tienen que existir. 0 si valen todas */
static int poner_roms(const char *pedidas)
{
    char una[RUTA_MAX], entera[RUTA_MAX];
    a.roms[0] = 0;
    for (int i = 0; !carpetas_dame(pedidas, i, una, sizeof una); i++)
        if (completar(una, entera, sizeof entera) || !hay_carpeta(entera) || carpetas_agregar(a.roms, sizeof a.roms, entera)) {
            fprintf(stderr, "no existe la carpeta de ROM %s\n", una);
            return 1;
        }
    if (a.roms[0]) return 0;
    fprintf(stderr, "--roms necesita una carpeta\n");
    return 1;
}

/* ---------- un set ---------- */

static SetEstado estado_de(const CatJuego *j, const CatSet *s, int a_fondo, Comprobacion *c)
{
    char exe[200];
    if (comprobar_set(j, s, a.roms, a_fondo, c)) return c->faltan == c->total ? SET_SIN_ROM : SET_INCOMPLETO;
    preparar_ejecutable(j, s, exe, sizeof exe);
    return hay_archivo(exe) ? SET_LISTO : SET_COMPLETO;
}

/* El juego, con la carpeta de sus ROM y las opciones que se pidieron. NULL si no arranca */
static SDL_Process *lanzar(const CatJuego *j, const CatSet *s, const char *carpeta)
{
    char exe[RUTA_MAX + 200], relativo[200];
    const char *args[AL_JUEGO + 5] = { exe, carpeta, "--set", s->set };
    preparar_ejecutable(j, s, relativo, sizeof relativo);
    snprintf(exe, sizeof exe, "%s/%s", a.raiz, relativo);
    for (int i = 0; i < a.n_al_juego; i++) args[4 + i] = a.al_juego[i];
    return SDL_CreateProcess(args, false);
}

/* ---------- sin ventana ---------- */

/* Dice cómo va cada décima parte. 0 si queda listo, con la carpeta de sus ROM */
static int preparar(const CatJuego *j, const CatSet *s, char *carpeta, size_t n)
{
    static Preparacion p;
    Comprobacion c;
    char err[600];
    PrepararEstado como;
    int decima = -1;
    if (comprobar_set(j, s, a.roms, 1, &c)) { fprintf(stderr, "%s: %s\n", s->set, c.motivo); return 1; }
    if (preparar_empezar(&p, j, s, c.carpeta, err, sizeof err)) { fprintf(stderr, "%s: %s\n", s->set, err); return 1; }
    printf("%s: preparando...\n", s->set);
    while ((como = preparar_seguir(&p)) == PREPARAR_SIGUE) {
        if (p.total > 1 && 10 * p.hechos / p.total != decima) {
            decima = 10 * p.hechos / p.total;
            printf("%s: %d de %d\n", s->set, p.hechos, p.total);
        }
        fflush(stdout);
        SDL_Delay(20);
    }
    if (como == PREPARAR_MAL) {
        fprintf(stderr, "%s: no se pudo preparar. Lo último que se escribió (todo está en %s):\n", s->set, p.registro);
        for (int i = 0; preparar_linea(&p, i); i++) fprintf(stderr, "  %s\n", preparar_linea(&p, i));
        return 1;
    }
    printf("%s: listo\n", s->set);
    fflush(stdout);
    snprintf(carpeta, n, "%s", c.carpeta);
    return 0;
}

/* 0 si existe; si no, lo dice */
static int buscar_set(const char *nombre, const CatJuego **j, const CatSet **s)
{
    int jj, i;
    if (catalogo_buscar(&a.cat, nombre, &jj, &i)) {
        fprintf(stderr, "no hay ningún set llamado %s (arcade --lista los dice)\n", nombre);
        return 1;
    }
    *j = &a.cat.juego[jj];
    *s = &(*j)->sets[i];
    return 0;
}

static int abrir(const char *nombre)
{
    const CatJuego *j;
    const CatSet *s;
    char carpeta[RUTA_MAX];
    int codigo = 1;
    if (buscar_set(nombre, &j, &s) || preparar(j, s, carpeta, sizeof carpeta)) return 1;
    SDL_Process *juego = lanzar(j, s, carpeta);
    if (!juego) { fprintf(stderr, "%s: no se pudo abrir: %s\n", nombre, SDL_GetError()); return 1; }
    SDL_WaitProcess(juego, true, &codigo);
    SDL_DestroyProcess(juego);
    return codigo;
}

static const char *const estados[] = { "?", "sin ROM", "incompleto", "por preparar", "listo" };

static int listar(const char *texto)
{
    int hay = 0;
    for (int k = 0; k < a.cat.n; k++) {
        const CatJuego *j = &a.cat.juego[k];
        int mejor = 0, con_rom = 0, entero = texto && !strcmp(texto, j->id);
        for (int i = 0; i < j->n; i++) {
            Comprobacion c;
            if (texto && !entero && !catalogo_coincide(&j->sets[i], texto)) continue;
            int e = estado_de(j, &j->sets[i], 0, &c);
            if (e > mejor) mejor = e;
            con_rom += e >= SET_COMPLETO;
            hay++;
            if (texto) printf("%-12s %-12s  %s\n", j->sets[i].set, estados[e], j->sets[i].titulo);
        }
        if (texto) continue;
        char titulo[160];
        catalogo_titulo_corto(&j->sets[0], titulo, sizeof titulo);
        printf("%-12s %-12s  %s (%d de %d versiones con sus ROM)\n", j->id, estados[mejor], titulo, con_rom, j->n);
    }
    if (!hay) fprintf(stderr, "no hay ningún set con «%s»\n", texto ? texto : "");
    return !hay;
}

/* Sin nombres, todos; el nombre de un juego vale por todos sus sets solo si no es también el de uno: el padre se llama igual */
static int verificar(const char *const *nombres, int n)
{
    int bien = 0, total = 0;
    for (int k = 0; k < n; k++) {
        const CatJuego *j;
        const CatSet *s;
        if (buscar_set(nombres[k], &j, &s)) return 1;
    }
    for (int k = 0; k < a.cat.n; k++)
        for (int i = 0; i < a.cat.juego[k].n; i++) {
            const CatJuego *j = &a.cat.juego[k];
            const CatSet *s = &j->sets[i];
            Comprobacion c;
            int pedido = !n;
            for (int m = 0; m < n; m++) pedido |= !strcmp(nombres[m], s->set);
            if (!pedido) continue;
            total++;
            if (!comprobar_set(j, s, a.roms, 1, &c)) { bien++; printf("%s: completo (%s)\n", s->set, c.carpeta); }
            else printf("%s: %s\n", s->set, c.motivo);
        }
    printf("%d de %d sets completos\n", bien, total);
    return bien != total;
}

/* ---------- ventana ---------- */

static struct {
    SDL_Window *ventana;
    SDL_Renderer *render;
    SDL_Texture *capa;
    Lista lista;
    enum { QUIETO, PREPARANDO, JUGANDO } estado;
    Preparacion prep;
    SDL_Process *proceso;           /* el juego que está abierto */
    int j, i;                       /* el set que se prepara o se juega */
    char carpeta[RUTA_MAX];         /* y la de sus ROM */
    int mirar_j, mirar_i;           /* hasta dónde se han buscado las ROM */
    int visto_j, visto_i, visto_estado;     /* el set del que se sabe qué le falta, y cómo estaba */
    Uint32 evento_carpeta;          /* una carpeta elegida; data1: la ruta, para SDL_free */
    int soltar;                     /* lo que siga pulsado de antes no cuenta */
} v;
static uint32_t pixeles[LISTA_ANCHO * LISTA_ALTO];

static void dibujar(void)
{
    int w = 0, h = 0, x, y, dw, dh;
    SDL_GetCurrentRenderOutputSize(v.render, &w, &h);
    arcade_encajar(w, h, &x, &y, &dw, &dh);
    SDL_FRect destino = { (float)x, (float)y, (float)dw, (float)dh };
    lista_dibujar(&v.lista, pixeles);
    SDL_UpdateTexture(v.capa, NULL, pixeles, LISTA_ANCHO * 4);
    SDL_SetRenderDrawColor(v.render, 0, 0, 0, 255);
    SDL_RenderClear(v.render);
    SDL_RenderTexture(v.render, v.capa, NULL, &destino);
}

static void pantalla(int completa)
{
    SDL_SetWindowFullscreen(v.ventana, completa);
    if (completa) SDL_HideCursor(); else SDL_ShowCursor();
}

static void alternar_pantalla(void)
{
    leer_config();
    a.cfg.completa = !(SDL_GetWindowFlags(v.ventana) & SDL_WINDOW_FULLSCREEN);
    pantalla(a.cfg.completa);
    guardar_config();
}

static void aviso(int malo, const char *formato, ...)
{
    char texto[700];
    va_list lo_demas;
    va_start(lo_demas, formato);
    vsnprintf(texto, sizeof texto, formato, lo_demas);
    va_end(lo_demas);
    lista_mensaje(&v.lista, malo, texto);
    if (malo) fprintf(stderr, "%s\n", texto);
}

/* Busca las ROM de los sets que faltan por mirar, un rato cada vuelta para no parar la ventana; con `todos`, hasta acabar */
static void mirar(int todos)
{
    Uint64 desde = SDL_GetTicks();
    while (v.mirar_j < a.cat.n && (todos || SDL_GetTicks() - desde < 8)) {
        const CatJuego *j = &a.cat.juego[v.mirar_j];
        Comprobacion c;
        v.lista.estado[v.mirar_j][v.mirar_i] = (uint8_t)estado_de(j, &j->sets[v.mirar_i], 0, &c);
        if (++v.mirar_i == j->n) { v.mirar_i = 0; v.mirar_j++; }
    }
}

static void volver_a_mirar(void)
{
    v.mirar_j = v.mirar_i = 0;
    v.visto_estado = -1;
}

/* Lo que le falta al set en el que se está, si es otro que la vuelta anterior o acaba de saberse */
static void que_falta(void)
{
    int j = lista_juego(&v.lista), i = lista_version(&v.lista), estado = j < 0 ? SET_SIN_MIRAR : v.lista.estado[j][i];
    Comprobacion c = { 0 };
    if (j == v.visto_j && i == v.visto_i && estado == v.visto_estado) return;
    v.visto_j = j;
    v.visto_i = i;
    v.visto_estado = estado;
    if (estado == SET_SIN_ROM || estado == SET_INCOMPLETO) comprobar_set(&a.cat.juego[j], &a.cat.juego[j].sets[i], a.roms, 0, &c);
    snprintf(v.lista.falta, sizeof v.lista.falta, "%s", c.motivo);
}

static void empezar(int jj, int i)
{
    const CatJuego *j = &a.cat.juego[jj];
    Comprobacion c;
    char err[600];
    int estado = estado_de(j, &j->sets[i], 1, &c);
    v.lista.estado[jj][i] = (uint8_t)estado;
    if (estado < SET_COMPLETO) { aviso(1, "%s", c.motivo); return; }
    if (preparar_empezar(&v.prep, j, &j->sets[i], c.carpeta, err, sizeof err)) { aviso(1, "%s", err); return; }
    v.j = jj;
    v.i = i;
    snprintf(v.carpeta, sizeof v.carpeta, "%s", c.carpeta);
    lista_ocupar(&v.lista, j->sets[i].titulo);
    v.estado = PREPARANDO;
}

/* Mientras se juega, esta ventana no se ve y los mandos son del juego */
static void jugar(void)
{
    const CatJuego *j = &a.cat.juego[v.j];
    lista_volver(&v.lista);
    v.estado = QUIETO;
    v.proceso = lanzar(j, &j->sets[v.i], v.carpeta);
    if (!v.proceso) { aviso(1, "No se pudo abrir: %s", SDL_GetError()); return; }
    controles_cerrar();
    SDL_QuitSubSystem(SDL_INIT_GAMEPAD);
    SDL_HideWindow(v.ventana);
    v.estado = JUGANDO;
}

static void al_cerrarse_el_juego(int codigo)
{
    SDL_DestroyProcess(v.proceso);
    v.proceso = NULL;
    v.estado = QUIETO;
    v.soltar = 1;
    leer_config();                  /* pudo cambiar la pantalla completa en su menú */
    SDL_ShowWindow(v.ventana);
    pantalla(a.cfg.completa);
    SDL_RaiseWindow(v.ventana);
    SDL_InitSubSystem(SDL_INIT_GAMEPAD);
    if (codigo) aviso(1, "El juego se cerró con un error (código %d)", codigo);
}

/* Las rutas de los errores, desde la raíz del repo: si no, no dejan sitio para lo que dicen */
static void sin_la_raiz(const char *linea, char *dst, size_t n)
{
    size_t raiz = strlen(a.raiz), usado = 0;
    while (*linea && usado + 1 < n) {
        if (!strncmp(linea, a.raiz, raiz) && linea[raiz] == '/') linea += raiz + 1;
        else dst[usado++] = *linea++;
    }
    dst[usado] = 0;
}

static void seguir_preparando(int cancelar)
{
    PrepararEstado como = cancelar ? PREPARAR_MAL : preparar_seguir(&v.prep);
    v.lista.hechos = v.prep.hechos;
    v.lista.total = v.prep.total > 1 ? v.prep.total : 0;
    if (como == PREPARAR_SIGUE) return;
    if (como == PREPARAR_LISTO) {
        v.lista.estado[v.j][v.i] = SET_LISTO;
        jugar();
        return;
    }
    v.estado = QUIETO;
    if (cancelar) {
        preparar_cancelar(&v.prep);
        lista_volver(&v.lista);
        aviso(0, "%s", "Cancelado. La próxima vez sigue desde donde iba.");
        return;
    }
    const char *linea;
    v.lista.pagina = LISTA_FALLO;
    for (v.lista.n_detalle = 0; v.lista.n_detalle < LISTA_DETALLE && (linea = preparar_linea(&v.prep, v.lista.n_detalle)); v.lista.n_detalle++)
        sin_la_raiz(linea, v.lista.detalle[v.lista.n_detalle], sizeof v.lista.detalle[0]);
    aviso(1, "No se pudo preparar. Esto es lo último que se escribió; todo está en %s", v.prep.registro);
}

/* La llama el sistema, que puede ser desde otro hilo */
static void SDLCALL carpeta_elegida(void *nada, const char *const *elegidas, int filtro)
{
    SDL_Event ev = { 0 };
    (void)nada;
    (void)filtro;
    if (!elegidas || !elegidas[0]) return;
    ev.type = v.evento_carpeta;
    ev.user.data1 = SDL_strdup(elegidas[0]);
    if (!SDL_PushEvent(&ev)) SDL_free(ev.user.data1);
}

static void agregar_carpeta(char *elegida)
{
    char ruta[RUTA_MAX];
    if (completar(elegida, ruta, sizeof ruta) || carpetas_agregar(a.roms, sizeof a.roms, ruta))
        aviso(1, "No se puede usar la carpeta %s", elegida);
    else {
        guardar_roms();
        volver_a_mirar();
        aviso(0, "Agregada: %s", ruta);
    }
    SDL_free(elegida);
}

/* 1 si hay que salir */
static int hacer(ListaOrden orden)
{
    switch (orden) {
    case LISTA_ABRIR: empezar(lista_juego(&v.lista), lista_version(&v.lista)); break;
    case LISTA_AGREGAR: SDL_ShowOpenFolderDialog(carpeta_elegida, NULL, v.ventana, NULL, false); break;
    case LISTA_QUITAR:
        carpetas_quitar(a.roms, v.lista.sel[LISTA_CARPETAS]);
        guardar_roms();
        volver_a_mirar();
        aviso(0, "%s", "Quitada de la lista. Sus archivos siguen donde estaban.");
        break;
    case LISTA_SALIR: return 1;
    default: break;
    }
    return 0;
}

static int abrir_ventana(int escala, int completa)
{
    SDL_WindowFlags marcas = SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY | (completa ? SDL_WINDOW_FULLSCREEN : 0);
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD) ||
        !SDL_CreateWindowAndRenderer("arcade", LISTA_ANCHO * escala, LISTA_ALTO * escala, marcas, &v.ventana, &v.render) ||
        !(v.capa = SDL_CreateTexture(v.render, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, LISTA_ANCHO, LISTA_ALTO))) {
        fprintf(stderr, "no se pudo abrir la ventana: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }
    SDL_SetTextureScaleMode(v.capa, SDL_SCALEMODE_NEAREST);
    if (completa) SDL_HideCursor();
    v.evento_carpeta = SDL_RegisterEvents(1);
    return 0;
}

static int ventana(const char *ruta_guion, long cuadros_max, const char *ruta_foto, int escala, int completa)
{
    static ArcadeGuion guion;
    static uint8_t antes[AC_TOTAL];
    ArcadeRepeticion repeticion = { { 0 }, { 0 } };
    char err[600];
    long vuelta = 0, ocupada = 0;
    int salir = 0, salida = 0, codigo;
    if (ruta_guion && arcade_guion_leer(&guion, ruta_guion, err, sizeof err)) { fprintf(stderr, "%s\n", err); return 1; }
    if (lista_nueva(&v.lista, &a.cat, a.roms)) { fprintf(stderr, "sin memoria\n"); return 1; }
    if (abrir_ventana(escala, completa || a.cfg.completa)) return 1;
    v.visto_estado = -1;
    while (!salir && (cuadros_max <= 0 || vuelta < cuadros_max)) {
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_EVENT_QUIT) salir = 1;
            else if (ev.type == SDL_EVENT_GAMEPAD_ADDED) controles_mando_abrir(ev.gdevice.which);
            else if (ev.type == SDL_EVENT_GAMEPAD_REMOVED) controles_mando_cerrar(ev.gdevice.which);
            else if (ev.type == v.evento_carpeta) agregar_carpeta(ev.user.data1);
            else if (ev.type == SDL_EVENT_KEY_DOWN && !ev.key.repeat && ev.key.scancode == SDL_SCANCODE_RETURN && (ev.key.mod & SDL_KMOD_ALT))
                alternar_pantalla();
        }
        if (v.estado == JUGANDO) {
            salir = 0;
            if (SDL_WaitProcess(v.proceso, false, &codigo)) al_cerrarse_el_juego(codigo);
            else SDL_Delay(20);
            continue;
        }

        uint8_t pulsada[AC_TOTAL] = { 0 };
        if (ruta_guion) controles_guion(&guion, vuelta + ocupada, &a.cfg, pulsada);
        else controles_leer(&a.cfg, 1, pulsada);
        double ahora = ruta_guion ? (double)(vuelta + ocupada) / 60.0 : (double)SDL_GetTicks() / 1000.0;
        if (v.soltar) { arcade_menu_reiniciar(&repeticion, pulsada, ahora); v.soltar = 0; }
        unsigned ordenes = arcade_ordenes(antes, pulsada), teclas = arcade_menu_teclas(&repeticion, pulsada, ahora);
        if (ordenes & AC_ORDEN(AC_PANTALLA)) alternar_pantalla();
        if (v.estado == PREPARANDO) {
            seguir_preparando(lista_entrada(&v.lista, teclas) == LISTA_CANCELAR);
            ocupada++;
        } else {
            ocupada = 0;
            mirar(ruta_guion != NULL);
            if (ordenes & AC_ORDEN(AC_SALIR)) break;
            if (hacer(lista_entrada(&v.lista, teclas))) break;
            que_falta();
            vuelta++;
        }
        if (v.estado == JUGANDO) continue;
        dibujar();
        SDL_RenderPresent(v.render);
        SDL_Delay(10);
    }
    if (v.estado == PREPARANDO) preparar_cancelar(&v.prep);
    if (ruta_foto) dibujar();
    if (ruta_foto && foto_guardar(v.render, ruta_foto)) { fprintf(stderr, "no se pudo guardar %s\n", ruta_foto); salida = 1; }
    controles_cerrar();
    lista_libre(&v.lista);
    SDL_DestroyTexture(v.capa);
    SDL_DestroyRenderer(v.render);
    SDL_DestroyWindow(v.ventana);
    SDL_Quit();
    return salida;
}

/* ---------- programa ---------- */

static int uso(void)
{
    fprintf(stderr,
            "uso: arcade [opciones] [-- opciones de los juegos]     la lista de juegos\n"
            "     arcade [opciones] SET [opciones del juego]       lo prepara y lo abre\n"
            "     arcade [opciones] --lista [TEXTO]                los juegos, o los sets con ese texto\n"
            "     arcade [opciones] --verificar [SET]...           comprueba las ROM\n"
            "     arcade [opciones] --preparar SET...              prepara sin abrir\n"
            "opciones: --roms CARPETA[;CARPETA]...  --repo CARPETA  --escala N  --pantalla-completa\n"
            "          --guion ARCHIVO  --cuadros N  --foto ARCHIVO.ppm\n");
    return 2;
}

int main(int argc, char **argv)
{
    enum { VENTANA, ABRIR, LISTAR, VERIFICAR, PREPARAR } modo = VENTANA;
    const char *roms = NULL, *repo = NULL, *ruta_foto = NULL;
    char guion[RUTA_MAX] = "", foto[RUTA_MAX] = "";
    int escala = 2, completa = 0, n = 0, salida = 0, cabe = 1;
    long cuadros = 0;
    const char **nombres = calloc((size_t)argc + 1, sizeof *nombres);
#ifdef _WIN32
    SetConsoleOutputCP(65001);          /* lo que se escribe está en UTF-8 */
    setlocale(LC_CTYPE, ".UTF8");       /* y también las rutas que recibe fopen */
#endif
    if (!nombres) return 1;
    for (int i = 1; i < argc; i++) {
        int con_valor = i + 1 < argc, resto = 0;
        if (con_valor && !strcmp(argv[i], "--roms")) roms = argv[++i];
        else if (con_valor && !strcmp(argv[i], "--repo")) repo = argv[++i];
        else if (con_valor && !strcmp(argv[i], "--escala")) escala = atoi(argv[++i]);
        else if (con_valor && !strcmp(argv[i], "--cuadros")) cuadros = strtol(argv[++i], NULL, 10);
        else if (con_valor && !strcmp(argv[i], "--guion")) cabe = cabe && !completar(argv[++i], guion, sizeof guion);
        else if (con_valor && !strcmp(argv[i], "--foto")) cabe = cabe && !completar(argv[++i], foto, sizeof foto);
        else if (!strcmp(argv[i], "--pantalla-completa")) completa = 1;
        else if (modo == VENTANA && !strcmp(argv[i], "--lista")) modo = LISTAR;
        else if (modo == VENTANA && !strcmp(argv[i], "--verificar")) modo = VERIFICAR;
        else if (modo == VENTANA && !strcmp(argv[i], "--preparar")) modo = PREPARAR;
        else if (modo == VENTANA && !strcmp(argv[i], "--")) resto = 1;
        else if (argv[i][0] == '-') { fprintf(stderr, "opción no válida: %s\n", argv[i]); free(nombres); return uso(); }
        else {
            nombres[n++] = argv[i];
            if (modo == VENTANA) { modo = ABRIR; resto = 1; }
        }
        if (!resto) continue;
        while (++i < argc) {
            if (a.n_al_juego == AL_JUEGO) { fprintf(stderr, "demasiadas opciones para el juego\n"); free(nombres); return 2; }
            a.al_juego[a.n_al_juego++] = argv[i];
        }
    }
    if (!cabe || (modo == LISTAR && n > 1) || (modo == PREPARAR && !n)) { free(nombres); return uso(); }
    if (escala < 1 || escala > 8) escala = 2;
    if (foto[0]) ruta_foto = foto;

    int perdido = repo ? completar(repo, a.raiz, sizeof a.raiz) : buscar_repo();
    if (!perdido && roms && poner_roms(roms)) { free(nombres); return 2; }     /* antes de cambiar de carpeta: pueden ser relativas */
    if (!perdido) perdido = ir_a(a.raiz);
    if (!perdido) SDL_EnumerateDirectory("juegos", un_juego, NULL);
    if (!a.cat.n) {
        fprintf(stderr, "no hay juegos en %s/juegos: --repo dice dónde está arcade-recomp\n", a.raiz);
        free(nombres);
        return 1;
    }
    catalogo_ordenar(&a.cat);
    leer_config();
    if (roms) guardar_roms();
    else if (a.cfg.roms[0]) snprintf(a.roms, sizeof a.roms, "%s", a.cfg.roms);
    else snprintf(a.roms, sizeof a.roms, "%s/roms", a.raiz);

    if (modo == VENTANA) salida = ventana(guion[0] ? guion : NULL, cuadros, ruta_foto, escala, completa);
    else if (modo == ABRIR) salida = abrir(nombres[0]);
    else if (modo == LISTAR) salida = listar(n ? nombres[0] : NULL);
    else if (modo == VERIFICAR) salida = verificar(nombres, n);
    for (int i = 0; modo == PREPARAR && i < n; i++) {
        const CatJuego *j;
        const CatSet *s;
        char carpeta[RUTA_MAX];
        if (buscar_set(nombres[i], &j, &s) || preparar(j, s, carpeta, sizeof carpeta)) salida = 1;
    }
    catalogo_libre(&a.cat);
    free(nombres);
    return salida;
}
