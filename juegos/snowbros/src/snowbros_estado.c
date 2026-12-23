/*
 * El bloque que se guarda son los bytes de Snowbros anteriores a las ROM, con los punteros a cero. De los anillos de audio solo
 * va lo que todavía se va a leer; lo demás va a cero y casi no ocupa (como en placas/cps1/src/cps1_estado.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "crc32.h"
#include "estado.h"
#include "snowbros_estado.h"

#define MAGIA     0x31424E53u   /* «SNB1» */
#define VERSION   1u
#define BLOQUE    offsetof(Snowbros, rom)
#define PASADO    64u           /* muestras del YM3812 anteriores a la mezcla que el remuestreador todavía mira */

static u32 programa(const Snowbros *g) { return crc32_calcular(g->rom, sizeof g->rom); }

size_t snowbros_estado_tam(void) { return estado_cota(BLOQUE); }

/* Deja en el anillo (de n elementos de `elem` bytes) solo los de [desde, hasta) */
static void recortar(void *anillo, size_t elem, u32 n, u64 desde, u64 hasta, void *copia)
{
    u8 *a = anillo, *c = copia;
    if (hasta > n && desde < hasta - n) desde = hasta - n;
    memset(c, 0, n * elem);
    for (u64 i = desde; i < hasta; i++) memcpy(c + (size_t)(i % n) * elem, a + (size_t)(i % n) * elem, elem);
    memcpy(a, c, n * elem);
}

size_t snowbros_estado_escribir(const Snowbros *g, u8 *dst, size_t cabe)
{
    if (cabe < snowbros_estado_tam()) return 0;
    /* la copia es una Snowbros entera para que los campos queden alineados; solo se usa su principio */
    Snowbros *copia = malloc(sizeof *copia);
    void *anillo = malloc(sizeof copia->ym_f > sizeof copia->salida ? sizeof copia->ym_f : sizeof copia->salida);
    if (!copia || !anillo) { free(copia); free(anillo); return 0; }
    memcpy(copia, g, BLOQUE);

    copia->jb = NULL;
    copia->trace = NULL;
    copia->al_tocar_wd = NULL;
    copia->al_leer_vector = NULL;

    u64 usada = g->rs_ym.ft ? g->aud_n * g->rs_ym.fs / g->rs_ym.ft : 0;
    recortar(copia->ym_f, sizeof copia->ym_f[0], SB_FLUJO_ANILLO, usada > PASADO ? usada - PASADO : 0, g->ym_n, anillo);
    recortar(copia->salida, sizeof copia->salida[0], SB_AUD_ANILLO, g->aud_leidas, g->aud_n, anillo);

    size_t n = estado_empaquetar(dst, cabe, MAGIA, VERSION, programa(g), copia, BLOQUE);
    free(anillo);
    free(copia);
    return n;
}

int snowbros_estado_leer(Snowbros *g, const u8 *src, size_t tam, char *err, size_t errn)
{
    Snowbros *nuevo = malloc(sizeof *nuevo);
    if (!nuevo) { snprintf(err, errn, "sin memoria"); return 1; }
    if (estado_desempaquetar(nuevo, BLOQUE, src, tam, MAGIA, VERSION, programa(g), err, errn)) { free(nuevo); return 1; }

    /* lo que no es del estado se conserva: los punteros de quien usa la placa y los interruptores del gabinete */
    nuevo->jb = g->jb;
    nuevo->trace = g->trace;
    nuevo->al_tocar_wd = g->al_tocar_wd;
    nuevo->al_leer_vector = g->al_leer_vector;
    nuevo->dip_a = g->dip_a;
    nuevo->dip_b = g->dip_b;
    memcpy(g, nuevo, BLOQUE);
    free(nuevo);
    return 0;
}
