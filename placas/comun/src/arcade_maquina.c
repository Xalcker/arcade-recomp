/* La descripción de un juego (ver arcade_maquina.h) */
#include <stdlib.h>
#include <string.h>

#include "arcade_maquina.h"

const ArcadeSet *arcade_set(const ArcadeSets *t, const char *set, char *err, size_t errn)
{
    for (int i = 0; i < t->n; i++)
        if (strcmp(t->sets[i].set, set) == 0) return &t->sets[i];
    snprintf(err, errn, "set desconocido: %s (no es un set de %s)", set, t->id);
    return NULL;
}

const ArcadeDips *arcade_dips(const ArcadeSets *t, const char *set)
{
    const size_t n = strlen(set);
    for (int i = 0; i < t->n_dips; i++)
        for (const char *p = t->dips[i].sets; *p; p += strspn(p, " ")) {
            const size_t k = strcspn(p, " ");
            if (k == n && !memcmp(p, set, n)) return &t->dips[i];
            p += k;
        }
    return NULL;
}

int arcade_dip_existe(const ArcadeDip *d, const uint8_t banco[ARCADE_BANCOS])
{
    return (banco[d->si_banco] & d->si_mascara) == d->si_bits;
}

int arcade_dip_puesto(const ArcadeDip *d, const uint8_t banco[ARCADE_BANCOS])
{
    for (int i = 0; i < d->n; i++)
        if ((banco[d->banco] & d->mascara) == d->bits[i]) return i;
    return -1;
}

void arcade_dip_poner(const ArcadeDip *d, uint8_t banco[ARCADE_BANCOS], int valor)
{
    if (valor < 0 || valor >= d->n) return;
    banco[d->banco] = (uint8_t)((banco[d->banco] & ~d->mascara) | d->bits[valor]);
}

int arcade_dip_leer(const ArcadeSets *t, const char *texto, uint8_t banco[ARCADE_BANCOS], const char **fin)
{
    const size_t n = strcspn(texto, ":");
    for (int i = 0; i < t->n_bancos; i++) {
        if (strlen(t->bancos[i]) != n || memcmp(t->bancos[i], texto, n)) continue;
        const char *p = texto + n;
        char *f;
        if (*p++ != ':') return 1;
        const unsigned long mascara = strtoul(p, &f, 16);
        if (f == p || *f != ':' || !mascara || mascara > 0xFF) return 1;
        p = f + 1;
        const unsigned long bits = strtoul(p, &f, 16);
        if (f == p || (bits & ~mascara)) return 1;
        banco[i] = (uint8_t)((banco[i] & ~mascara) | bits);
        if (fin) *fin = f;
        return 0;
    }
    return 1;
}

double arcade_cuadros_por_segundo(const ArcadeMaquina *m)
{
    return (double)m->pantalla.pixel_hz / ((double)m->pantalla.pixeles * m->pantalla.lineas);
}

unsigned arcade_niveles_irq(const ArcadeMaquina *m)
{
    unsigned niveles = 0;
    for (int i = 0; i < ARCADE_IRQS && m->irq[i].nivel; i++) niveles |= 1u << m->irq[i].nivel;
    return niveles;
}

void arcade_describir(const ArcadeSets *t, FILE *f)
{
    const ArcadeMaquina *m = t->sets[0].maquina;
    fprintf(f, "%s: imagen de %dx%d, ", t->id, m->ancho, m->alto);
    if (m->rotacion) fprintf(f, "girada %d grados, ", m->rotacion);
    fprintf(f, "%.6f cuadros por segundo, audio a %d Hz\n", arcade_cuadros_por_segundo(m), m->audio_hz);
    for (int i = 0; i < ARCADE_CHIPS && m->chip[i].etiqueta; i++)
        fprintf(f, "  %-10s %9lu Hz  %s\n", m->chip[i].etiqueta, (unsigned long)m->chip[i].hz, m->chip[i].nombre);
    fprintf(f, "  %lu líneas por cuadro, vblank en la %lu\n", (unsigned long)m->pantalla.lineas, (unsigned long)m->pantalla.vblank);
    for (int i = 0; i < ARCADE_IRQS && m->irq[i].nivel; i++) {
        fprintf(f, "  IRQ de nivel %d", m->irq[i].nivel);
        if (m->irq[i].modo == ARCADE_DE_UN_CHIP) fprintf(f, ", que pide un chip de la placa\n");
        else fprintf(f, " en la línea %d, hasta que %s\n", m->irq[i].linea, m->irq[i].modo == ARCADE_HOLD_LINE ? "la CPU la atiende" : "el juego la reconoce");
    }
    if (m->perro_ms) fprintf(f, "  perro guardián de %g s\n", m->perro_ms / 1000.0);
    if (m->perro_ciclos) fprintf(f, "  perro guardián de %g s\n", (double)m->perro_ciclos / m->chip[0].hz);
    if (m->perro_cuadros) fprintf(f, "  perro guardián de %lu cuadros\n", (unsigned long)m->perro_cuadros);
    fprintf(f, "%d sets:\n", t->n);
    for (int i = 0; i < t->n; i++) {
        const ArcadeSet *s = &t->sets[i];
        fprintf(f, "  %-12s %-9s %-5s jugadores: %d  botones: %d  %s, %s%s\n", s->set, s->padre ? s->padre : "-", s->anio,
                s->jugadores, s->botones, s->titulo, s->fabricante,
                s->sin_volcado ? " (incompleto: MAME no tiene todas sus ROM)" : "");
    }
}
