/*
 * Los formatos de archivo de Sunset Riders: el estado guardado (kt2_estado.h), que es el envoltorio común (nucleos/estado) con la
 * magia «SSRS» y la versión 2, y lo que declara el volcado del oráculo (kt2_oraculo.h).
 */
#include "kt2_estado.h"
#include "kt2_oraculo.h"

const Kt2Formato kt2_formato = { 0x53525353u, 2u };     /* «SSRS» */

/* Las dos pilas del 68000 están en medio de la RAM principal (la de usuario acaba en 0x104C00 y la de supervisor en 0x104E00,
 * vector 0, con 0x200 bytes cada una): la RAM sin pilas son dos tramos */
static const Kt2Tramo TRAMOS[] = {
    { "ram_baja_sin_pila", 0x000u, 0xA00u },
    { "ram_alta_sin_pila", 0xE00u, KT2_RAM_TAM - 0xE00u },
};

static const OraculoObserva OBSERVA[] = {
    { 'W', "main",  0x5C0600, 0x5C0605, 0 },    /* el K053260 y el disparo de la IRQ del Z80 */
    { 'W', "audio", 0xF800,   0xF801,   0 },
    { 'W', "audio", 0xFA00,   0xFA2F,   0 },
    { 'W', "audio", 0xFC00,   0xFC00,   0 },
};

const Kt2Volcado kt2_volcado = {
    .programa = "ssrun", .sin_vector = 1,
    .tramos = TRAMOS, .n_tramos = sizeof TRAMOS / sizeof TRAMOS[0],
    .nota = "las pilas (USP 104c00 y SSP 104e00, 200 bytes cada una) quedan fuera de las dos regiones *_sin_pila: dependen del "
            "punto exacto donde llega la IRQ",
    .observa = OBSERVA, .n_observa = sizeof OBSERVA / sizeof OBSERVA[0],
};
