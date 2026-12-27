/* Los interruptores DIP en la ventana (ver interruptores.h) */
#include <stdio.h>
#include <string.h>

#include "interruptores.h"

static void leer_placa(Interruptores *i)
{
    for (int b = 0; b < i->j->sets->n_bancos; b++) i->banco[b] = *i->j->interruptor(i->m, b);
}

static void escribir_placa(const Interruptores *i)
{
    for (int b = 0; b < i->j->sets->n_bancos; b++) *i->j->interruptor(i->m, b) = i->banco[b];
}

void interruptores_iniciar(Interruptores *i, const ArcadeJuego *j, void *m, const char *set)
{
    memset(i, 0, sizeof *i);
    i->j = j;
    i->m = m;
    i->set = set;
    i->dips = j->interruptor ? arcade_dips(j->sets, set) : NULL;
    i->pagina = (ArcadePagina){ "Interruptores (DIP)", "Se aplican al reiniciar la partida", NULL, 1, 0, i->opcion };
    if (!i->dips) return;
    leer_placa(i);
    memcpy(i->fabrica, i->banco, sizeof i->fabrica);
    interruptores_mirar(i);
}

void interruptores_mirar(Interruptores *i)
{
    i->pagina.n = 0;
    if (!i->dips) return;
    leer_placa(i);
    for (int k = 0; k < i->dips->n && i->pagina.n < ARCADE_OPCIONES; k++) {
        const ArcadeDip *d = &i->dips->dip[k];
        if (!arcade_dip_existe(d, i->banco)) continue;
        i->de[i->pagina.n] = d;
        i->opcion[i->pagina.n++] = (ArcadeOpcion){ d->clave, d->nombre, d->valores, d->n, NULL };
    }
}

int interruptores_puesto(const Interruptores *i, int op)
{
    const int v = arcade_dip_puesto(i->de[op], i->banco);
    return v < 0 ? 0 : v;
}

void interruptores_poner(Interruptores *i, int op, int valor)
{
    arcade_dip_poner(i->de[op], i->banco, valor);
    escribir_placa(i);
}

int interruptores_linea(Interruptores *i, const char *linea)
{
    const char *fin = NULL;
    linea += strspn(linea, " \t");
    if (!*linea || *linea == '#') return 0;
    if (!i->dips) return 1;
    uint8_t banco[ARCADE_BANCOS];
    memcpy(banco, i->banco, sizeof banco);
    if (arcade_dip_leer(i->j->sets, linea, banco, &fin)) return 1;
    fin += strspn(fin, " \t");
    if (*fin && *fin != '#') return 1;
    for (int k = 0; k < i->dips->n; k++)        /* una combinación que el juego no tiene */
        if (arcade_dip_existe(&i->dips->dip[k], banco) && arcade_dip_puesto(&i->dips->dip[k], banco) < 0) return 1;
    memcpy(i->banco, banco, sizeof banco);
    escribir_placa(i);
    return 0;
}

size_t interruptores_texto(const Interruptores *i, char *dst, size_t n)
{
    uint8_t vistos[ARCADE_BANCOS] = { 0 };
    size_t usados = (size_t)snprintf(dst, n, "# Los interruptores de %s que no están como de fábrica: banco:máscara:bits, en hexadecimal\n", i->set);
    for (int k = 0; i->dips && k < i->dips->n; k++) {
        const ArcadeDip *d = &i->dips->dip[k];
        const unsigned puestos = i->banco[d->banco] & d->mascara;
        if (puestos == (i->fabrica[d->banco] & d->mascara) || (vistos[d->banco] & d->mascara) || !arcade_dip_existe(d, i->banco)) continue;
        vistos[d->banco] |= d->mascara;
        if (usados < n)
            usados += (size_t)snprintf(dst + usados, n - usados, "%s:%02X:%02X   # %s: %s\n", i->j->sets->bancos[d->banco], d->mascara, puestos, d->nombre,
                                       d->valores[arcade_dip_puesto(d, i->banco)]);
    }
    return usados < n ? usados : n ? n - 1 : 0;
}
