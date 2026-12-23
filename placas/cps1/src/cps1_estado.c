/*
 * El bloque que se guarda: primero el Cps1Sonido, después la RAM extra y al final Cps1 en tres tramos (todo menos las ROM).
 * De los anillos de audio solo va lo que todavía se va a leer; lo demás va a cero y casi no ocupa.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cps1_estado.h"
#include "cps1_sonido.h"
#include "crc32.h"
#include "estado.h"

#define MAGIA     0x53315043u   /* «CP1S» */
#define VERSION   1u
#define EXT_TAM   (CPS1_EXT_TAM + CPS1_EXT2_TAM)
#define PASADO    64u           /* muestras de cada chip anteriores a la mezcla que el remuestreador todavía mira */

/* Los tramos de Cps1 que van al estado: las ROM (rom, zrom y oki) quedan fuera */
static const struct { size_t ini, fin; } TRAMOS[] = {
    { 0, offsetof(Cps1, rom) },
    { offsetof(Cps1, ram), offsetof(Cps1, zrom) },
    { offsetof(Cps1, gfx), sizeof(Cps1) },
};
#define N_TRAMOS (sizeof TRAMOS / sizeof TRAMOS[0])

u32 cps1_estado_programa(const Cps1 *g) { return crc32_calcular(g->rom, sizeof g->rom); }

static size_t tam_antes_de_cps1(const Cps1 *g) { return (g->son ? sizeof(Cps1Sonido) : 0u) + (g->ext ? EXT_TAM : 0u); }

static size_t tam_bloque(const Cps1 *g)
{
    size_t n = tam_antes_de_cps1(g);
    for (size_t i = 0; i < N_TRAMOS; i++) n += TRAMOS[i].fin - TRAMOS[i].ini;
    return n;
}

/* Los punteros de Cps1 son de quien usa la placa: en el bloque van a cero y al cargar se conservan los que había */
typedef struct {
    void *jb;
    u32 *trace;
    u8 *gfx, *ext;
    const struct Cps1Placa *placa;
    const struct Cps1VideoCfg *video;
    struct Cps1Sonido *son;
    void (*al_atender)(struct Cps1 *g, int nivel);
    void (*al_cruzar_cuadro)(struct Cps1 *g);
} Punteros;

static void punteros_de(const Cps1 *g, Punteros *p)
{
    p->jb = g->jb;
    p->trace = g->trace;
    p->gfx = g->gfx;
    p->ext = g->ext;
    p->placa = g->placa;
    p->video = g->video;
    p->son = g->son;
    p->al_atender = g->al_atender;
    p->al_cruzar_cuadro = g->al_cruzar_cuadro;
}

static void punteros_a(Cps1 *g, const Punteros *p)
{
    g->jb = p->jb;
    g->trace = p->trace;
    g->gfx = p->gfx;
    g->ext = p->ext;
    g->placa = p->placa;
    g->video = p->video;
    g->son = p->son;
    g->al_atender = p->al_atender;
    g->al_cruzar_cuadro = p->al_cruzar_cuadro;
}

/* Deja en el anillo solo las muestras de [desde, hasta) */
static void recortar(void *anillo, size_t elem, u32 n, u64 desde, u64 hasta, void *copia)
{
    u8 *a = anillo, *c = copia;
    if (hasta > n && desde < hasta - n) desde = hasta - n;
    memset(c, 0, n * elem);
    for (u64 i = desde; i < hasta; i++) memcpy(c + (size_t)(i % n) * elem, a + (size_t)(i % n) * elem, elem);
    memcpy(a, c, n * elem);
}

static int recortar_audio(Cps1Sonido *s)
{
    void *copia = malloc(CPS1_AUD_ANILLO * sizeof s->salida[0] > sizeof s->ym_i
                             ? CPS1_AUD_ANILLO * sizeof s->salida[0] : sizeof s->ym_i);
    if (!copia) return 1;
    u64 ym = s->rs_ym.ft ? s->aud_n * s->rs_ym.fs / s->rs_ym.ft : 0;
    u64 oki = s->rs_oki.ft ? s->aud_n * s->rs_oki.fs / s->rs_oki.ft : 0;
    ym = ym > PASADO ? ym - PASADO : 0;
    oki = oki > PASADO ? oki - PASADO : 0;
    recortar(s->ym_i, sizeof s->ym_i[0], CPS1_FLUJO_ANILLO, ym, s->ym_n, copia);
    recortar(s->ym_d, sizeof s->ym_d[0], CPS1_FLUJO_ANILLO, ym, s->ym_n, copia);
    recortar(s->oki_f, sizeof s->oki_f[0], CPS1_FLUJO_ANILLO, oki, s->oki_n, copia);
    recortar(s->salida, sizeof s->salida[0], CPS1_AUD_ANILLO, s->aud_leidas, s->aud_n, copia);
    free(copia);
    return 0;
}

size_t cps1_estado_tam(const Cps1 *g) { return estado_cota(tam_bloque(g)); }

size_t cps1_estado_escribir(const Cps1 *g, u32 programa, u8 *dst, size_t cabe)
{
    const size_t n = tam_bloque(g);
    u8 *b = malloc(n);
    if (!b) return 0;
    size_t o = 0;
    if (g->son) {
        Cps1Sonido *s = (Cps1Sonido *)b;            /* al principio del bloque: alineado como lo da malloc */
        memcpy(s, g->son, sizeof *s);
        if (recortar_audio(s)) { free(b); return 0; }
        o += sizeof *s;
    }
    if (g->ext) { memcpy(b + o, g->ext, EXT_TAM); o += EXT_TAM; }
    Punteros nulos;
    memset(&nulos, 0, sizeof nulos);
    for (size_t i = 0; i < N_TRAMOS; i++) {
        memcpy(b + o, (const u8 *)g + TRAMOS[i].ini, TRAMOS[i].fin - TRAMOS[i].ini);
#define A_CERO(campo) \
        if (offsetof(Cps1, campo) >= TRAMOS[i].ini && offsetof(Cps1, campo) < TRAMOS[i].fin) \
            memcpy(b + o + offsetof(Cps1, campo) - TRAMOS[i].ini, &nulos.campo, sizeof nulos.campo)
        A_CERO(jb);
        A_CERO(trace);
        A_CERO(gfx);
        A_CERO(ext);
        A_CERO(placa);
        A_CERO(video);
        A_CERO(son);
        A_CERO(al_atender);
        A_CERO(al_cruzar_cuadro);
#undef A_CERO
        o += TRAMOS[i].fin - TRAMOS[i].ini;
    }
    size_t res = estado_empaquetar(dst, cabe, MAGIA, VERSION, programa, b, n);
    free(b);
    return res;
}

int cps1_estado_leer(Cps1 *g, u32 programa, const u8 *src, size_t tam, char *err, size_t errn)
{
    const size_t n = tam_bloque(g);
    u8 *b = malloc(n);
    if (!b) { snprintf(err, errn, "sin memoria"); return 1; }
    if (estado_desempaquetar(b, n, src, tam, MAGIA, VERSION, programa, err, errn)) { free(b); return 1; }

    Punteros p;
    punteros_de(g, &p);
    size_t o = 0;
    if (g->son) { memcpy(g->son, b, sizeof *g->son); o += sizeof *g->son; }
    if (g->ext) { memcpy(g->ext, b + o, EXT_TAM); o += EXT_TAM; }
    for (size_t i = 0; i < N_TRAMOS; i++) {
        memcpy((u8 *)g + TRAMOS[i].ini, b + o, TRAMOS[i].fin - TRAMOS[i].ini);
        o += TRAMOS[i].fin - TRAMOS[i].ini;
    }
    punteros_a(g, &p);
    free(b);
    return 0;
}

int cps1_estado_guardar(const Cps1 *g, const char *ruta, char *err, size_t errn)
{
    const size_t cabe = cps1_estado_tam(g);
    u8 *buf = malloc(cabe);
    const size_t n = buf ? cps1_estado_escribir(g, cps1_estado_programa(g), buf, cabe) : 0;
    if (!n) { free(buf); snprintf(err, errn, "sin memoria"); return 1; }
    FILE *f = fopen(ruta, "wb");
    int mal = !f || fwrite(buf, 1, n, f) != n;
    if (f && fclose(f) != 0) mal = 1;
    free(buf);
    if (mal) snprintf(err, errn, "no se pudo escribir %s", ruta);
    return mal;
}

int cps1_estado_cargar(Cps1 *g, const char *ruta, char *err, size_t errn)
{
    const size_t cabe = cps1_estado_tam(g);
    u8 *buf = malloc(cabe + 1);
    if (!buf) { snprintf(err, errn, "sin memoria"); return 1; }
    FILE *f = fopen(ruta, "rb");
    if (!f) { free(buf); snprintf(err, errn, "no se pudo abrir %s", ruta); return 1; }
    const size_t n = fread(buf, 1, cabe + 1, f);
    fclose(f);
    char mal[200];
    const int res = cps1_estado_leer(g, cps1_estado_programa(g), buf, n, mal, sizeof mal);
    if (res) snprintf(err, errn, "%s: %s", ruta, mal);
    free(buf);
    return res;
}
