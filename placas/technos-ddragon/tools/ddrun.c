/*
 * Lo que comparten los programas sin ventana de la placa technos-ddragon (ddrun.h).
 */
#include <stdio.h>
#include <string.h>

#include "dd_video.h"
#include "ddrun.h"

long dd_run_dsw[2] = { 0xFF, 0xFF };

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
    return NULL;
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
