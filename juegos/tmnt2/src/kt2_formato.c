/*
 * Los formatos de archivo de TMNT2: el estado guardado (kt2_estado.h), que es el envoltorio común (nucleos/estado) con la
 * magia «TM2S» y la versión 1, y lo que declara el volcado del oráculo (kt2_oraculo.h).
 */
#include "kt2_estado.h"
#include "kt2_oraculo.h"

const Kt2Formato kt2_formato = { 0x53324D54u, 1u, NULL };       /* «TM2S» */

/*
 * La RAM principal sin el contexto de la CPU interrumpida. Comparando la RAM de MAME y la de aquí en 1500 entradas a la IRQ,
 * solo se separan:
 *   - 0x104AFB-0x104AFF: el SR y el PC que apila la IRQ en la pila de supervisor (SSP en 0x104B00, vector 0);
 *   - 0x1048F3-0x1048FF: el fondo de la pila de usuario (USP en 0x104900 al entrar en la IRQ), datos de llamadas anteriores;
 *   - 0x104443 y 0x10447B (en 1 a 4 de cada 600 cuadros, ±1): el byte bajo de D0 y de A6 en el área donde el manejador guarda
 *     los registros de la CPU interrumpida con su primer MOVEM.L d0-d7/a0-a6,($104440): 0x104440-0x10447B.
 * Se deja fuera 0x200 bytes por pila, como en Sunset (0x104700-0x104AFF), y el área de los registros guardados: quedan tres
 * tramos.
 */
static const Kt2Tramo TRAMOS[] = {
    { "ram_baja_sin_pila",  0x000u, 0x440u },
    { "ram_media_sin_pila", 0x47Cu, 0x284u },
    { "ram_alta_sin_pila",  0xB00u, KT2_RAM_TAM - 0xB00u },
};

static const OraculoObserva OBSERVA[] = {
    { 'W', "main",  0x5C0600, 0x5C0605, 0 },    /* el K053260 y el disparo de la IRQ del Z80 */
    { 'W', "main",  0x1C0200, 0x1C0201, 0 },    /* la EEPROM */
    { 'W', "main",  0x1C0300, 0x1C0301, 0 },    /* el control */
    { 'W', "audio", 0xF800,   0xF801,   0 },
    { 'W', "audio", 0xFA00,   0xFA2F,   0 },
    { 'W', "audio", 0xFC00,   0xFC00,   0 },
    { 'R', "main",  0x1C0100, 0x1C0103, 64 },   /* las primeras lecturas de las monedas y la EEPROM */
};

const Kt2Volcado kt2_volcado = {
    .tramos = TRAMOS, .n_tramos = sizeof TRAMOS / sizeof TRAMOS[0],
    .nota = "las pilas (USP 104900 y SSP 104b00, 200 bytes cada una) y los registros que guarda el manejador de la IRQ "
            "(104440-10447b) quedan fuera de las tres regiones *_sin_pila: dependen del punto exacto donde llega la IRQ",
    .entrada = "moneda 1 en los fotogramas 100-102 de cada 500, P1 con la regla de la ficha",
    .observa = OBSERVA, .n_observa = sizeof OBSERVA / sizeof OBSERVA[0],
};
