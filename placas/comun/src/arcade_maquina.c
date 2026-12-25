/* La descripción de un juego (ver arcade_maquina.h) */
#include <string.h>

#include "arcade_maquina.h"

const ArcadeSet *arcade_set(const ArcadeSets *t, const char *set, char *err, size_t errn)
{
    for (int i = 0; i < t->n; i++)
        if (strcmp(t->sets[i].set, set) == 0) return &t->sets[i];
    snprintf(err, errn, "set desconocido: %s (no es un set de %s)", set, t->id);
    return NULL;
}

void arcade_describir(const ArcadeSets *t, FILE *f)
{
    const ArcadeMaquina *m = t->sets[0].maquina;
    fprintf(f, "%s: imagen de %dx%d, %.6f cuadros por segundo, audio a %d Hz\n", t->id, m->ancho, m->alto, m->cuadros_por_segundo,
            m->audio_hz);
    for (int i = 0; i < ARCADE_CHIPS && m->chip[i].etiqueta; i++)
        fprintf(f, "  %-10s %9lu Hz  %s\n", m->chip[i].etiqueta, (unsigned long)m->chip[i].hz, m->chip[i].nombre);
    fprintf(f, "%d sets:\n", t->n);
    for (int i = 0; i < t->n; i++) {
        const ArcadeSet *s = &t->sets[i];
        fprintf(f, "  %-12s %-9s %-5s jugadores: %d  botones: %d  %s, %s%s\n", s->set, s->padre ? s->padre : "-", s->anio,
                s->jugadores, s->botones, s->titulo, s->fabricante,
                s->sin_volcado ? " (incompleto: MAME no tiene todas sus ROM)" : "");
    }
}
