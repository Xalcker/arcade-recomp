/*
 * Un juego de mentira para probar `frontal` sin ROM: la «placa» es un contador de cuadros y unos acumuladores de lo pulsado, la
 * imagen es mitad roja y mitad azul y la memoria no volátil cuenta los encendidos. Al salir escribe lo que contó. Tiene una
 * opción al momento (imagen ancha, con un margen verde a cada lado), otra que se aplica al reiniciar (el nivel, guardado en la
 * memoria no volátil), interruptor de prueba y un fallo fatal que provoca el botón 4 del jugador 4. Tiene cuatro sets: tres con su
 * máquina y sus botones, y uno con interruptores DIP.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arcade_juego.h"

#define ANCHO 64
#define ALTO  48
#define MARGEN 8

typedef struct {
    long contador;                  /* cuadros desde el último reinicio */
    unsigned b1_j1, izq_j2, moneda_j1, reinicios;
    unsigned b6_j1;
} Estado;

typedef struct {
    Estado e;
    uint8_t nv[4];                  /* nv[0]: encendidos */
    uint32_t pixeles[(ANCHO + 2 * MARGEN) * ALTO];
    size_t muestras;                /* audio pendiente */
    int ancha, prueba, rota;
    uint8_t dip[2];
} Maquina;

static void *abrir(const char *roms, const char *set, int interprete, char *err, size_t errn)
{
    (void)roms;
    (void)set;                      /* un set que no está en la tabla no llega aquí */
    (void)interprete;
    Maquina *m = calloc(1, sizeof *m);
    if (!m) { snprintf(err, errn, "sin memoria"); return NULL; }
    m->dip[0] = 0xFF;
    m->dip[1] = 0x0F;
    return m;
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
    if (e->jugador[3] & ARCADE_B4) m->rota = 1;
    if (e->jugador[0] & ARCADE_B1) m->e.b1_j1++;
    if (e->jugador[0] & ARCADE_B6) m->e.b6_j1++;
    if (e->jugador[1] & ARCADE_IZQ) m->e.izq_j2++;
    if (e->monedas & 1) m->e.moneda_j1++;
    m->muestras += 800;
    /* la memoria no volátil cambia en el primer cuadro, como cuando un juego escribe su EEPROM */
    if (m->e.contador == 1) m->nv[1] = m->nv[0];
}

static const uint32_t *imagen(void *p)
{
    Maquina *m = p;
    int margen = m->ancha ? MARGEN : 0, w = ANCHO + 2 * margen;
    for (int i = 0; i < w * ALTO; i++) {
        int x = i % w - margen;
        m->pixeles[i] = x < 0 || x >= ANCHO ? 0x00FF00u : x < ANCHO / 2 ? 0xFF0000u : 0x0000FFu;
    }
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
    snprintf(dst, n,
             "contador=%ld b1_j1=%u b6_j1=%u izq_j2=%u moneda_j1=%u reinicios=%u encendidos=%u ancha=%d nivel=%u prueba=%d dip1=%u dip2=%u",
             m->e.contador, m->e.b1_j1, m->e.b6_j1, m->e.izq_j2, m->e.moneda_j1, m->e.reinicios, m->nv[0], m->ancha, m->nv[2],
             m->prueba, m->dip[0], m->dip[1]);
}

static int ancho_actual(const void *p) { return ANCHO + (((const Maquina *)p)->ancha ? 2 * MARGEN : 0); }

static int paginas(void *m, const ArcadePagina **p)
{
    static const char *const no_si[] = { "No", "Sí" }, *const niveles[] = { "1", "2", "3" };
    static const ArcadeOpcion suelta[] = { { "ancho", "Panorámico", no_si, 2, NULL } };
    static const ArcadeOpcion ajustes[] = { { "nivel", "Nivel", niveles, 3, NULL } };
    static const ArcadePagina todas[] = {
        { NULL, NULL, NULL, 0, 1, suelta },
        { "Ajustes", "Se aplican al reiniciar", NULL, 1, 1, ajustes },
    };
    (void)m;
    *p = todas;
    return 2;
}

static int opcion(const void *p, int pagina, int i)
{
    const Maquina *m = p;
    (void)i;
    return pagina ? m->nv[2] : m->ancha;
}

static void poner(void *p, int pagina, int i, int valor)
{
    Maquina *m = p;
    (void)i;
    if (pagina) m->nv[2] = (uint8_t)valor;
    else m->ancha = valor;
}

static int servicio(void *p)
{
    Maquina *m = p;
    m->prueba = !m->prueba;
    return m->prueba;
}

static uint8_t *interruptor(void *p, int banco) { return &((Maquina *)p)->dip[banco]; }

static const char *error(const void *p) { return ((const Maquina *)p)->rota ? "fallo de prueba" : NULL; }

static const ArcadeMaquina maquina = {
    .chip = { { "maincpu", "Contador", 60 } }, .ancho = ANCHO, .alto = ALTO, .audio_hz = 48000,
    .pantalla = { 60, 1, 1, 0, 0 },
};
/* El de dos botones tiene otra máquina: la ventana usa la del set que abre */
static const ArcadeMaquina otra_maquina = {
    .chip = { { "maincpu", "Contador", 60 } }, .ancho = ANCHO, .alto = ALTO / 2, .audio_hz = 24000,
    .pantalla = { 30, 1, 1, 0, 0 },
};
/* Y el que no tiene botones lleva la pantalla de pie */
static const ArcadeMaquina maquina_de_pie = {
    .chip = { { "maincpu", "Contador", 60 } }, .ancho = ANCHO, .alto = ALTO, .rotacion = 90, .audio_hz = 48000,
    .pantalla = { 60, 1, 1, 0, 0 },
};
static const ArcadeSet filas[] = {
    GAME_SIN_ROMS("2026", prueba,  NULL,     maquina,      4, 6, 0, "Nadie", "Juego de prueba"),
    GAME_SIN_ROMS("2026", prueba_dip, "prueba", maquina,   4, 6, 0, "Nadie", "Juego de prueba (con interruptores)"),
    GAME_SIN_ROMS("2026", prueba3, "prueba", maquina_de_pie, 2, 0, 0, "Nadie", "Juego de prueba (de pie, sin botones)"),
    GAME_SIN_ROMS("2026", prueba2, "prueba", otra_maquina, 4, 2, 0, "Nadie", "Juego de prueba (2 botones)"),
};

/* Cuánto da cada moneda lo dicen los mismos bits de dos maneras, según el modo, como en Snow Bros */
static const char *const vidas[] = { "1", "3", "5" }, *const modos[] = { "Normal", "Generoso" };
static const char *const tacano[] = { "2 mon = 1 créd", "1 mon = 1 créd" }, *const generoso[] = { "1 mon = 2 créd", "1 mon = 6 créd" };
static const uint8_t b_vidas[] = { 0x00, 0x03, 0x01 }, b_modos[] = { 0x80, 0x00 }, b_monedas[] = { 0x00, 0x0F };
static const ArcadeDip interruptores[] = {
    { "vidas", "Vidas", 0, 0x03, 0x03, 0, 0, 0, 3, vidas, b_vidas },
    { "modo", "Modo", 0, 0x80, 0x80, 0, 0, 0, 2, modos, b_modos },
    { "monedas", "Monedas", 1, 0x0F, 0x0F, 0, 0x80, 0x80, 2, tacano, b_monedas },
    { "monedas", "Monedas", 1, 0x0F, 0x0F, 0, 0x80, 0x00, 2, generoso, b_monedas },
};
static const ArcadeDips dips[] = { { "otro prueba_dip", interruptores, 4 } };
static const char *const bancos[] = { "DSW1", "DSW2" };
static const ArcadeSets tabla = { "juego_prueba", filas, 4, NULL, 0, bancos, 2, dips, 1 };

const ArcadeJuego arcade_juego = {
    &tabla, "prueba", abrir, cerrar, recompilado, encender, reiniciar, cuadro, imagen, audio,
    estado_tam, estado_guardar, estado_cargar, nv, resumen,
    ancho_actual, paginas, opcion, poner, servicio, error, NULL, NULL, interruptor,
};
