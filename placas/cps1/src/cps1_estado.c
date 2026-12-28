/*
 * El estado guardado de CPS1 (ver cps1_estado.h). En el archivo va primero el Cps1Sonido o el Cps1QSound, después la RAM extra y al final
 * Cps1 en tres tramos: todo menos las ROM (rom, zrom y oki).
 */
#include <string.h>

#include "cps1_estado.h"
#include "cps1_qsound.h"
#include "cps1_sonido.h"
#include "crc32.h"

u32 cps1_estado_programa(const Cps1 *g) { return crc32_calcular(g->rom, sizeof g->rom); }

/* De Cps1, desde el campo que empieza en `ini` hasta el que empieza en `fin` */
static void tramo(EstadoPlaca *e, Cps1 *g, size_t ini, size_t fin) { estado_tramo(e, (u8 *)g + ini, fin - ini); }

void cps1_estado(Cps1 *g, EstadoPlaca *e)
{
    memset(e, 0, sizeof *e);
    e->magia = 0x53315043u;         /* «CP1S» */
    e->version = 5;                 /* 3: cuatro jugadores; 4: los interruptores; 5: la placa QSound */
    e->rom = g->rom;
    e->rom_tam = sizeof g->rom;

    Cps1Sonido *s = g->son;
    if (s) {
        const u64 ym = estado_flujo_desde(s->aud_n, s->rs_ym.fs, s->rs_ym.ft);
        const u64 oki = estado_flujo_desde(s->aud_n, s->rs_oki.fs, s->rs_oki.ft);
        estado_tramo(e, s, sizeof *s);
        estado_anillo(e, s->ym_i, sizeof s->ym_i[0], CPS1_FLUJO_ANILLO, ym, s->ym_n);
        estado_anillo(e, s->ym_d, sizeof s->ym_d[0], CPS1_FLUJO_ANILLO, ym, s->ym_n);
        estado_anillo(e, s->oki_f, sizeof s->oki_f[0], CPS1_FLUJO_ANILLO, oki, s->oki_n);
        estado_anillo(e, s->salida, sizeof s->salida[0], CPS1_AUD_ANILLO, s->aud_leidas, s->aud_n);
    }
    Cps1QSound *q = g->qs;
    if (q) {
        const u64 desde = estado_flujo_desde(q->aud_n, q->rs.fs, q->rs.ft);
        estado_tramo(e, q, offsetof(Cps1QSound, rom));
        estado_anillo(e, q->izq, sizeof q->izq[0], CPS1_QS_ANILLO, desde, q->muestras);
        estado_anillo(e, q->der, sizeof q->der[0], CPS1_QS_ANILLO, desde, q->muestras);
        estado_anillo(e, q->salida, sizeof q->salida[0], CPS1_QS_AUD_ANILLO, q->aud_leidas, q->aud_n);
    }
    if (g->ext) estado_tramo(e, g->ext, CPS1_EXT_TAM + CPS1_EXT2_TAM);
    tramo(e, g, 0, offsetof(Cps1, rom));
    tramo(e, g, offsetof(Cps1, ram), offsetof(Cps1, zrom));
    tramo(e, g, offsetof(Cps1, gfx), sizeof *g);

    estado_del_gabinete(e, g->dip, sizeof g->dip);

    /* Los punteros son de quien usa la placa */
    ESTADO_APARTE(e, g->jb);
    ESTADO_APARTE(e, g->trace);
    ESTADO_APARTE(e, g->gfx);
    ESTADO_APARTE(e, g->ext);
    ESTADO_APARTE(e, g->placa);
    ESTADO_APARTE(e, g->maquina);
    ESTADO_APARTE(e, g->video);
    ESTADO_APARTE(e, g->son);
    ESTADO_APARTE(e, g->qs);
    ESTADO_APARTE(e, g->plan.fijo);
}
