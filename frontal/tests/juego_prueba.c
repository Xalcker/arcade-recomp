/*
 * Un juego de mentira para probar `frontal` sin ROM: la «placa» es un contador de cuadros y unos acumuladores de lo pulsado, la
 * imagen es mitad roja y mitad azul y la memoria no volátil cuenta los encendidos. Al salir escribe lo que contó.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arcade_juego.h"

#define ANCHO 64
#define ALTO  48

typedef struct {
    long contador;                  /* cuadros desde el último reinicio */
    unsigned b1_j1, izq_j2, moneda_j1, reinicios;
} Estado;

typedef struct {
    Estado e;
    uint8_t nv[4];                  /* nv[0]: encendidos */
    uint32_t pixeles[ANCHO * ALTO];
    size_t muestras;                /* audio pendiente */
} Maquina;

static void *abrir(const char *roms, const char *set, int interprete, char *err, size_t errn)
{
    (void)roms;
    (void)interprete;
    if (strcmp(set, "prueba")) { snprintf(err, errn, "set desconocido: %s", set); return NULL; }
    return calloc(1, sizeof(Maquina));
}

static void cerrar(void *m) { free(m); }
static int recompilado(const void *m) { (void)m; return 0; }

static void encender(void *p, const uint8_t *nv, size_t n)
{
    Maquina *m = p;
    if (nv && n == sizeof m->nv) memcpy(m->nv, nv, n);
    m->nv[0]++;                     /* cambia tras leerla: `frontal` la guarda al salir */
}

static void reiniciar(void *p)
{
    Maquina *m = p;
    m->e.contador = 0;
    m->e.reinicios++;
}

static void cuadro(void *p, const ArcadeEntradas *e)
{
    Maquina *m = p;
    m->e.contador++;
    if (e->jugador[0] & ARCADE_B1) m->e.b1_j1++;
    if (e->jugador[1] & ARCADE_IZQ) m->e.izq_j2++;
    if (e->monedas & 1) m->e.moneda_j1++;
    m->muestras += 800;
    /* la memoria no volátil cambia en el primer cuadro, como cuando un juego escribe su EEPROM */
    if (m->e.contador == 1) m->nv[1] = m->nv[0];
}

static const uint32_t *imagen(void *p)
{
    Maquina *m = p;
    for (int i = 0; i < ANCHO * ALTO; i++) m->pixeles[i] = i % ANCHO < ANCHO / 2 ? 0xFF0000u : 0x0000FFu;
    return m->pixeles;
}

static size_t audio(void *p, int16_t *dst, size_t max)
{
    Maquina *m = p;
    size_t n = m->muestras < max ? m->muestras : max;
    memset(dst, 0, n * 2 * sizeof *dst);
    m->muestras -= n;
    return n;
}

static size_t estado_tam(const void *m) { (void)m; return sizeof(Estado); }

static size_t estado_guardar(const void *p, uint8_t *dst, size_t n)
{
    const Maquina *m = p;
    if (n < sizeof m->e) return 0;
    memcpy(dst, &m->e, sizeof m->e);
    return sizeof m->e;
}

static int estado_cargar(void *p, const uint8_t *src, size_t n, char *err, size_t errn)
{
    Maquina *m = p;
    if (n != sizeof m->e) { snprintf(err, errn, "no es un estado guardado"); return 1; }
    memcpy(&m->e, src, n);
    return 0;
}

static size_t nv(const void *p, uint8_t *dst, size_t max)
{
    const Maquina *m = p;
    if (max < sizeof m->nv) return 0;
    memcpy(dst, m->nv, sizeof m->nv);
    return sizeof m->nv;
}

static void resumen(const void *p, char *dst, size_t n)
{
    const Maquina *m = p;
    snprintf(dst, n, "contador=%ld b1_j1=%u izq_j2=%u moneda_j1=%u reinicios=%u encendidos=%u", m->e.contador, m->e.b1_j1,
             m->e.izq_j2, m->e.moneda_j1, m->e.reinicios, m->nv[0]);
}

const ArcadeJuego arcade_juego = {
    "juego_prueba", "prueba", ANCHO, ALTO, 60.0, 48000,
    abrir, cerrar, recompilado, encender, reiniciar, cuadro, imagen, audio,
    estado_tam, estado_guardar, estado_cargar, nv, resumen
};
