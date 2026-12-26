/*
 * Los dos Z80 de Double Dragon II (ver ddragon2_z80.h).
 */
#include "ddragon2_z80.h"

static DdZ80 *cual(Dd *g, int cpu) { return cpu == DD_SEGUNDA ? &g->sub.z : &g->son.z; }

static Dd *la_placa(DdZ80 *z) { return (Dd *)((char *)z - (z->es_sonido ? offsetof(Dd, son.z) : offsetof(Dd, sub.z))); }

u8 ddragon2_ajeno(DdZ80 *z, u16 a)
{
    z->ajenos++;
    z->ult_ajeno = a;
    return 0;
}

/* --- El bus --- */

/* Si en este acceso le cambió algo a alguien, su tramo termina ahí */
static void cortar(DdZ80 *z, const Dd *g)
{
    if (reparto_cortado(&g->rep)) z80_tramos_cortar(&z->t);
}

uint8_t z80_read(DdZ80 *z, uint16_t a)
{
    int nuevo;
    const int n = z80_tramos_turno(&z->t, &nuevo);
    if (n < 0) return 0;
    if (nuevo) {
        Dd *g = la_placa(z);
        reparto_acceso(&g->rep, z->t.acceso);
        z->t.paso.leido[n] = z->es_sonido ? ddragon2_sonido_leer(g, a) : ddragon2_segunda_leer(g, a);
        cortar(z, g);
    }
    return z->t.paso.leido[n];
}

void z80_write(DdZ80 *z, uint16_t a, uint8_t v)
{
    int nuevo;
    if (z80_tramos_turno(&z->t, &nuevo) < 0 || !nuevo) return;
    Dd *g = la_placa(z);
    z80_tramos_orden(&z->t, &a, &v);
    reparto_acceso(&g->rep, z->t.acceso);
    if (z->es_sonido) ddragon2_sonido_escribir(g, a, v);
    else ddragon2_segunda_escribir(g, a, v);
    cortar(z, g);
}

/* Ninguno de los dos tiene nada en sus puertos */
uint8_t z80_in(DdZ80 *z, uint16_t puerto) { return ddragon2_ajeno(z, puerto); }

void z80_out(DdZ80 *z, uint16_t puerto, uint8_t v)
{
    (void)v;
    ddragon2_ajeno(z, puerto);
}

/* --- Lo que pide la placa --- */

void ddragon2_z80_encender(Dd *g, int cpu)
{
    DdZ80 *z = cual(g, cpu);
    z->es_sonido = cpu == DD_DEL_SONIDO;
    z80_tramos_encender(&z->t);
    ddragon2_z80_reiniciar(g, cpu);
}

void ddragon2_z80_reiniciar(Dd *g, int cpu) { z80_tramos_reiniciar(&cual(g, cpu)->t, g->rep.cpu[cpu].ciclos); }

u32 ddragon2_z80_correr(Dd *g, int cpu, u32 ciclos)
{
    DdZ80 *z = cual(g, cpu);
    return z80_tramos_correr(z, &z->t, g->rep.cpu[cpu].ciclos, ciclos);
}
