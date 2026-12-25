#include <stdio.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

#include "comprobar.h"
#include "preparar.h"

/* Los programas con los que se compiló `arcade`, que son los que se sabe que funcionan; si ya no están ahí, los del PATH */
static const char *programa(const char *ruta, const char *nombre) { return ruta[0] && hay_archivo(ruta) ? ruta : nombre; }

static void carpeta_de(const CatSet *s, char *dst, size_t n) { snprintf(dst, n, "build/juegos/%s", s->set); }

void preparar_ejecutable(const CatJuego *j, const CatSet *s, char *dst, size_t n)
{
#ifdef _WIN32
    snprintf(dst, n, "build/juegos/%s/%s.exe", s->set, j->id);
#else
    snprintf(dst, n, "build/juegos/%s/%s", s->set, j->id);
#endif
}

/*
 * Detener CMake o Ninja. En macOS y Linux basta la señal: Ninja detiene lo que lanzó y borra lo que quedó a medias. En Windows no
 * hay señal, y detenerlo a la fuerza dejaría corriendo a clang y a los generadores; por eso van todos en un grupo que se cierra
 * entero, también si `arcade` se cae. Lo que quede a medias, Ninja lo rehace: no llegó a anotarlo.
 */
#ifdef _WIN32
static void agrupar(Preparacion *p)
{
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION limites = { 0 };
    DWORD pid = (DWORD)SDL_GetNumberProperty(SDL_GetProcessProperties(p->proceso), SDL_PROP_PROCESS_PID_NUMBER, 0);
    HANDLE proceso = OpenProcess(PROCESS_SET_QUOTA | PROCESS_TERMINATE, FALSE, pid);
    p->grupo = CreateJobObjectW(NULL, NULL);
    limites.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    if (p->grupo && proceso) {
        SetInformationJobObject(p->grupo, JobObjectExtendedLimitInformation, &limites, sizeof limites);
        AssignProcessToJobObject(p->grupo, proceso);
    }
    if (proceso) CloseHandle(proceso);
}

static void detener(Preparacion *p)
{
    SDL_KillProcess(p->proceso, true);          /* por si no se pudo agrupar */
    if (p->grupo) TerminateJobObject(p->grupo, 1);
}

static void desagrupar(Preparacion *p)
{
    if (p->grupo) CloseHandle(p->grupo);
    p->grupo = NULL;
}
#else
static void agrupar(Preparacion *p) { (void)p; }
static void detener(Preparacion *p) { SDL_KillProcess(p->proceso, false); }
static void desagrupar(Preparacion *p) { (void)p; }
#endif

static void olvidar(Preparacion *p)
{
    SDL_DestroyProcess(p->proceso);
    p->proceso = NULL;
    desagrupar(p);
}

/* Lo arranca con su salida y sus errores juntos, para leerlos aquí. 0 si va bien */
static int lanzar(Preparacion *p, const char *const *args)
{
    SDL_Environment *entorno = SDL_CreateEnvironment(true);
    SDL_PropertiesID props = SDL_CreateProperties();
    SDL_SetEnvironmentVariable(entorno, "CC", programa(ARCADE_CC, "clang"), true);
    SDL_SetEnvironmentVariable(entorno, "CXX", programa(ARCADE_CXX, "clang++"), true);
    SDL_SetEnvironmentVariable(entorno, "NINJA_STATUS", "[%f/%t] ", true);       /* de aquí sale el progreso */
    SDL_SetPointerProperty(props, SDL_PROP_PROCESS_CREATE_ARGS_POINTER, (void *)args);
    SDL_SetPointerProperty(props, SDL_PROP_PROCESS_CREATE_ENVIRONMENT_POINTER, entorno);
    SDL_SetNumberProperty(props, SDL_PROP_PROCESS_CREATE_STDIN_NUMBER, SDL_PROCESS_STDIO_NULL);
    SDL_SetNumberProperty(props, SDL_PROP_PROCESS_CREATE_STDOUT_NUMBER, SDL_PROCESS_STDIO_APP);
    SDL_SetBooleanProperty(props, SDL_PROP_PROCESS_CREATE_STDERR_TO_STDOUT_BOOLEAN, true);
    p->proceso = SDL_CreateProcessWithProperties(props);
    if (p->proceso) agrupar(p);
    SDL_DestroyProperties(props);
    SDL_DestroyEnvironment(entorno);
    p->media_n = 0;
    return !p->proceso;
}

int preparar_empezar(Preparacion *p, const CatJuego *j, const CatSet *s, const char *carpeta, char *err, size_t errn)
{
    char build[160], fuente[160], roms[RUTA_MAX + 32], set[96], ninja[RUTA_MAX + 32], sdl[RUTA_MAX + 32];
    memset(p, 0, sizeof *p);
    p->juego = j;
    p->set = s;
    carpeta_de(s, build, sizeof build);
    snprintf(fuente, sizeof fuente, "juegos/%s", j->id);
    snprintf(roms, sizeof roms, "-DARCADE_ROMS=%s", carpeta);
    snprintf(set, sizeof set, "-DARCADE_SET=%s", s->set);
    snprintf(ninja, sizeof ninja, "-DCMAKE_MAKE_PROGRAM=%s", ARCADE_NINJA);
    snprintf(sdl, sizeof sdl, "-DSDL3_DIR=%s", ARCADE_SDL3_DIR);
    snprintf(p->registro, sizeof p->registro, "%s/arcade.log", build);
    const char *args[16];
    int n = 0;
    args[n++] = programa(ARCADE_CMAKE, "cmake");
    args[n++] = "-S";
    args[n++] = fuente;
    args[n++] = "-B";
    args[n++] = build;
    args[n++] = "-G";
    args[n++] = "Ninja";
    args[n++] = "-DCMAKE_BUILD_TYPE=Release";
    args[n++] = roms;
    args[n++] = set;
    if (hay_archivo(ARCADE_NINJA)) args[n++] = ninja;
    if (hay_carpeta(ARCADE_SDL3_DIR)) args[n++] = sdl;
    args[n] = NULL;
    if (!SDL_CreateDirectory(build) || !(p->archivo = SDL_IOFromFile(p->registro, "wb"))) {
        snprintf(err, errn, "no se pudo escribir en %s: %s", build, SDL_GetError());
        return 1;
    }
    if (lanzar(p, args)) {
        snprintf(err, errn, "no se pudo correr CMake (%s): %s", args[0], SDL_GetError());
        preparar_cancelar(p);
        return 1;
    }
    return 0;
}

static void linea(Preparacion *p)
{
    char *l = p->media;
    int hechos, total;
    l[p->media_n] = 0;
    p->media_n = 0;
    while (*l == ' ') l++;
    if (!*l) return;
    snprintf(p->lineas[p->escritas++ % PREPARAR_LINEAS], PREPARAR_LARGO, "%s", l);
    /* Las primeras cuentas son de lo que Ninja revisa antes de compilar ([0/2] Re-checking globbed directories...) */
    if (p->paso && sscanf(l, "[%d/%d] ", &hechos, &total) == 2 && total > 0) { p->hechos = hechos; p->total = total; }
}

/* Lo que haya llegado: al registro entero y, por líneas, a las últimas. 1 si llegó algo */
static int leer(Preparacion *p)
{
    char trozo[4096];
    SDL_IOStream *salida = SDL_GetProcessOutput(p->proceso);
    size_t n = salida ? SDL_ReadIO(salida, trozo, sizeof trozo) : 0;
    if (n) SDL_WriteIO(p->archivo, trozo, n);
    for (size_t i = 0; i < n; i++) {
        if (trozo[i] == '\n') linea(p);
        else if (trozo[i] != '\r' && p->media_n + 1 < sizeof p->media) p->media[p->media_n++] = trozo[i];
    }
    return n > 0;
}

PrepararEstado preparar_seguir(Preparacion *p)
{
    int codigo = 0;
    while (leer(p)) {}
    if (!SDL_WaitProcess(p->proceso, false, &codigo)) return PREPARAR_SIGUE;
    while (leer(p)) {}                          /* lo que escribió entre la lectura y el final */
    linea(p);
    olvidar(p);
    if (!codigo && !p->paso) {
        char build[160];
        carpeta_de(p->set, build, sizeof build);
        const char *args[] = { programa(ARCADE_NINJA, "ninja"), "-C", build, p->juego->id, NULL };
        p->paso = 1;
        if (!lanzar(p, args)) return PREPARAR_SIGUE;
        snprintf(p->media, sizeof p->media, "no se pudo correr Ninja (%s): %s", args[0], SDL_GetError());
        p->media_n = strlen(p->media);
        linea(p);
        codigo = 1;
    }
    preparar_cancelar(p);
    return codigo ? PREPARAR_MAL : PREPARAR_LISTO;
}

void preparar_cancelar(Preparacion *p)
{
    if (p->proceso) {
        detener(p);
        SDL_WaitProcess(p->proceso, true, NULL);
        olvidar(p);
    }
    if (p->archivo) SDL_CloseIO(p->archivo);
    p->archivo = NULL;
}

const char *preparar_linea(const Preparacion *p, int i)
{
    int guardadas = p->escritas < PREPARAR_LINEAS ? p->escritas : PREPARAR_LINEAS;
    return i >= 0 && i < guardadas ? p->lineas[(p->escritas - guardadas + i) % PREPARAR_LINEAS] : NULL;
}
