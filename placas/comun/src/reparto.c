/*
 * El reparto del tiempo entre varias CPU (ver reparto.h).
 */
#include "reparto.h"

#include <string.h>

enum { AVISO_LINEA, AVISO_PLACA };

/* --- Los relojes --- */

static void buscar_primero(Reparto *r)
{
    const RepartoReloj *y = NULL;
    r->primero = -1;
    for (int i = 0; i < REPARTO_RELOJES + REPARTO_AVISOS; i++) {
        const RepartoReloj *x = &r->reloj[i];
        if (!x->puesto) continue;
        if (y && !reparto_antes(x->hora, y->hora) && (x->hora != y->hora || (int32_t)(x->orden - y->orden) > 0)) continue;
        r->primero = (int8_t)i;
        y = x;
    }
}

void reparto_reloj(Reparto *r, int n, uint64_t hora)
{
    r->reloj[n].hora = hora;
    r->reloj[n].orden = r->orden++;
    r->reloj[n].puesto = 1;
    buscar_primero(r);
}

void reparto_sin_reloj(Reparto *r, int n)
{
    r->reloj[n].puesto = 0;
    buscar_primero(r);
}

/* La CPU que está corriendo no pasa del acceso en curso. A la principal se le acorta el límite; las demás lo ven con reparto_cortado */
static void cortar(Reparto *r)
{
    if (r->corriendo == REPARTO_NADIE) return;
    if (r->corriendo) r->corte = 1;
    else if (r->acceso < r->limite) r->limite = r->acceso;
}

void reparto_reloj_cpu(Reparto *r, int n, uint64_t hora)
{
    reparto_reloj(r, n, hora);
    if (r->primero == n) cortar(r);
}

void reparto_perfecto(Reparto *r, uint64_t plazo, uint64_t dura)
{
    r->corto = plazo;
    r->corto_hasta = r->ahora + dura;
    r->hay_corto = 1;
}

/* Lo que pide la CPU que está corriendo, o lo que se está atendiendo: para la hora de ahora */
static void avisar(Reparto *r, int tipo, int cual, int32_t dato)
{
    int i = REPARTO_RELOJES;
    while (i < REPARTO_RELOJES + REPARTO_AVISOS - 1 && r->reloj[i].puesto) i++;
    r->reloj[i].tipo = (uint8_t)tipo;
    r->reloj[i].cual = (uint8_t)cual;
    r->reloj[i].dato = dato;
    reparto_reloj(r, i, r->ahora);
    cortar(r);
}

void reparto_avisar(Reparto *r, int que, int32_t dato) { avisar(r, AVISO_PLACA, que, dato); }

void reparto_linea(Reparto *r, int linea, int estado)
{
    const int n = r->cola[linea].n;
    if (n == REPARTO_COLA) return;
    r->cola[linea].estado[n] = (uint8_t)estado;
    r->cola[linea].n++;
    if (!n) avisar(r, AVISO_LINEA, linea, 0);
}

/* Los que ya vencieron, y los que se pidan mientras tanto para esa misma hora. Los tramos cortos (reparto_perfecto) entran y salen aquí,
 * como en MAME, que solo lo mira después de atender temporizadores */
static void vencer(Reparto *r, const RepartoPlaca *p, void *g)
{
    int alguno = 0;
    r->corriendo = REPARTO_NADIE;
    while (r->primero >= 0 && !reparto_antes(r->base, r->reloj[r->primero].hora)) {
        alguno = 1;
        const int i = r->primero;
        const RepartoReloj x = r->reloj[i];
        reparto_sin_reloj(r, i);
        r->ahora = x.hora;
        if (i < REPARTO_RELOJES) p->reloj(g, i, x.hora);
        else if (x.tipo == AVISO_PLACA) p->aviso(g, x.cual, x.dato);
        else {
            for (int k = 0; k < r->cola[x.cual].n; k++) p->linea(g, x.cual, r->cola[x.cual].estado[k]);
            r->cola[x.cual].n = 0;
        }
    }
    r->corriendo = 0;
    if (alguno && r->hay_corto) {
        r->en_corto = (uint8_t)reparto_antes(r->base, r->corto_hasta);
        r->hay_corto = r->en_corto;
    }
}

/* --- Los tramos --- */

/* Los ciclos enteros que le caben a una CPU desde donde va hasta el objetivo; 0 si ya se pasó o no llega a uno */
static uint32_t le_caben(const Reparto *r, const RepartoCpu *c)
{
    const uint64_t delta = r->objetivo - c->ciclos * c->as_ciclo;
    if ((int64_t)delta < (int64_t)c->as_ciclo) return 0;
    return (uint32_t)((delta >> c->corre) / c->entre);
}

/* Ya va por ese ciclo. Si no llegó al objetivo, el tramo termina donde ella, pero nunca antes de donde empezó */
static void llego(Reparto *r, RepartoCpu *c, uint64_t ciclos)
{
    const uint64_t hora = ciclos * c->as_ciclo;
    c->ciclos = ciclos;
    if (reparto_antes(hora, r->objetivo)) r->objetivo = reparto_antes(hora, r->base) ? r->base : hora;
}

void reparto_empezar(Reparto *r)
{
    r->objetivo = r->base + (r->en_corto ? r->corto : r->plazo);
    if (r->primero >= 0 && reparto_antes(r->reloj[r->primero].hora, r->objetivo)) r->objetivo = r->reloj[r->primero].hora;
    for (int i = 0; i < r->cpus; i++) r->cpu[i].parada = r->cpu[i].parada_sig;
    const uint32_t n = le_caben(r, &r->cpu[0]);
    r->corrio = n != 0;
    r->limite = r->cpu[0].ciclos + n;
}

void reparto_tramo(Reparto *r, const RepartoPlaca *p, void *g, uint64_t hechos)
{
    if (r->corrio) llego(r, &r->cpu[0], hechos);
    /* Primero las que ejecutan y después las paradas, como en MAME */
    for (int paradas = 0; paradas < 2; paradas++)
        for (int i = 1; i < r->cpus; i++) {
            RepartoCpu *c = &r->cpu[i];
            uint32_t n;
            if ((c->parada != 0) != paradas || !(n = le_caben(r, c))) continue;
            if (!paradas) {
                r->corriendo = (uint8_t)i;
                r->corte = 0;
                n = p->correr(g, i, n);
            }
            llego(r, c, c->ciclos + n);
        }
    r->base = r->objetivo;
    vencer(r, p, g);
    reparto_empezar(r);
}

/* --- El encendido --- */

void reparto_encender(Reparto *r, int cpus, const uint32_t *hz, uint32_t plazo_hz)
{
    memset(r, 0, sizeof *r);
    r->cpus = cpus;
    r->plazo = REPARTO_SEGUNDO / plazo_hz;
    r->primero = -1;
    for (int i = 0; i < cpus; i++) {
        RepartoCpu *c = &r->cpu[i];
        c->as_ciclo = REPARTO_SEGUNDO / hz[i];
        while (c->as_ciclo >> c->corre >> 31) c->corre++;
        c->entre = (uint32_t)(c->as_ciclo >> c->corre);
    }
}
