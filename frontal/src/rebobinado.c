#include <stdlib.h>
#include <string.h>

#include "rebobinado.h"

#define RANURAS 4096             /* instantáneas como mucho (a 4 cuadros cada una, más de 4 minutos) */

typedef struct {
    uint8_t *estado;
    size_t n;
    ArcadeEntradas *entradas;    /* las `cada` que llevan desde la instantánea anterior hasta ésta */
} Foto;

struct Rebobinado {
    int cada;
    size_t presupuesto, ocupado;
    int primera, total;          /* anillo de instantáneas */
    int pendientes;              /* cuadros jugados desde la última */
    ArcadeEntradas *pendiente;
    Foto foto[RANURAS];
};

static Foto *foto_en(Rebobinado *r, int i) { return &r->foto[(r->primera + i) % RANURAS]; }

static void soltar(Rebobinado *r, Foto *f)
{
    r->ocupado -= f->n;
    free(f->estado);
    free(f->entradas);
    memset(f, 0, sizeof *f);
}

static void soltar_la_mas_vieja(Rebobinado *r)
{
    soltar(r, foto_en(r, 0));
    r->primera = (r->primera + 1) % RANURAS;
    r->total--;
}

Rebobinado *rebobinado_nuevo(int cada, size_t presupuesto)
{
    Rebobinado *r = cada > 0 ? calloc(1, sizeof *r) : NULL;
    if (!r) return NULL;
    r->cada = cada;
    r->presupuesto = presupuesto;
    r->pendiente = calloc((size_t)cada, sizeof *r->pendiente);
    if (!r->pendiente) { free(r); return NULL; }
    return r;
}

void rebobinado_olvidar(Rebobinado *r)
{
    while (r->total) soltar_la_mas_vieja(r);
    r->pendientes = 0;
}

void rebobinado_libre(Rebobinado *r)
{
    if (!r) return;
    rebobinado_olvidar(r);
    free(r->pendiente);
    free(r);
}

int rebobinado_cuadro(Rebobinado *r, const ArcadeEntradas *e)
{
    if (r->pendientes < r->cada) r->pendiente[r->pendientes++] = *e;
    return r->pendientes == r->cada;
}

void rebobinado_guardar(Rebobinado *r, const uint8_t *estado, size_t n)
{
    if (r->pendientes != r->cada) return;
    r->pendientes = 0;
    Foto f = { n && n <= r->presupuesto ? malloc(n) : NULL, n, malloc((size_t)r->cada * sizeof *f.entradas) };
    if (!f.estado || !f.entradas) {           /* sin instantánea no hay cómo seguir la cadena */
        free(f.estado);
        free(f.entradas);
        rebobinado_olvidar(r);
        return;
    }
    memcpy(f.estado, estado, n);
    memcpy(f.entradas, r->pendiente, (size_t)r->cada * sizeof *f.entradas);
    while (r->total && (r->total == RANURAS || r->ocupado + n > r->presupuesto)) soltar_la_mas_vieja(r);
    *foto_en(r, r->total) = f;
    r->total++;
    r->ocupado += n;
}

int rebobinado_atras(Rebobinado *r, const uint8_t **estado, size_t *n, const ArcadeEntradas **entradas, int *cuantas)
{
    /* Con cuadros después de la última instantánea se vuelve a ella; si no, a la de antes */
    int sobra = r->pendientes == 0;
    if (r->total < 2 + sobra) return 0;
    if (sobra) soltar(r, foto_en(r, --r->total));
    r->pendientes = 0;
    Foto *antes = foto_en(r, r->total - 2), *destino = foto_en(r, r->total - 1);
    *estado = antes->estado;
    *n = antes->n;
    *entradas = destino->entradas;
    *cuantas = r->cada;
    return 1;
}

int rebobinado_cuantas(const Rebobinado *r) { return r->total; }
