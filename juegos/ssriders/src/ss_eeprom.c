/*
 * La imagen de fábrica de la EEPROM de Sunset Riders, armada desde el programa del 68000 (ver kt2_juego.h).
 */
#include <string.h>

#include "kt2.h"

/* Dónde está en la ROM del 68000 lo que necesita la imagen de fábrica (direcciones del bus, verificadas
 * con el juego): la tabla de valores por defecto y la firma que el juego compara en 0x78-0x7D. */
#define EEPROM_TABLA 0x019A52u
#define EEPROM_FIRMA 0x001DC6u

int ss_eeprom_de_fabrica(const Kt2 *g, u8 out[128])
{
    static const u8 firma[6] = { 0x90, 0x64, 0x45, 0x41, 0x43, 0x00 };   /* «dEAC» con el cero final */
    if (memcmp(&g->rom[EEPROM_FIRMA], firma, sizeof firma) != 0) return 1;

    memcpy(out, &g->rom[EEPROM_TABLA], 0x76);
    out[0x76] = 0;
    out[0x77] = 0xFF;                    /* el juego no lo comprueba al arrancar */
    memcpy(&out[0x78], firma, sizeof firma);

    /* El juego pide que la suma de los 128 bytes sea igual a la palabra BE de 0x7E-0x7F. Con h = suma / 255
     * y l = 0 se cumple si la suma de 0x00-0x7D es múltiplo de 255 (255h + h = 256h). El ajuste va en 0x76. */
    unsigned suma = 0;
    for (unsigned i = 0; i < 0x7Eu; i++) suma += out[i];
    unsigned c = (255u - suma % 255u) % 255u;
    out[0x76] = (u8)c;
    suma += c;
    out[0x7E] = (u8)(suma / 255u);
    out[0x7F] = 0;
    return 0;
}
