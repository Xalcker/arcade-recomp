/*
 * Lo que comparten los programas sin ventana de la placa technos-ddragon (ddrun.h).
 */
#include <stdio.h>
#include <string.h>

#include "dd_video.h"
#include "ddrun.h"

long dd_run_dsw[2] = { DD_DSW0, DD_DSW1 };

int dd_run_cargar(Dd *g, const RunOpciones *o, const uint8_t *nvram, char *err, size_t errn)
{
    static DdVideo video;
    (void)nvram;
    if (o->png && !g->fijo.video) g->fijo.video = &video;
    if (o->imagen ? dd_cargar_imagen(g, o->imagen, err, errn) : dd_cargar_set(g, o->carpeta, o->set, err, errn)) return 1;
    for (int i = 0; i < 2; i++) g->dsw[i] = (u8)dd_run_dsw[i];
    dd_encender(g);
    return 0;
}

const char *dd_run_comparar(const Dd *a, const Dd *b)
{
    if (memcmp(a->pal, b->pal, sizeof a->pal)) return "paleta";
    if (memcmp(a->texto, b->texto, sizeof a->texto) || memcmp(a->fondo, b->fondo, sizeof a->fondo)) return "tiles";
    if (memcmp(a->spr, b->spr, sizeof a->spr)) return "RAM de sprites";
    if (memcmp(a->comun, b->comun, sizeof a->comun)) return "RAM común";
    if (a->banco != b->banco || a->scroll_x != b->scroll_x || a->scroll_y != b->scroll_y || a->scroll_x9 != b->scroll_x9 ||
        a->scroll_y9 != b->scroll_y9 || a->volteada != b->volteada)
        return "banco o scroll";
    if (memcmp(a->mando, b->mando, sizeof a->mando) || a->monedas != b->monedas || a->servicio != b->servicio) return "puertos";
    if (memcmp(&a->rep, &b->rep, sizeof a->rep) || a->linea != b->linea || a->fin_vblank != b->fin_vblank) return "reparto del tiempo";
    if (memcmp(&a->sub, &b->sub, sizeof a->sub)) return "segunda CPU";
    return memcmp(&a->son, &b->son, sizeof a->son) || memcmp(&a->audio, &b->audio, sizeof a->audio) ? "sonido" : NULL;
}

void dd_run_ficha(Dd *g, long k, const RunOpciones *o)
{
    g->mando[0] = g->mando[1] = 0;
    if (k % 40 < 8) g->mando[0] = (u8)(1u << ((unsigned)((k / 40) * 7 + o->seed) % 7u));
    if (k % 500 >= 330 && k % 500 < 333) g->mando[0] |= DD_START;
    g->monedas = k % 500 >= 300 && k % 500 < 303;
}

void dd_run_avanzar(Dd *g, long k, const RunOpciones *o, const DdPaseo *p)
{
    g->mando[0] = g->mando[1] = g->monedas = 0;
    for (int j = 0; j < o->jugadores; j++) {
        const long t = k - 12 * j, f = (k + 40 * j) % 240;
        unsigned m = (f >= p->atras ? DD_IZQ : DD_DER) | (f >= p->sube && f < p->baja ? DD_ARR : f >= p->baja && f < p->llano ? DD_ABA : 0);
        if (k % p->cada < 4) m |= p->golpes[((k / 120) * 7 + o->seed + j) % p->n];
        if (t >= 0 && t % 600 >= 330 && t % 600 < 333) m |= DD_START;
        if (t >= 0 && t % 600 >= 300 && t % 600 < 303) g->monedas |= (u8)(1u << j);
        g->mando[j] = (u8)m;
    }
}

/* La última que se terminó: la del fotograma que acaba de pasar */
const uint8_t *dd_run_dibujar(Dd *g, long k)
{
    (void)k;
    return g->fijo.video ? g->fijo.video->rgb : NULL;
}

void dd_run_resumen(const Dd *g, const char *set)
{
    const uint32_t *n = g->plan.atendidas;
    printf("%s: NMI atendidas: %lu; FIRQ: %lu; IRQ: %lu; la placa no tiene perro guardián (reinicios: 0)\n", set, (unsigned long)n[M9_LA_NMI],
           (unsigned long)n[M9_LA_FIRQ], (unsigned long)n[M9_LA_IRQ]);
    if (g->cpu.ilegal) printf("%s: la CPU principal pasó por un código que no existe, en %04X\n", set, g->cpu.ilegal_pc);
}
