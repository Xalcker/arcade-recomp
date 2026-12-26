/*
 * El sonido de una placa con el generador de Namco (ver wsg_salida.h).
 */
#include <string.h>

#include "wsg_salida.h"

#define MEZCLAS_HZ  50u
#define POR_MUESTRA 16u                         /* ciclos de la placa de una muestra del chip a la siguiente */
#define BLOQUE      (WSG_SALIDA_HZ / MEZCLAS_HZ)

void wsg_salida_iniciar(WsgSalida *s, uint32_t reloj)
{
    memset(s, 0, sizeof *s);
    s->reloj = reloj;
    wsg_iniciar(&s->wsg);
    lofi_iniciar(&s->rs, reloj / POR_MUESTRA, WSG_SALIDA_HZ);
}

static void generar(WsgSalida *s, const uint8_t *ondas, uint64_t n)
{
    for (; s->n < n; s->n++) s->flujo[s->n % WSG_FLUJO_ANILLO] = wsg_muestra(&s->wsg, ondas);
}

/* La mezcla k-ésima, en el instante k / 50 s: las muestras del chip y las de la salida, hasta la de ese instante inclusive */
static void mezclar(WsgSalida *s, const uint8_t *ondas, uint64_t k)
{
    float bloque[BLOQUE + 1u] = { 0 };
    const uint32_t n = (uint32_t)(k * BLOQUE + 1u - s->hechas);
    generar(s, ondas, k * (s->reloj / MEZCLAS_HZ / POR_MUESTRA) + 1u);
    lofi_mezclar(&s->rs, s->flujo, WSG_FLUJO_ANILLO - 1u, bloque, s->hechas, 1.0f, n);
    /* El chip no pasa de 360 de 384: no hay nada que recortar */
    for (uint32_t i = 0; i < n; i++) s->salida[(s->hechas + i) % WSG_SALIDA_ANILLO] = (int16_t)(bloque[i] * 32768.0f);
    s->hechas += n;
    s->mezclas = k;
}

/* Si la mezcla y una escritura caen en el mismo ciclo, va antes la mezcla. Sin iniciar no suena nada: el recompilador prueba subrutinas en
 * una placa sin encender */
void wsg_salida_hasta(WsgSalida *s, const uint8_t *ondas, uint64_t ciclo)
{
    if (!s->reloj) return;
    while ((s->mezclas + 1u) * (s->reloj / MEZCLAS_HZ) <= ciclo) mezclar(s, ondas, s->mezclas + 1u);
}

/* La escritura vale desde la primera muestra que no empieza antes que ella */
void wsg_salida_escribir(WsgSalida *s, const uint8_t *ondas, unsigned reg, uint8_t dato, uint64_t ciclo)
{
    wsg_salida_hasta(s, ondas, ciclo);
    if (!wsg_cambia(&s->wsg, reg, dato)) return;
    generar(s, ondas, (ciclo + POR_MUESTRA - 1u) / POR_MUESTRA);
    wsg_escribir(&s->wsg, reg, dato);
}

void wsg_salida_encender(WsgSalida *s, const uint8_t *ondas, int encendido, uint64_t ciclo)
{
    wsg_salida_hasta(s, ondas, ciclo);
    wsg_encender(&s->wsg, encendido);
}

size_t wsg_salida_leer(WsgSalida *s, int16_t *muestras, size_t max)
{
    if (s->hechas - s->leidas > WSG_SALIDA_ANILLO) s->leidas = s->hechas - WSG_SALIDA_ANILLO;     /* se pierde lo viejo */
    size_t n = 0;
    for (; n < max && s->leidas < s->hechas; n++, s->leidas++)
        muestras[2 * n] = muestras[2 * n + 1] = s->salida[s->leidas % WSG_SALIDA_ANILLO];
    return n;
}
