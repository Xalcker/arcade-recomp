/*
 * Reloj de tiempo real uPD4990A (ver upd4990a.h). Port a C de upd1990a_device (la variante 4990A) y de lo que usa de
 * device_rtc_interface, de MAME 0.289.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 * copyright-holders: Curt Coder, hap
 * Port a C para arcade-recomp (ver PROCEDENCIA.md).
 */
#include <string.h>

#include "upd4990a.h"

enum {
    ORDEN_REGISTRO_QUIETO, ORDEN_DESPLAZAR, ORDEN_PONER_HORA, ORDEN_LEER_HORA, ORDEN_TP_64HZ, ORDEN_TP_256HZ, ORDEN_TP_2048HZ,
    ORDEN_TP_4096HZ, ORDEN_TP_1S, ORDEN_TP_10S, ORDEN_TP_30S, ORDEN_TP_60S, ORDEN_INT_SALIDA, ORDEN_INT_CORRER, ORDEN_INT_PARAR,
    ORDEN_PRUEBA
};

#define CRISTAL 32768u

static uint8_t bcd(unsigned v) { return (uint8_t)((v / 10u % 10u) << 4 | v % 10u); }
static unsigned de_bcd(uint8_t v) { return (unsigned)(v >> 4) * 10u + (v & 0x0Fu); }

static void anotar_hora(Upd4990a *u)
{
    u->cuenta[0] = bcd(u->hora.segundo);
    u->cuenta[1] = bcd(u->hora.minuto);
    u->cuenta[2] = bcd(u->hora.hora);
    u->cuenta[3] = bcd(u->hora.dia);
    u->cuenta[4] = (uint8_t)(u->hora.mes << 4 | ((u->hora.dsem - 1u) & 0x0Fu));
    u->cuenta[5] = bcd(u->hora.anio);
}

static unsigned dias_del_mes(const Upd4990aHora *h)
{
    static const uint8_t DIAS[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    if (h->mes < 1 || h->mes > 12) return 31;
    return DIAS[h->mes - 1] + (h->mes == 2 && !(h->anio % 4));
}

static void un_segundo(Upd4990a *u)
{
    Upd4990aHora *h = &u->hora;
    if (++h->segundo >= 60) {
        h->segundo = 0;
        if (++h->minuto >= 60) {
            h->minuto = 0;
            if (++h->hora >= 24) {
                h->hora = 0;
                h->dsem = (uint8_t)(h->dsem % 7u + 1u);
                if (++h->dia > dias_del_mes(h)) {
                    h->dia = 1;
                    if (++h->mes > 12) {
                        h->mes = 1;
                        h->anio = (uint8_t)((h->anio + 1u) % 100u);
                    }
                }
            }
        }
    }
    anotar_hora(u);
}

/* --- Los pulsos: cambian en base, base + hz * num / den, ... --- */

#define NUNCA UINT64_MAX
#define ATTOSEGUNDO 1000000000000000000u   /* los que tiene un segundo */

static uint64_t del_pulso(const Upd4990a *u, uint64_t base, uint64_t n, uint32_t num, uint32_t den)
{
    return base + n * u->hz * num / den;
}

#define CUANDO(u, p) ((u)->p.activo ? del_pulso((u), (u)->p.base, (u)->p.n, (u)->p.num, (u)->p.den) : NUNCA)
#define PONER(u, p, t, num_, den_) \
    ((u)->p.base = (t), (u)->p.n = 0, (u)->p.num = (num_), (u)->p.den = (den_), (u)->p.activo = 1)

/* El de prueba: cada contador avanza solo (con la salida habilitada, en cadena) */
static void paso_de_prueba(Upd4990a *u)
{
    if (u->oe) {
        u->dout = u->cuenta[5] == 0;
        for (int i = 0; i < 6; i++)
            if (++u->cuenta[i] != 0) return;
    } else {
        u->dout = 0;
        for (int i = 0; i < 6; i++) u->dout |= ++u->cuenta[i] == 0;
    }
}

/* Cada pulso se pone al recibir la orden y avanza en periodos enteros de attosegundos, como los temporizadores de MAME */
uint64_t upd4990a_siguiente_as(const Upd4990a *u, uint64_t as_unidad, uint64_t *unidades)
{
    uint64_t primero = u->t_segundo / u->hz * ATTOSEGUNDO + u->t_segundo % u->hz * as_unidad;
    *unidades = u->t_segundo;
#define MIRAR(p)                                                                                                        \
    do {                                                                                                                \
        if (!u->p.activo) break;                                                                                        \
        const uint64_t hora = u->p.base * as_unidad + u->p.n * u->p.num * (ATTOSEGUNDO / u->p.den);                     \
        if ((int64_t)(hora - primero) < 0) {                                                                            \
            primero = hora;                                                                                             \
            *unidades = CUANDO(u, p);                                                                                   \
        }                                                                                                               \
    } while (0)
    MIRAR(dout_p);
    MIRAR(tp_p);
    MIRAR(prueba_p);
#undef MIRAR
    return primero;
}

void upd4990a_hasta(Upd4990a *u, uint64_t t)
{
    for (;;) {
        const uint64_t dout = CUANDO(u, dout_p), tp = CUANDO(u, tp_p), prueba = CUANDO(u, prueba_p);
        uint64_t primero = u->t_segundo;
        if (dout < primero) primero = dout;
        if (tp < primero) primero = tp;
        if (prueba < primero) primero = prueba;
        if (primero > t) return;
        if (primero == u->t_segundo) {
            u->t_segundo += u->hz;
            if (!u->cuenta_parada) un_segundo(u);
        } else if (primero == dout) {
            u->dout_p.n++;
            u->dout ^= 1;
        } else if (primero == tp) {
            u->tp_p.n++;
            u->tp ^= 1;
        } else {
            u->prueba_p.n++;
            paso_de_prueba(u);
        }
    }
}

/* --- Las órdenes --- */

/* TIME SET: la hora que se cargó pasa al calendario, y el divisor vuelve a empezar desde la etapa 10 */
static void poner_hora(Upd4990a *u, uint64_t t)
{
    memcpy(u->cuenta, u->desp, sizeof u->cuenta);
    u->hora.segundo = (uint8_t)de_bcd(u->cuenta[0]);
    u->hora.minuto = (uint8_t)de_bcd(u->cuenta[1]);
    u->hora.hora = (uint8_t)de_bcd(u->cuenta[2]);
    u->hora.dia = (uint8_t)de_bcd(u->cuenta[3]);
    u->hora.mes = u->cuenta[4] >> 4;
    u->hora.dsem = (uint8_t)((u->cuenta[4] & 0x0Fu) + 1u);
    u->hora.anio = (uint8_t)de_bcd(u->cuenta[5]);
    const uint64_t quedan = (u->t_segundo - t) * CRISTAL / u->hz;
    u->t_segundo = t + quedan % (CRISTAL / 512u) * u->hz / CRISTAL;
    u->cuenta_parada = 0;       /* MAME lo detiene y enseguida vuelve a programar el temporizador, que así queda andando */
}

static void orden(Upd4990a *u, uint64_t t)
{
    static const uint32_t TP_HZ[4] = { 128, 512, 4096, 8192 };     /* cuántas veces por segundo cambia TP */
    static const uint32_t TP_SEG[4] = { 1, 10, 30, 60 };
    const int c = u->orden;
    if (c == ORDEN_REGISTRO_QUIETO || (c >= ORDEN_TP_64HZ && c < ORDEN_PRUEBA)) {
        u->cuenta_parada = 0;
        u->prueba = 0;
        u->prueba_p.activo = 0;
    }
    switch (c) {
    case ORDEN_REGISTRO_QUIETO:
        PONER(u, dout_p, t, 1, 2);
        PONER(u, tp_p, t, 1, 128);
        break;
    case ORDEN_DESPLAZAR:
        if (!u->prueba) u->cuenta_parada = 0;
        u->dout_p.activo = 0;
        u->dout = u->desp[0] & 1u;
        if (u->prueba) PONER(u, tp_p, t, 1, 64);
        break;
    case ORDEN_PONER_HORA:
        u->dout_p.activo = 0;
        u->dout = u->desp[0] & 1u;
        poner_hora(u, t);
        if (u->prueba) {
            u->tp_p.activo = 0;
            u->tp = 0;
        }
        break;
    case ORDEN_LEER_HORA:
        if (!u->prueba) u->cuenta_parada = 0;
        memcpy(u->desp, u->cuenta, sizeof u->cuenta);
        PONER(u, dout_p, t, 1, 2);
        if (u->prueba) PONER(u, tp_p, t, 1, 64);
        break;
    case ORDEN_TP_64HZ:
    case ORDEN_TP_256HZ:
    case ORDEN_TP_2048HZ:
    case ORDEN_TP_4096HZ:
        PONER(u, tp_p, t, 1, TP_HZ[c - ORDEN_TP_64HZ]);
        break;
    case ORDEN_TP_1S:
    case ORDEN_TP_10S:
    case ORDEN_TP_30S:
    case ORDEN_TP_60S:
        PONER(u, tp_p, t, TP_SEG[c - ORDEN_TP_1S], 2);
        break;
    case ORDEN_PRUEBA:
        u->cuenta_parada = 1;
        u->dout_p.activo = 0;
        u->prueba = 1;
        PONER(u, prueba_p, t, 1, CRISTAL / 4u);
        break;
    default:
        break;          /* las de interrupción no hacen nada, como en MAME */
    }
}

static void escribir_stb(Upd4990a *u, uint64_t t, int stb)
{
    if (!u->cs) return;
    if (!u->stb && stb) {
        if (u->c == 7) u->orden = u->desp[6];       /* modo serie: la orden es la que se desplazó */
        else u->orden = u->c;
        orden(u, t);
    }
    u->stb = (uint8_t)stb;
}

static void escribir_clk(Upd4990a *u, int clk)
{
    if (!u->cs) return;
    if (!u->clk && clk) {
        unsigned entra = u->din;
        if (u->c == 7) {                            /* el registro de la orden se desplaza siempre */
            entra = u->desp[6] & 1u;
            u->desp[6] = (uint8_t)(u->desp[6] >> 1 | u->din << 3);
        }
        if (u->orden == ORDEN_DESPLAZAR) {
            for (int i = 0; i < 6; i++) {
                u->desp[i] >>= 1;
                u->desp[i] |= (uint8_t)(i == 5 ? entra << 7 : u->desp[i + 1] << 7 & 0x80);
            }
            u->dout = u->desp[0] & 1u;
        }
    }
    u->clk = (uint8_t)clk;
}

void upd4990a_escribir(Upd4990a *u, uint64_t t, int dato, int reloj, int stb)
{
    upd4990a_hasta(u, t);
    u->din = dato != 0;
    escribir_clk(u, reloj != 0);
    escribir_stb(u, t, stb != 0);
}

int upd4990a_dout(Upd4990a *u, uint64_t t)
{
    upd4990a_hasta(u, t);
    return u->oe || u->prueba ? u->dout : 1;
}

int upd4990a_tp(Upd4990a *u, uint64_t t)
{
    upd4990a_hasta(u, t);
    return u->tp;
}

void upd4990a_iniciar(Upd4990a *u, uint32_t hz, const Upd4990aHora *hora)
{
    memset(u, 0, sizeof *u);
    u->hz = hz;
    u->hora = *hora;
    anotar_hora(u);
    u->cs = u->oe = 1;
    u->c = 7;
    u->t_segundo = hz;
}
