/*
 * El generador de sonido de Namco (ver namco_wsg.h).
 */
#include <string.h>

#include "namco_wsg.h"

void wsg_iniciar(NamcoWsg *w) { memset(w, 0, sizeof *w); }

int wsg_cambia(const NamcoWsg *w, unsigned reg, uint8_t dato) { return w->reg[reg % WSG_REGISTROS] != (dato & 0x0F); }

void wsg_escribir(NamcoWsg *w, unsigned reg, uint8_t dato) { w->reg[reg % WSG_REGISTROS] = dato & 0x0F; }

void wsg_encender(NamcoWsg *w, int encendido) { w->encendido = !!encendido; }

/* Los registros de una voz van de cinco en cinco. Solo la 0 tiene la cifra baja: en las otras, ese sitio es el volumen de la anterior */
static uint32_t frecuencia(const NamcoWsg *w, int voz)
{
    const uint8_t *r = w->reg + 0x10 + 5 * voz;
    return (uint32_t)(voz ? 0 : r[0]) | (uint32_t)r[1] << 4 | (uint32_t)r[2] << 8 | (uint32_t)r[3] << 12 | (uint32_t)r[4] << 16;
}

float wsg_muestra(NamcoWsg *w, const uint8_t ondas[WSG_ONDAS])
{
    float suma = 0;
    if (!w->encendido) return 0;
    for (int voz = 0; voz < WSG_VOCES; voz++) {
        const int volumen = w->reg[0x15 + 5 * voz];
        if (!volumen) continue;                         /* con el volumen en 0, su contador se para */
        const unsigned onda = w->reg[0x05 + 5 * voz] & 7u;
        suma += (float)(((ondas[32u * onda + (w->cuenta[voz] >> 16 & 31u)] & 0x0F) - 8) * volumen) / (128 * WSG_VOCES);
        w->cuenta[voz] += frecuencia(w, voz);
    }
    return suma;
}
