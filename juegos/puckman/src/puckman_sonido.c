/*
 * El sonido (ver puckman_sonido.h).
 */
#include <string.h>

#include "puckman_placa.h"
#include "puckman_sonido.h"

#define MEZCLAS_HZ   50u
#define POR_MEZCLA   (PM_RELOJ / MEZCLAS_HZ)    /* ciclos del Z80 de una mezcla a la siguiente */
#define POR_MUESTRA  (PM_RELOJ / PM_WSG_HZ)     /* y de una muestra del chip a la siguiente */
#define BLOQUE       (PM_AUD_HZ / MEZCLAS_HZ)

void puckman_sonido_iniciar(Puckman *g)
{
    wsg_iniciar(&g->wsg);
    memset(g->wsg_f, 0, sizeof g->wsg_f);
    memset(g->salida, 0, sizeof g->salida);
    g->wsg_n = g->aud_n = g->aud_leidas = g->mezclas = 0;
    lofi_iniciar(&g->rs, PM_WSG_HZ, PM_AUD_HZ);
}

static void generar(Puckman *g, u64 n)
{
    for (; g->wsg_n < n; g->wsg_n++) g->wsg_f[g->wsg_n % PM_FLUJO_ANILLO] = wsg_muestra(&g->wsg, g->ondas);
}

/* La mezcla k-ésima, en el instante k / 50 s: las muestras del chip y las de la salida, hasta la de ese instante inclusive */
static void mezclar(Puckman *g, u64 k)
{
    float bloque[BLOQUE + 1u] = { 0 };
    const u32 n = (u32)(k * BLOQUE + 1u - g->aud_n);
    generar(g, k * (POR_MEZCLA / POR_MUESTRA) + 1u);
    lofi_mezclar(&g->rs, g->wsg_f, PM_FLUJO_ANILLO - 1u, bloque, g->aud_n, 1.0f, n);
    /* El chip no pasa de 360 de 384: no hay nada que recortar */
    for (u32 i = 0; i < n; i++) g->salida[(g->aud_n + i) % PM_AUD_ANILLO] = (int16_t)(bloque[i] * 32768.0f);
    g->aud_n += n;
    g->mezclas = k;
}

/* Si la mezcla y una escritura caen en el mismo ciclo, va antes la mezcla */
void puckman_sonido_hasta(Puckman *g, u64 ciclo)
{
    while ((g->mezclas + 1u) * POR_MEZCLA <= ciclo) mezclar(g, g->mezclas + 1u);
}

/* La escritura vale desde la primera muestra que no empieza antes que ella */
void puckman_sonido_escribir(Puckman *g, unsigned reg, u8 dato, u64 ciclo)
{
    puckman_sonido_hasta(g, ciclo);
    if (!wsg_cambia(&g->wsg, reg, dato)) return;
    generar(g, (ciclo + POR_MUESTRA - 1u) / POR_MUESTRA);
    wsg_escribir(&g->wsg, reg, dato);
}

void puckman_sonido_encender(Puckman *g, int encendido, u64 ciclo)
{
    puckman_sonido_hasta(g, ciclo);
    wsg_encender(&g->wsg, encendido);
}

size_t puckman_audio(Puckman *g, int16_t *muestras, size_t max)
{
    if (g->aud_n - g->aud_leidas > PM_AUD_ANILLO) g->aud_leidas = g->aud_n - PM_AUD_ANILLO;     /* se pierde lo viejo */
    size_t n = 0;
    for (; n < max && g->aud_leidas < g->aud_n; n++, g->aud_leidas++)
        muestras[2 * n] = muestras[2 * n + 1] = g->salida[g->aud_leidas % PM_AUD_ANILLO];
    return n;
}
