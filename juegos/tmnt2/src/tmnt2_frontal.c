#include <string.h>

#include "tmnt2_frontal.h"
#include "tmnt2_io.h"

/* Jugadores 1 a 3 como en ssplay de Sunset Riders (sin su tercer botón: este juego tiene dos); el 4, con T F G H. El silencio va
 * en F8 y no en la M, que aquí es un botón del jugador 2 */
const Tmnt2Tecla tmnt2_teclas[] = {
    { 0, 0x01, T2_VK_IZQ }, { 0, 0x02, T2_VK_DER }, { 0, 0x04, T2_VK_ARR }, { 0, 0x08, T2_VK_ABA },
    { 0, 0x10, 'Z' }, { 0, 0x20, 'X' }, { 0, 0x80, '1' },
    { 1, 0x01, 'J' }, { 1, 0x02, 'L' }, { 1, 0x04, 'I' }, { 1, 0x08, 'K' },
    { 1, 0x10, 'N' }, { 1, 0x20, 'M' }, { 1, 0x80, '2' },
    { 2, 0x01, T2_VK_NUM4 }, { 2, 0x02, T2_VK_NUM6 }, { 2, 0x04, T2_VK_NUM8 }, { 2, 0x08, T2_VK_NUM5 },
    { 2, 0x10, T2_VK_NUM0 }, { 2, 0x20, T2_VK_NUM_PUNTO }, { 2, 0x80, T2_VK_NUM_POR },
    { 3, 0x01, 'F' }, { 3, 0x02, 'H' }, { 3, 0x04, 'T' }, { 3, 0x08, 'G' },
    { 3, 0x10, 'V' }, { 3, 0x20, 'B' }, { 3, 0x80, '4' },
    { -1, 0x01, '5' }, { -1, 0x02, '6' }, { -1, 0x04, '7' }, { -1, 0x08, '8' },
    { 0, 0, 0 }
};

const int tmnt2_orden_tecla[T2_ORDENES] = { T2_VK_ESC, T2_VK_F5, T2_VK_F7, T2_VK_F3, 'P', T2_VK_F8 };

void tmnt2_teclado_aplicar(Tmnt2 *g, int jugadores, int start, Tmnt2TeclaFn pulsada, void *ctx)
{
    u8 puerto[4] = { 0, 0, 0, 0 }, monedas = 0;
    for (const Tmnt2Tecla *t = tmnt2_teclas; t->vk; t++) {
        if (!pulsada(ctx, t->vk)) continue;
        if (t->jugador < 0) monedas |= t->bit;
        else puerto[t->jugador] |= t->bit;
    }
    for (int j = 0; j < 4; j++) {
        u8 v = j < jugadores ? puerto[j] : 0;
        if (!start) v &= 0x7Fu;
        tmnt2_pulsar(g, j, 0xFF, 0);
        tmnt2_pulsar(g, j, v, 1);
    }
    tmnt2_pulsar_monedas(g, 0x0F, 0);
    tmnt2_pulsar_monedas(g, (u8)(monedas & ((1u << jugadores) - 1u)), 1);
}

unsigned tmnt2_teclado_ordenes(u8 antes[T2_ORDENES], Tmnt2TeclaFn pulsada, void *ctx)
{
    unsigned nuevas = 0;
    for (int i = 0; i < T2_ORDENES; i++) {
        u8 ahora = pulsada(ctx, tmnt2_orden_tecla[i]) ? 1 : 0;
        if (ahora && !antes[i]) nuevas |= 1u << i;
        antes[i] = ahora;
    }
    return nuevas;
}

void tmnt2_remuestreo_iniciar(Tmnt2Remuestreo *r, u32 frec_entrada, u32 frec_salida)
{
    memset(r, 0, sizeof *r);
    r->razon = (double)frec_entrada / (double)frec_salida;
}

void tmnt2_remuestreo_meter(Tmnt2Remuestreo *r, const int16_t *muestras, size_t n)
{
    if (n > T2_REM_CAP) { muestras += 2 * (n - T2_REM_CAP); n = T2_REM_CAP; }
    if (r->n + n > T2_REM_CAP) { r->n = 0; r->pos = 0; }
    memcpy(r->cola + 2 * r->n, muestras, n * 2 * sizeof *muestras);
    r->n += n;
}

size_t tmnt2_remuestreo_sacar(Tmnt2Remuestreo *r, int16_t *dst, size_t max)
{
    size_t salida = 0;
    while (salida < max && r->pos + 1 < (double)r->n) {
        size_t i = (size_t)r->pos;
        double f = r->pos - (double)i;
        for (int c = 0; c < 2; c++)
            dst[2 * salida + c] = (int16_t)(r->cola[2 * i + c] * (1.0 - f) + r->cola[2 * (i + 1) + c] * f);
        salida++;
        r->pos += r->razon;
    }
    size_t quita = (size_t)r->pos;
    if (quita > r->n) quita = r->n;
    memmove(r->cola, r->cola + 2 * quita, (r->n - quita) * 2 * sizeof r->cola[0]);
    r->n -= quita;
    r->pos -= (double)quita;
    return salida;
}
