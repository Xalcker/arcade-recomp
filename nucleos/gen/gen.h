/*
 * Lo que comparten los recompiladores del repo (nucleos/m68k_gen y nucleos/z80_gen): la línea de comandos y cómo se escriben los
 * archivos. Todo es static inline: cada recompilador es un solo programa que incluye esta cabecera una vez.
 *
 *   <programa> <carpeta del set padre> -o <carpeta de salida> [--set NOMBRE] [--trace ARCHIVO]... [--no-tables] [--no-spec] [-v]
 *   <programa> --imagen ARCHIVO -o <carpeta de salida> ...   (una imagen cruda del programa, sin ROM de ningún juego)
 *
 * Lo que se escribe es igual en los dos, y nucleos.cmake cuenta con ello: <prefijo>_gen.h, dispatch.c y GEN_ARCHIVOS archivos
 * code_NN.c (algunos pueden quedar casi vacíos).
 */
#ifndef GEN_H
#define GEN_H

#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <direct.h>
#define GEN_MKDIR(p) _mkdir(p)
#else
#include <sys/stat.h>
#define GEN_MKDIR(p) mkdir(p, 0755)
#endif

/* Archivos code_NN.c que se escriben: fijos, para que quien compila sepa sus nombres (nucleos/nucleos.cmake lee este número) */
#define GEN_ARCHIVOS 32

/* --- La línea de comandos --- */

typedef struct {
    const char *programa, *set_padre;       /* los pone el recompilador; lo demás sale de argv */
    const char *carpeta, *salida, *set, *imagen;
    const char *trazas[64];
    int n_trazas;
    int detalles;               /* -v */
    int sin_tablas;             /* --no-tables: sin las heurísticas de tablas de saltos */
    int sin_sueltos;            /* --no-spec: sin los punteros sueltos */
} GenOpciones;

static GenOpciones gen_op;

static inline void gen_morir(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    fprintf(stderr, "%s: ", gen_op.programa);
    vfprintf(stderr, fmt, ap);
    fprintf(stderr, "\n");
    va_end(ap);
    exit(1);
}

static inline void gen_uso(FILE *f)
{
    fprintf(f, "uso: %s <carpeta del set padre %s> -o <carpeta de salida> [--set NOMBRE] [--trace archivo]... [--no-tables] "
               "[--no-spec] [-v]\n"
               "     %s --imagen ARCHIVO -o <carpeta de salida> ...   (una imagen cruda del programa, sin ROM de ningún juego)\n",
            gen_op.programa, gen_op.set_padre, gen_op.programa);
}

/* Lee argv y lo deja en gen_op. -1 si hay que seguir; si no, el código con el que termina el programa */
static inline int gen_opciones(int argc, char **argv, const char *programa, const char *set_padre)
{
    GenOpciones *o = &gen_op;
    memset(o, 0, sizeof *o);
    o->programa = programa;
    o->set_padre = set_padre;
    for (int i = 1; i < argc; i++) {
        const char *a = argv[i];
        if (!strcmp(a, "-h") || !strcmp(a, "--help") || !strcmp(a, "--ayuda")) { gen_uso(stdout); return 0; }
        if (!strcmp(a, "-v")) { o->detalles = 1; continue; }
        if (!strcmp(a, "--no-tables")) { o->sin_tablas = 1; continue; }
        if (!strcmp(a, "--no-spec")) { o->sin_sueltos = 1; continue; }
        if (i + 1 < argc && !strcmp(a, "-o")) { o->salida = argv[++i]; continue; }
        if (i + 1 < argc && !strcmp(a, "--set")) { o->set = argv[++i]; continue; }
        if (i + 1 < argc && !strcmp(a, "--imagen")) { o->imagen = argv[++i]; continue; }
        if (i + 1 < argc && !strcmp(a, "--trace")) {
            if (o->n_trazas == (int)(sizeof o->trazas / sizeof *o->trazas)) gen_morir("demasiadas trazas");
            o->trazas[o->n_trazas++] = argv[++i];
            continue;
        }
        if (a[0] == '-') { fprintf(stderr, "opción desconocida: %s\n", a); gen_uso(stderr); return 2; }
        if (o->carpeta) { fprintf(stderr, "argumento de más: %s\n", a); return 2; }
        o->carpeta = a;
    }
    if ((!o->carpeta) == (!o->imagen) || !o->salida) { gen_uso(stderr); return 2; }
    if (!o->set) o->set = o->imagen ? "imagen" : set_padre;
    return -1;
}

/* La traza del intérprete: una línea «BB:DDDDDD» (hexadecimal) por instrucción de ROM que corrió. BB es la ventana de 512 KB de la
 * dirección, como en GENRecomp; aquí basta con la dirección. Llama a `ver` con cada una */
static inline void gen_leer_traza(const char *ruta, void (*ver)(uint32_t dir))
{
    FILE *f = fopen(ruta, "r");
    if (!f) gen_morir("no se pudo abrir la traza %s", ruta);
    char linea[128];
    while (fgets(linea, sizeof linea, f)) {
        unsigned long banco, dir;
        if (sscanf(linea, "%lx:%lx", &banco, &dir) == 2) ver((uint32_t)dir);
    }
    fclose(f);
}

/* --- Los archivos de salida --- */

/* Se escribe aparte (<nombre>.nuevo) y solo sustituye al que había si salió distinto: el que sale igual conserva su fecha y el
 * build no lo recompila. En binario, para que los bytes sean los mismos en todos los sistemas */
typedef struct {
    FILE *f;
    char ruta[1024], nuevo[1040];
} GenSalida;

static inline GenSalida gen_abrir(const char *nombre)
{
    GenSalida s;
    snprintf(s.ruta, sizeof s.ruta, "%s/%s", gen_op.salida, nombre);
    snprintf(s.nuevo, sizeof s.nuevo, "%s.nuevo", s.ruta);
    s.f = fopen(s.nuevo, "wb");
    if (!s.f) gen_morir("no se pudo crear %s", s.nuevo);
    return s;
}

static inline int gen_mismo_contenido(const char *a, const char *b)
{
    FILE *fa = fopen(a, "rb"), *fb = fopen(b, "rb");
    int igual = fa && fb;
    for (size_t na = 1; igual && na;) {
        char ba[4096], bb[4096];
        na = fread(ba, 1, sizeof ba, fa);
        size_t nb = fread(bb, 1, sizeof bb, fb);
        igual = na == nb && !memcmp(ba, bb, na) && !ferror(fa) && !ferror(fb);
    }
    if (fa) fclose(fa);
    if (fb) fclose(fb);
    return igual;
}

static inline void gen_cerrar(GenSalida *s)
{
    int mal = ferror(s->f);
    if (fclose(s->f) != 0 || mal) {
        remove(s->nuevo);
        gen_morir("no se pudo escribir %s", s->nuevo);
    }
    if (gen_mismo_contenido(s->nuevo, s->ruta)) {
        remove(s->nuevo);
        return;
    }
    remove(s->ruta);                    /* en Windows, rename no sustituye a un archivo que ya existe */
    if (rename(s->nuevo, s->ruta) != 0) gen_morir("no se pudo crear %s", s->ruta);
}

/* Crea la carpeta de salida, con las que falten antes */
static inline void gen_crear_carpeta(void)
{
    char tmp[1024];
    snprintf(tmp, sizeof tmp, "%s", gen_op.salida);
    for (char *p = tmp + 1; *p; p++)
        if (*p == '/' || *p == '\\') { char s = *p; *p = 0; GEN_MKDIR(tmp); *p = s; }
    GEN_MKDIR(tmp);
}

#endif
