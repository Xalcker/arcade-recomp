/*
 * QSound de Capcom (ver qsound.h). Port a C de src/devices/sound/qsoundhle.cpp de MAME 0.289 (ver PROCEDENCIA.md).
 *
 * BSD-3-Clause
 * copyright-holders: superctr, Valley Bell (qsoundhle.cpp)
 *
 * Redistribution and use in source and binary forms, with or without modification, are permitted provided that the following
 * conditions are met:
 * 1. Redistributions of source code must retain the above copyright notice, this list of conditions and the following
 *    disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright notice, this list of conditions and the following
 *    disclaimer in the documentation and/or other materials provided with the distribution.
 * 3. Neither the name of the copyright holder nor the names of its contributors may be used to endorse or promote products
 *    derived from this software without specific prior written permission.
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES,
 * INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF
 * USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED
 * OF THE POSSIBILITY OF SUCH DAMAGE.
 */
#include <stdlib.h>
#include <string.h>

#include "qsound.h"

/* Las rutinas del DSP, por su dirección */
enum {
    PREPARA_1 = 0x288, PREPARA_2 = 0x61A,       /* al encender, 0: la primera */
    FILTRO_1  = 0x039, FILTRO_2  = 0x04F,
    SUENA_1   = 0x314, SUENA_2   = 0x6B2
};

/* Las tablas de su ROM, en palabras */
#define T_LUGAR         0x110u
#define T_ADPCM         0x9DCu
#define T_FILTRO        0xD53u          /* cinco de 95 */
#define LUGAR_MOJADO    98u             /* detrás de la del sonido directo, la del filtrado */
#define LUGAR_DERECHA   196u
#define ECO_BASE_1      0x554
#define ECO_BASE_2      0x53C

/* Las cuentas del DSP dan la vuelta a los 32 bits */
static int32_t suma(int32_t a, int32_t b) { return (int32_t)((uint32_t)a + (uint32_t)b); }
static int32_t resta(int32_t a, int32_t b) { return (int32_t)((uint32_t)a - (uint32_t)b); }
static int32_t izq(int32_t a, int n) { return (int32_t)((uint32_t)a << n); }
static int32_t limita(int32_t v, int32_t min, int32_t max) { return v < min ? min : v > max ? max : v; }

static uint16_t del_dsp(const QsoundRom *rom, uint32_t a)
{
    a = (a & 0xFFFu) * 2u;
    return (uint16_t)(rom->dsp[a] | rom->dsp[a + 1] << 8);
}

/* Las muestras son de 8 bits: los 8 de abajo del DSP van a tierra */
static int16_t de_la_rom(const QsoundRom *rom, uint16_t banco, uint16_t dir)
{
    return (int16_t)(rom->muestras[((uint32_t)(banco & 0x7FFFu) << 16 | dir) & rom->mascara] << 8);
}

void qsound_iniciar(Qsound *q) { memset(q, 0, sizeof *q); }

/* --- Los registros --- */

static void guardar(Qsound *q, unsigned r, uint16_t v)
{
    if (r < 0x80) {
        QsoundVoz *z = &q->voz[r >> 3];
        switch (r & 7) {
        case 0: q->voz[((r >> 3) + 1) % QSOUND_VOCES].banco = v; break;         /* el banco es el de la voz siguiente */
        case 1: z->dir = (int16_t)v; break;
        case 2: z->paso = v; break;
        case 3: z->fase = v; break;
        case 4: z->repite = (int16_t)v; break;
        case 5: z->fin = (int16_t)v; break;
        case 6: z->volumen = (int16_t)v; break;
        default: break;
        }
    }
    else if (r < 0x93) q->lugar[r - 0x80] = v;
    else if (r == 0x93) q->eco.realimenta = (int16_t)v;
    else if (r >= 0xBA && r < 0xCA) q->voz[r - 0xBA].eco = (int16_t)v;
    else if (r >= 0xCA && r < 0xD6) {
        QsoundAdpcm *z = &q->adpcm[(r - 0xCA) >> 2];
        switch ((r - 0xCA) & 3) {
        case 0: z->inicio = v; break;
        case 1: z->fin = v; break;
        case 2: z->banco = v; break;
        default: z->volumen = (int16_t)v; break;
        }
    }
    else if (r >= 0xD6 && r < 0xD9) q->adpcm[r - 0xD6].arranca = v;
    else if (r == 0xD9) q->eco.fin = v;
    else if (r >= 0xDA && r < 0xDE) (r & 1 ? q->filtro_seco : q->filtro)[(r - 0xDA) >> 1].tabla = v;
    else if (r >= 0xDE && r < 0xE2) (r & 1 ? q->seco : q->mojado)[(r - 0xDE) >> 1].retardo = (int16_t)v;
    else if (r == 0xE2) q->mueve_retardos = v;
    else if (r == 0xE3) q->sigue = v;
    else if (r >= 0xE4 && r < 0xE8) (r & 1 ? q->seco : q->mojado)[(r - 0xE4) >> 1].volumen = (int16_t)v;
}

void qsound_escribir(Qsound *q, int lugar, uint8_t v)
{
    if (lugar == 0) q->dato = (uint16_t)((q->dato & 0x00FF) | v << 8);
    else if (lugar == 1) q->dato = (uint16_t)((q->dato & 0xFF00) | v);
    else if (lugar == 2) {
        guardar(q, v, q->dato);
        q->listo = 0;
    }
}

/* --- Las rutinas --- */

/* Está ocupado cuatro muestras, contando la del filtro */
static void preparar(Qsound *q)
{
    if (q->cuenta) {
        if (q->cuenta == 1) q->cuenta = 2;
        else {
            q->cuenta = 0;
            q->estado = q->sigue;
        }
        return;
    }
    memset(q->voz, 0, sizeof q->voz);
    memset(q->adpcm, 0, sizeof q->adpcm);
    memset(q->filtro, 0, sizeof q->filtro);
    memset(q->filtro_seco, 0, sizeof q->filtro_seco);
    memset(q->mojado, 0, sizeof q->mojado);
    memset(q->seco, 0, sizeof q->seco);
    memset(&q->eco, 0, sizeof q->eco);
    for (int i = 0; i < QSOUND_TODAS; i++) {
        q->lugar[i] = T_LUGAR + 0x10u;
        q->da[i] = 0;
    }
    for (int i = 0; i < QSOUND_VOCES; i++) q->voz[i].banco = 0x8000;
    for (int i = 0; i < QSOUND_ADPCM; i++) q->adpcm[i].banco = 0x8000;
    if (q->estado != PREPARA_2) {
        q->seco[0].retardo = 46;
        q->seco[1].retardo = 48;
        q->filtro[0].tabla = T_FILTRO + 95u;
        q->filtro[1].tabla = T_FILTRO + 2u * 95u;
        q->eco.fin = ECO_BASE_1 + 6;
        q->sigue = FILTRO_1;
    } else {
        q->mojado[0].retardo = 1;
        q->filtro[0].tabla = q->filtro_seco[0].tabla = 0xF73;
        q->filtro[1].tabla = q->filtro_seco[1].tabla = 0xFA4;
        q->eco.fin = ECO_BASE_2 + 6;
        q->sigue = FILTRO_2;
    }
    for (int i = 0; i < 2; i++) q->mojado[i].volumen = q->seco[i].volumen = 0x3FFF;
    q->mueve_retardos = 1;
    q->listo = 0;
    q->cuenta = 1;
}

static void tomar_filtro(QsoundFiltro *f, const QsoundRom *rom, int tomas)
{
    f->pos = 0;
    f->tomas = tomas;
    for (int i = 0; i < tomas; i++) f->coef[i] = (int16_t)del_dsp(rom, (uint32_t)f->tabla + (uint32_t)i);
}

static void tomar_filtros(Qsound *q, const QsoundRom *rom)
{
    const int dos = q->estado == FILTRO_2;
    for (int i = 0; i < 2; i++) {
        tomar_filtro(&q->filtro[i], rom, dos ? 45 : 95);
        if (dos) tomar_filtro(&q->filtro_seco[i], rom, 44);
    }
    q->estado = q->sigue = dos ? SUENA_2 : SUENA_1;
}

static int16_t voz(QsoundVoz *z, const QsoundRom *rom, int32_t *eco)
{
    const int16_t da = (int16_t)((z->volumen * de_la_rom(rom, z->banco, (uint16_t)z->dir)) >> 14);
    *eco = suma(*eco, izq(da * z->eco, 2));
    int32_t va = suma(z->paso, izq(z->dir, 12) | z->fase >> 4);
    if (va >> 12 >= z->fin) va = resta(va, izq(z->repite, 12));
    va = limita(va, -0x8000000, 0x7FFFFFF);
    z->dir = (int16_t)(va >> 12);
    z->fase = (uint16_t)izq(va, 4);
    return da;
}

/* De las tres ADPCM se mueve una por muestra, así que van a un tercio de la frecuencia. El volumen solo se toma al arrancar */
static int16_t adpcm(QsoundAdpcm *z, const QsoundRom *rom, int16_t antes, int segundo)
{
    int paso;
    if (!segundo) {
        if (z->dir == z->fin) z->volumen_ahora = 0;
        if (z->arranca) {
            antes = 0;
            z->arranca = 0;
            z->tam_paso = 10;
            z->volumen_ahora = z->volumen;
            z->dir = z->inicio;
        }
        paso = de_la_rom(rom, z->banco, z->dir) >> 12;
    } else {
        paso = (int16_t)(uint16_t)(de_la_rom(rom, z->banco, z->dir++) << 4) >> 12;
    }
    int32_t cambio = ((1 + abs(paso * 2)) * z->tam_paso) >> 1;
    if (paso <= 0) cambio = -cambio;
    cambio = limita(cambio + antes, -32768, 32767);
    z->tam_paso = (int16_t)limita((int16_t)((del_dsp(rom, (uint32_t)((int)T_ADPCM + 8 + paso)) * z->tam_paso) >> 6), 1, 2000);
    return (int16_t)((cambio * z->volumen_ahora) >> 16);
}

/* El eco sale de promediar dos muestras seguidas de su línea */
static int16_t eco(QsoundEco *e, int32_t entra)
{
    const int32_t vieja = e->linea[e->pos], sale = (vieja + e->ultima) >> 1;
    e->ultima = (int16_t)vieja;
    e->linea[e->pos++] = (int16_t)(suma(entra, izq(sale * e->realimenta, 2)) >> 16);
    if (e->pos >= e->largo) e->pos = 0;
    return (int16_t)sale;
}

static int32_t filtrar(QsoundFiltro *f, int16_t entra)
{
    const int otras = f->tomas - 1;
    int32_t sale = 0;
    for (int i = 0; i < otras; i++) {
        sale = resta(sale, izq(f->coef[i] * f->linea[f->pos++], 2));
        if (f->pos >= otras) f->pos = 0;
    }
    sale = resta(sale, izq(f->coef[otras] * entra, 2));
    f->linea[f->pos++] = entra;
    if (f->pos >= otras) f->pos = 0;
    return sale;
}

static int32_t retardar(QsoundRetardo *r, int32_t entra)
{
    r->linea[r->escribe++] = (int16_t)(entra >> 16);
    if (r->escribe >= 51) r->escribe = 0;
    const int32_t sale = r->linea[r->lee++] * r->volumen;
    if (r->lee >= 51) r->lee = 0;
    return sale;
}

static void mover_retardo(QsoundRetardo *r)
{
    const int lee = (r->escribe - r->retardo) % 51;
    r->lee = (int16_t)(lee < 0 ? lee + 51 : lee);
}

static void sonar(Qsound *q, const QsoundRom *rom)
{
    const int dos = q->estado == SUENA_2;
    q->listo = 0x80;
    q->eco.largo = (int16_t)limita((int16_t)(q->eco.fin - (dos ? ECO_BASE_2 : ECO_BASE_1)), 0, 1024);

    int32_t al_eco = 0;
    for (int i = 0; i < QSOUND_VOCES; i++) q->da[i] = voz(&q->voz[i], rom, &al_eco);
    const int cual = q->cuenta % QSOUND_ADPCM;
    q->da[QSOUND_VOCES + cual] = adpcm(&q->adpcm[cual], rom, q->da[QSOUND_VOCES + cual], q->cuenta / 3);
    const int32_t del_eco = izq(eco(&q->eco, al_eco), 14);

    for (int lado = 0; lado < 2; lado++) {
        /* El eco va sin filtrar a la izquierda y filtrado a la derecha */
        int32_t mojado = lado ? del_eco : 0, seco = lado ? 0 : del_eco;
        for (int i = 0; i < QSOUND_TODAS; i++) {
            const uint32_t t = (uint16_t)(q->lugar[i] + (lado ? LUGAR_DERECHA : 0u));
            seco = resta(seco, q->da[i] * (int16_t)del_dsp(rom, t));
            mojado = resta(mojado, q->da[i] * (int16_t)del_dsp(rom, t + LUGAR_MOJADO));
        }
        seco = izq(limita(seco, -0x1FFFFFFF, 0x1FFFFFFF), 2);
        mojado = izq(limita(mojado, -0x1FFFFFFF, 0x1FFFFFFF), 2);
        mojado = filtrar(&q->filtro[lado], (int16_t)(mojado >> 16));
        if (dos) seco = filtrar(&q->filtro_seco[lado], (int16_t)(seco >> 16));

        int32_t sale = retardar(&q->mojado[lado], mojado);
        sale = suma(sale, retardar(&q->seco[lado], seco));
        sale = (int32_t)((uint32_t)suma(sale, 0x2000) & ~0x3FFFu);
        q->sale[lado] = (int16_t)limita(sale >> 14, -0x7FFF, 0x7FFF);
        if (q->mueve_retardos) {
            mover_retardo(&q->mojado[lado]);
            mover_retardo(&q->seco[lado]);
        }
    }
    q->mueve_retardos = 0;

    /* Cambia de rutina cada seis muestras */
    if (++q->cuenta > 5) {
        q->cuenta = 0;
        q->estado = q->sigue;
    }
}

void qsound_muestra(Qsound *q, const QsoundRom *rom, int16_t m[2])
{
    switch (q->estado) {
    case FILTRO_1: case FILTRO_2: tomar_filtros(q, rom); break;
    case SUENA_1: case SUENA_2:   sonar(q, rom); break;
    default:                      preparar(q); break;
    }
    m[0] = q->sale[0];
    m[1] = q->sale[1];
}
