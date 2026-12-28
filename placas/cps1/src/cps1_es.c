/*
 * E/S de CPS1 (ver cps1_es.h).
 */
#include <string.h>

#include "cps1_es.h"
#include "cps1_sonido.h"
#include "cps1_video.h"

void cps1_es_proteger(Cps1 *g)
{
    if (!g->placa) return;
    for (int i = 0; i < g->placa->n_fijas; i++) g->rom[g->placa->fijas[i].dir] = g->placa->fijas[i].valor;
}

/* --- Entradas --- */

void cps1_pulsar(Cps1 *g, int jugador, u16 botones, int pulsado)
{
    if (jugador < 0 || jugador >= CPS1_JUGADORES) return;
    if (pulsado) g->pulsado[jugador] |= botones;
    else g->pulsado[jugador] &= (u16)~botones;
}

void cps1_pulsar_monedas(Cps1 *g, u8 monedas, int pulsado)
{
    if (pulsado) g->monedas |= monedas;
    else g->monedas &= (u8)~monedas;
}

void cps1_es_vblank(Cps1 *g)
{
    g->monedas_abiertas = g->ctl_monedas;
    g->extra_abiertas = g->ctl_extra;
}

/* Las palabras de entradas son activas en bajo */
static u16 palabra(const Cps1Placa *p, u8 v) { return (u16)(v << 8 | (p->doble ? v : 0xFF)); }

static u16 in0(const Cps1 *g)
{
    const Cps1Placa *p = g->placa;
    unsigned v = 0;
    for (int j = 0; j < 2; j++) {
        if (g->pulsado[j] & CPS1_START) v |= 0x10u << j;
        if (p->changer) {
            if (g->pulsado[j] & CPS1_B5) v |= 0x01u << j;
            if (g->pulsado[j] & CPS1_B6) v |= 0x40u << j;
            if (g->monedas & (1u << j)) v |= 0x04u << j;            /* Select */
        } else if ((g->monedas & (1u << j)) && (g->monedas_abiertas & (0x04u << j))) {
            v |= 0x01u << j;                                        /* con la entrada cerrada la moneda no se ve */
        }
    }
    if (!p->changer) {
        if (g->servicio) v |= 0x04u;
        if (g->prueba && !p->sin_prueba) v |= 0x40u;
    }
    return palabra(p, (u8)~v);
}

static u16 in1(const Cps1 *g)
{
    const int botones = g->placa->botones;
    unsigned visibles = g->placa->changer ? 0xFFu : botones ? (0x10u << botones) - 1 : 0x7Fu;
    unsigned v = (g->pulsado[0] & visibles) | (g->pulsado[1] & visibles) << 8;
    if (g->placa->extra_b3) v |= (g->pulsado[2] & CPS1_B3) << 1 | (g->pulsado[3] & CPS1_B3) << 9;
    return (u16)~v;
}

static u16 in2(const Cps1 *g)
{
    unsigned v = 0;
    for (int j = 0; j < 2; j++) v |= ((g->pulsado[j] >> 7) & 7u) << (4 * j);        /* B4, B5 y B6 */
    switch (g->placa->in2_forma) {
    case CPS1_IN2_BAJO:  return (u8)~v;
    case CPS1_IN2_ALTO:  return (u16)((u8)~v << 8 | 0xFF);
    case CPS1_IN2_DOBLE: return (u16)((u8)~v << 8 | (u8)~v);
    default:             return 0xFFFF;
    }
}

/* El jugador 3 o el 4 (j, desde 0) */
static u16 extra(const Cps1 *g, int j)
{
    const Cps1Placa *p = g->placa;
    unsigned v = g->pulsado[j] & 0x3Fu;
    if ((g->monedas & (1u << j)) && (!p->extra_cierre || (g->extra_abiertas & p->extra_abre[j - 2]))) v |= 0x40u;
    if (g->pulsado[j] & CPS1_START) v |= 0x80u;
    return (u8)~v;
}

/* --- Bus --- */

/* Si `desp` cae en una ventana del CPS-B, su desplazamiento dentro de él; si no, -1 */
static int en_cpsb(const Cps1Placa *p, u32 desp)
{
    if (desp >= p->cpsb && desp < p->cpsb + 0x40u) return (int)(desp - p->cpsb);
    if (p->cpsb_espejo && desp >= p->cpsb_espejo && desp < p->cpsb_espejo + 0x40u) return (int)(desp - p->cpsb_espejo);
    return -1;
}

static u16 cpsb_leer(const Cps1 *g, int reg)
{
    const Cps1Placa *p = g->placa;
    if (p->in2_forma != CPS1_IN2_NADA && p->cpsb + reg == p->in2) return in2(g);
    for (int k = 0; k < 2; k++)
        if (p->extra[k] && p->cpsb + (u32)reg == p->extra[k]) return extra(g, 2 + k);
    if (reg == p->id_reg) return p->id;
    if (reg == p->mul[2] || reg == p->mul[3]) {
        u32 producto = (u32)g->cps_b[p->mul[0] / 2] * g->cps_b[p->mul[1] / 2];
        return (u16)(reg == p->mul[2] ? producto : producto >> 16);
    }
    return 0xFFFF;
}

u16 cps1_es_leer(const Cps1 *g, u32 desp)
{
    const Cps1Placa *p = g->placa;
    if (!p) return 0;
    if (desp >= p->in1 && desp < p->in1 + (p->in1 ? 2u : 8u)) return in1(g);
    if (desp == p->in0) return in0(g);
    if (desp > p->in0 && desp <= p->in0 + 6u) return palabra(p, g->dip[(desp - p->in0) / 2 - 1]);
    int reg = en_cpsb(p, desp);
    if (reg >= 0) return cpsb_leer(g, reg);
    if (p->in2_forma != CPS1_IN2_NADA && desp == p->in2) return in2(g);      /* IN2 fuera del CPS-B */
    if (desp >= CPS1_ES_TAM)
        for (int k = 0; k < 2; k++)
            if (p->extra[k] == desp) return extra(g, 2 + k);
    return desp < CPS1_ES_TAM ? 0 : 0xFF;       /* en la placa QSound, el sitio de un jugador que no hay */
}

static void combinar(u16 *reg, u16 dato, u16 mascara) { *reg = (u16)((*reg & ~mascara) | (dato & mascara)); }

/* Escribir la base de la paleta hace que el CPS-B la copie en ese momento */
static void cps_a_escribir(Cps1 *g, u32 reg, u16 dato, u16 mascara)
{
    combinar(&g->cps_a[reg], dato, mascara);
    if (reg == CPSA_PALETA) cps1_video_paleta(g);
}

/* Como en MAME: el latch 1 toma el byte bajo si se accede y si no el alto; el 2, solo el bajo */
static void latch_escribir(Cps1 *g, int cual, u16 dato, u16 mascara)
{
    if (cual && !(mascara & 0x00FF)) return;
    g->latch[cual] = (u8)(mascara & 0x00FF ? dato : dato >> 8);
    cps1_sonido_latch(g, cual, g->latch[cual]);
}

void cps1_es_escribir(Cps1 *g, u32 desp, u16 dato, u16 mascara)
{
    const Cps1Placa *p = g->placa;
    if (!p) return;
    int reg = en_cpsb(p, desp);
    const Cps1VideoCfg *v = g->video;
    if (reg >= 0) {
        combinar(&g->cps_b[reg / 2], dato, mascara);
        if (p->extra_cierre && p->cpsb + (u32)reg == p->extra_cierre && (mascara & 0x00FF)) g->ctl_extra = (u8)dato;
    }
    else if (desp >= 0x30 && desp < 0x38) { if (mascara & 0xFF00) g->ctl_monedas = (u8)(dato >> 8); }
    else if (desp >= 0x100 && desp < 0x140) cps_a_escribir(g, (desp - 0x100) / 2, dato, mascara);
    else if (desp >= p->latch && desp < p->latch + 0x10u) latch_escribir(g, desp >= p->latch + 8u, dato, mascara);
    /* algunos piratas escriben los registros de vídeo en otras direcciones */
    else if (v && desp >= v->cpsa2 && desp < (u32)v->cpsa2 + v->cpsa2_tam)
        cps_a_escribir(g, (desp - v->cpsa2) / 2, dato, mascara);
    else if (v && v->capas2 && desp == v->capas2) combinar(&g->cps_b[0x14 / 2], dato, mascara);
    else if (p->extra_cierre && desp == p->extra_cierre && (mascara & 0x00FF)) g->ctl_extra = (u8)dato;     /* en la placa QSound */
}
