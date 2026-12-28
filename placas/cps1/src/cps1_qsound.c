/*
 * La placa de sonido QSound de CPS1 (ver cps1_qsound.h).
 */
#include <stdlib.h>
#include <string.h>

#include "bus.h"
#include "cps1_es.h"
#include "cps1_juego.h"
#include "cps1_oraculo.h"
#include "cps1_qsound.h"
#include "cps1_sonido.h"

#define IRQ_HZ     250u                 /* la del Z80 */
#define MEZCLAS_HZ 50u                  /* MAME mezcla 50 veces por segundo: con una de cada cinco IRQ */
#define ENTRE_IRQS (CPS1_QS_Z80_HZ / IRQ_HZ)
#define POR_MEZCLA (IRQ_HZ / MEZCLAS_HZ)
#define BLOQUE_MAX (CPS1_AUD_HZ / MEZCLAS_HZ + 1u)
#define ACCESO     4u                   /* los ciclos de un acceso del 68000, que ya van en g->cyc */

/* Las de kabuki.cpp de MAME 0.289 */
const KabukiClave cps1_kabuki_1 = { 0x01234567, 0x54163072, 0x5151, 0x51 },
                  cps1_kabuki_2 = { 0x76543210, 0x24601357, 0x4343, 0x43 },
                  cps1_kabuki_3 = { 0x67452103, 0x75316024, 0x2222, 0x22 },
                  cps1_kabuki_4 = { 0x54321076, 0x65432107, 0x3131, 0x19 };

int cps1_qsound_crear(Cps1 *g, u32 voces)
{
    cps1_qsound_destruir(g);
    u32 tam = 1;
    while (tam < voces) tam *= 2u;      /* MAME repite la región hasta llenar la del chip */
    Cps1QSound *s = g->qs = calloc(1, sizeof *s);
    if (!s) return -1;
    s->voces = calloc(tam, 1);
    if (!s->voces) {
        cps1_qsound_destruir(g);
        return -1;
    }
    s->voces_tam = tam;
    s->rom = (QsoundRom){ s->voces, tam - 1u, s->dsp };
    cps1_qsound_encender(g);            /* sirve aunque la placa no pase por cps1_encender */
    return 0;
}

void cps1_qsound_destruir(Cps1 *g)
{
    if (g->qs) free(g->qs->voces);
    free(g->qs);
    g->qs = NULL;
}

void cps1_qsound_descifrar(Cps1 *g, const KabukiClave *clave)
{
    Cps1QSound *s = g->qs;
    memcpy(s->crudo, g->zrom, sizeof s->crudo);
    if (clave) kabuki_descifrar(clave, s->crudo, s->codigo, g->zrom, 0, CPS1_QS_FIJA);
    else memcpy(s->codigo, s->crudo, sizeof s->codigo);
}

void cps1_qsound_encender(Cps1 *g)
{
    Cps1QSound *s = g->qs;
    if (!s) return;
    memset(s, 0, offsetof(Cps1QSound, rom));
    z80_tramos_encender(&s->z);
    z80_tramos_reiniciar(&s->z, 0);
    qsound_iniciar(&s->chip);
    lofi_iniciar(&s->rs, QSOUND_HZ, CPS1_AUD_HZ);
    er5911_init_93c46(&s->ee, NULL, g->maquina->chip[0].hz / 1000u);
}

u8 *cps1_qsound_eeprom(Cps1 *g) { return g->qs ? g->qs->ee.datos : NULL; }

/* --- El chip y la mezcla --- */

/* Las muestras que MAME ha pedido en el ciclo t del Z80: la de ese instante también */
static void sacar_muestras(Cps1QSound *s, u64 t)
{
    const u64 n = plan_muestra(t, QSOUND_HZ, CPS1_QS_Z80_HZ) + 1u;
    while (s->muestras < n) {
        int16_t m[2];
        qsound_muestra(&s->chip, &s->rom, m);
        s->izq[s->muestras % CPS1_QS_ANILLO] = (float)m[0] / 32768.0f;
        s->der[s->muestras % CPS1_QS_ANILLO] = (float)m[1] / 32768.0f;
        s->muestras++;
    }
}

/* La k-ésima, a los k / 50 segundos */
static void mezclar(Cps1QSound *s, u64 k)
{
    sacar_muestras(s, k * (CPS1_QS_Z80_HZ / MEZCLAS_HZ));
    const u64 ultima = k * CPS1_AUD_HZ / MEZCLAS_HZ;
    if (ultima < s->aud_n) return;
    float bloque[2][BLOQUE_MAX];
    u32 n = (u32)(ultima + 1u - s->aud_n);
    if (n > BLOQUE_MAX) n = BLOQUE_MAX;
    memset(bloque, 0, sizeof bloque);
    lofi_mezclar(&s->rs, s->izq, CPS1_QS_ANILLO - 1u, bloque[0], s->aud_n, 1.0f, n);
    lofi_mezclar(&s->rs, s->der, CPS1_QS_ANILLO - 1u, bloque[1], s->aud_n, 1.0f, n);
    for (u32 i = 0; i < n; i++)
        for (int lado = 0; lado < 2; lado++) {
            const float v = bloque[lado][i] * 32768.0f;
            s->salida[(s->aud_n + i) % CPS1_QS_AUD_ANILLO][lado] = (int16_t)(v >= 32767.0f ? 32767 : v <= -32768.0f ? -32768 : (int)v);
        }
    s->aud_n += n;
}

size_t cps1_qsound_audio(Cps1 *g, int16_t *dst, size_t max)
{
    Cps1QSound *s = g->qs;
    if (s->aud_n - s->aud_leidas > CPS1_QS_AUD_ANILLO) s->aud_leidas = s->aud_n - CPS1_QS_AUD_ANILLO;    /* se pierde lo viejo */
    size_t n = 0;
    for (; n < max && s->aud_leidas < s->aud_n; n++, s->aud_leidas++)
        memcpy(dst + 2 * n, s->salida[s->aud_leidas % CPS1_QS_AUD_ANILLO], sizeof s->salida[0]);
    return n;
}

/* --- El Z80 --- */

/* ¿Es un código de instrucción el acceso `n` de la que está en curso? Lo son el primer byte y el que sigue a un prefijo. El último de DD CB d op,
 * no: el chip lo lee como un dato */
static int es_codigo(const Z80Paso *p, int n)
{
    const u8 b = p->leido[0];
    return p->tipo == Z80_ES_INSTRUCCION && (!n || (n == 1 && (b == 0xCB || b == 0xDD || b == 0xED || b == 0xFD)));
}

static u8 memoria(Cps1 *g, u16 a, int codigo)
{
    Cps1QSound *s = g->qs;
    if (a < CPS1_QS_FIJA) return codigo ? s->codigo[a] : g->zrom[a];
    if (a < 0xC000u) return g->zrom[0x10000u + s->banco * 0x4000u + (a - 0x8000u)];
    if (a < 0xD000u) return s->ram[0][a - 0xC000u];
    if (a >= 0xF000u) return s->ram[1][a - 0xF000u];
    if (a == 0xD007u) {
        s->est_chip++;
        sacar_muestras(s, s->z.acceso);
        return qsound_leer(&s->chip);
    }
    s->est_sin_dispositivo++;
    return 0;
}

u8 cps1_qsound_z80_leer(Cps1 *g, u16 a)
{
    Z80Tramos *z = &g->qs->z;
    int nuevo;
    const int n = z80_tramos_turno(z, &nuevo);
    if (n < 0) return 0;
    if (nuevo) z->paso.leido[n] = memoria(g, a, es_codigo(&z->paso, n));
    return z->paso.leido[n];
}

void cps1_qsound_z80_escribir(Cps1 *g, u16 a, u8 v)
{
    Cps1QSound *s = g->qs;
    int nuevo;
    if (z80_tramos_turno(&s->z, &nuevo) < 0 || !nuevo) return;
    z80_tramos_orden(&s->z, &a, &v);
    if (s->z.paso.tipo == Z80_ES_IRQ && s->z.irq) {     /* al atenderla se suelta sola */
        s->z.irq = 0;
        s->est_irq++;
    }
    if (a >= 0xC000u && a < 0xD000u) s->ram[0][a - 0xC000u] = v;
    else if (a >= 0xF000u) s->ram[1][a - 0xF000u] = v;
    else if (a >= 0xD000u && a < 0xD004u) {
        if (oraculo_activo) cps1_oraculo_audio(g, a, v, 0);
        if (a == 0xD003u) {
            const u32 banco = v & 0x0Fu;
            s->banco = (u8)(0x10000u + banco * 0x4000u < CPS1_Z80_TAM ? banco : 0u);
        } else {
            s->est_chip++;
            if (a == 0xD002u) sacar_muestras(s, s->z.acceso);
            qsound_escribir(&s->chip, a - 0xD000, v);
        }
    }
    else if (a >= CPS1_QS_FIJA) s->est_sin_dispositivo += a >= 0xD000u;       /* escribir en la ROM no hace nada */
}

/* Lleva el Z80 hasta ese ciclo suyo, con las IRQ y las mezclas que haya por el camino. Lo que vence en un ciclo pasa cuando ya se corrió hasta él */
static void correr(Cps1 *g, u64 hasta)
{
    Cps1QSound *s = g->qs;
    for (;;) {
        const u64 irq = (s->irqs + 1u) * ENTRE_IRQS, fin = irq <= hasta ? irq : hasta;
        if (fin > s->z.hasta) z80_tramos_correr(g, &s->z, s->z.hasta, (u32)(fin - s->z.hasta));
        if (irq > hasta) return;
        s->z.irq = 1;
        if (++s->irqs % POR_MEZCLA == 0) mezclar(s, s->irqs / POR_MEZCLA);
    }
}

/* --- Los cortes --- */

/* Un ciclo del 68000, en ciclos del Z80, contados hasta esa hora de MAME. Guarda lo que dura un ciclo en attosegundos enteros, y a 12 MHz cada
 * uno pierde 1/3: si cae justo en uno del Z80, ese todavía no cabe */
static u64 ciclo_z80(const Cps1 *g, u64 c)
{
    const u32 hz = g->maquina->chip[0].hz;
    const u64 entero = c * CPS1_QS_Z80_HZ / hz, resto = c * CPS1_QS_Z80_HZ % hz;
    const double atraso = (double)c * (double)(1000000000000000000ull % hz) * CPS1_QS_Z80_HZ / 1e18;        /* en 1/hz de ciclo */
    return entero && (double)resto < atraso ? entero - 1u : entero;
}

/* El último corte que hay a los `c` ciclos del 68000, en ciclos del Z80. Deja en `proximo` el primer ciclo del 68000 que ya es de otro tramo */
static u64 ultimo_corte(const Cps1 *g, u64 c, u64 *proximo)
{
    const Cps1QSound *s = g->qs;
    const ArcadePantalla *p = &g->maquina->pantalla;
    const u32 hz = g->maquina->chip[0].hz;
    /* La IRQ del Z80 (y la mezcla) */
    const u64 entre = hz / IRQ_HZ, k = c / entre;
    u64 corte = k * ENTRE_IRQS;
    *proximo = (k + 1u) * entre;
    /* El vblank, que es donde se enciende la placa; la línea 0, y el fin del vblank */
    const u64 linea = (u64)hz * p->pixeles / p->pixel_hz, cuadro = linea * p->lineas, inicio = c / cuadro * cuadro;
    const u32 en[] = { 0, p->lineas - p->vblank, p->lineas - (u32)g->maquina->alto };
    for (int i = 0; i < 3; i++) {
        const u64 t = inicio + en[i] * linea;
        if (t > c) {
            if (t < *proximo) *proximo = t;
            break;
        }
        const u64 z = t * CPS1_QS_Z80_HZ / hz;
        if (z > corte) corte = z;
        if (i == 2 && inicio + cuadro < *proximo) *proximo = inicio + cuadro;
    }
    /* Y donde el 68000 acabó de reconocer su IRQ */
    if (s->iack <= c) {
        const u64 z = ciclo_z80(g, s->iack);
        if (z > corte) corte = z;
    } else if (s->iack < *proximo) *proximo = s->iack;
    return corte;
}

void cps1_qsound_al_dia(Cps1 *g, u64 ciclo)
{
    Cps1QSound *s = g->qs;
    if (!s || ciclo < s->proximo) return;
    correr(g, ultimo_corte(g, ciclo, &s->proximo));
}

void cps1_qsound_atender(Cps1 *g, u64 fin)
{
    Cps1QSound *s = g->qs;
    if (!s) return;
    cps1_qsound_al_dia(g, fin - 1u);    /* lo que había antes de este corte */
    s->iack = fin;
    s->proximo = 0;
}

/* --- El bus del 68000 --- */

/* Cuál de las dos RAM comunes es, o -1 */
static int cual_ram(u32 a) { return a >= 0xF18000u && a < 0xF1A000u ? 0 : a >= 0xF1E000u ? 1 : -1; }

u16 cps1_qsound_leer(Cps1 *g, u32 a)
{
    Cps1QSound *s = g->qs;
    const int r = cual_ram(a);
    a &= ~1u;
    if (r >= 0) {
        cps1_qsound_al_dia(g, g->cyc - ACCESO);
        return (u16)(0xFF00u | s->ram[r][(a & 0x1FFFu) >> 1]);
    }
    if (a == CPS1_QS_J3 || a == CPS1_QS_J4) return cps1_es_leer(g, a - CPS1_ES_BASE);
    if (a == CPS1_QS_EEPROM) return (u16)er5911_do_93c46(&s->ee, g->cyc);
    if (a < 0xF10000u) return s->abierta ? (u16)(0xFF00u | s->crudo[(a & 0xFFFFu) >> 1]) : 0;
    bus_sin_dispositivo(g, a);
    return 0;
}

void cps1_qsound_escribir(Cps1 *g, u32 a, u16 dato, u16 mascara)
{
    Cps1QSound *s = g->qs;
    const int r = cual_ram(a);
    a &= ~1u;
    if (r >= 0) {
        cps1_qsound_al_dia(g, g->cyc - ACCESO);
        if (mascara & 0x00FFu) s->ram[r][(a & 0x1FFFu) >> 1] = (u8)dato;
    } else if (a == CPS1_QS_MONEDAS) {
        cps1_es_escribir(g, a - CPS1_ES_BASE, dato, mascara);
    } else if (a == CPS1_QS_EEPROM) {
        if (!(mascara & 0x00FFu)) return;
        er5911_di(&s->ee, dato & 1);
        er5911_clk(&s->ee, dato >> 6 & 1, g->cyc);
        er5911_cs(&s->ee, dato >> 7 & 1, g->cyc);
    } else {
        bus_sin_dispositivo(g, a);
    }
}
