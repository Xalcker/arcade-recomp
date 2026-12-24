/*
 * El bloque que se guarda son los bytes de Xmen anteriores a las ROM, con los punteros a cero. De los anillos de audio solo va
 * lo que todavía se va a leer; lo demás va a cero y casi no ocupa (como en juegos/snowbros/src/snowbros_estado.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "crc32.h"
#include "estado.h"
#include "xmen_estado.h"

#define MAGIA     0x314E4D58u   /* «XMN1» */
#define VERSION   1u
#define BLOQUE    offsetof(Xmen, rom)
#define PASADO    64u           /* muestras del YM2151 anteriores a la mezcla que el remuestreador todavía mira */

static u32 programa(const Xmen *g) { return crc32_calcular(g->rom, sizeof g->rom); }

size_t xmen_estado_tam(void) { return estado_cota(BLOQUE); }

/* Deja en el anillo (de n elementos de `elem` bytes) solo los de [desde, hasta) */
static void recortar(void *anillo, size_t elem, u32 n, u64 desde, u64 hasta, void *copia)
{
    u8 *a = anillo, *c = copia;
    if (hasta > n && desde < hasta - n) desde = hasta - n;
    memset(c, 0, n * elem);
    for (u64 i = desde; i < hasta; i++) memcpy(c + (size_t)(i % n) * elem, a + (size_t)(i % n) * elem, elem);
    memcpy(a, c, n * elem);
}

size_t xmen_estado_escribir(const Xmen *g, u8 *dst, size_t cabe)
{
    if (cabe < xmen_estado_tam()) return 0;
    /* la copia es una Xmen entera para que los campos queden alineados; solo se usa su principio */
    Xmen *copia = malloc(sizeof *copia);
    void *anillo = malloc(sizeof copia->son.ym_0 > sizeof copia->son.salida ? sizeof copia->son.ym_0 : sizeof copia->son.salida);
    if (!copia || !anillo) { free(copia); free(anillo); return 0; }
    memcpy(copia, g, BLOQUE);

    copia->jb = NULL;
    copia->trace = NULL;
    copia->al_tocar_wd = NULL;
    copia->al_leer_vector = NULL;
    copia->k052109.rom = NULL;
    copia->k053247.rom = NULL;

    XmenSonido *s = &copia->son;
    const u64 usada = s->rs_ym.ft ? s->aud_n * s->rs_ym.fs / s->rs_ym.ft : 0;
    const u64 desde = usada > PASADO ? usada - PASADO : 0;
    recortar(s->ym_0, sizeof s->ym_0[0], XM_FLUJO_ANILLO, desde, s->ym_n, anillo);
    recortar(s->ym_1, sizeof s->ym_1[0], XM_FLUJO_ANILLO, desde, s->ym_n, anillo);
    recortar(s->pcm_0, sizeof s->pcm_0[0], XM_FLUJO_ANILLO, s->aud_n, s->pcm_n, anillo);
    recortar(s->pcm_1, sizeof s->pcm_1[0], XM_FLUJO_ANILLO, s->aud_n, s->pcm_n, anillo);
    recortar(s->salida, sizeof s->salida[0], XM_AUD_ANILLO, s->aud_leidas, s->aud_n, anillo);

    const size_t n = estado_empaquetar(dst, cabe, MAGIA, VERSION, programa(g), copia, BLOQUE);
    free(anillo);
    free(copia);
    return n;
}

int xmen_estado_leer(Xmen *g, const u8 *src, size_t tam, char *err, size_t errn)
{
    Xmen *nuevo = malloc(sizeof *nuevo);
    if (!nuevo) { snprintf(err, errn, "sin memoria"); return 1; }
    if (estado_desempaquetar(nuevo, BLOQUE, src, tam, MAGIA, VERSION, programa(g), err, errn)) { free(nuevo); return 1; }

    /* lo que no es del estado se conserva: los punteros de la placa y de quien la usa */
    nuevo->jb = g->jb;
    nuevo->trace = g->trace;
    nuevo->al_tocar_wd = g->al_tocar_wd;
    nuevo->al_leer_vector = g->al_leer_vector;
    nuevo->k052109.rom = g->k052109.rom;
    nuevo->k053247.rom = g->k053247.rom;
    memcpy(g, nuevo, BLOQUE);
    free(nuevo);
    return 0;
}
