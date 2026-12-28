/*
 * Pac-Man: lo que su placa necesita saber de cada set (placas/namco-pacman/src/pac_juego.h).
 */
#include "pac_juego.h"

/* La placa pirata tiene cruzadas las líneas de datos 3 y 5 del programa y, en los gráficos, las de datos 4 y 6 y las de dirección
 * 0 y 2 (medido comparando los archivos con lo que ve MAME) */
static const PacCables PROGRAMA = { .bits = { { .de = { 0, 1, 2, 5, 4, 3, 6, 7 } } } };
static const PacCables GRAFICOS = { .grupo = 8, .orden = { 0, 4, 2, 6, 1, 5, 3, 7 }, .bits = { { .de = { 0, 1, 2, 3, 6, 5, 4, 7 } } } };
static const PacTramo TRAMOS[] = { { PAC_REG_PROG, 0, PAC_ROM_TAM, &PROGRAMA }, { PAC_REG_GFX, 0, PAC_GFX_TAM, &GRAFICOS } };

/* En pacmanpe, la moneda 1 de MAME entra por la otra ranura: es la que da créditos por cada moneda según sus interruptores */
static const PacMandos MANDOS_PACMANPE = {
    .reposo = 0xFFFF, .moneda = { PAC_IN0(0x40), PAC_IN0(0x20) }, .credito = PAC_IN0(0x80), .start = { PAC_IN1(0x20), PAC_IN1(0x40) },
    .prueba = PAC_IN1(0x10), .mesa = PAC_IN1(0x80), .tableros = PAC_IN0(0x10),
};

/* Los sets con IM 2 ponen I = 0x3F y, en el puerto 0, 0xFA al arrancar y 0xFC al jugar. La placa pirata cambia ese 0xFA por 0x78 (medido
 * en los cuatro de sus sets que usan IM 2) */
#define VECTOR_CUADRO .vector_cuadro = 0xFC
static const PacPerfil PERFILES[] = {
    { .dsw = { 0xC9 }, VECTOR_CUADRO },
    { .sets = "abscam mspacmab3 mspacmab5 piranha piranhao titanpac", .dsw = { 0xC9 }, .rom_alta = 1, PAC_TRAMOS(TRAMOS),
      .vector = { { 0xFA, 0x78 } }, VECTOR_CUADRO },
    { .sets = "pacuman", .dsw = { 0xC8 }, VECTOR_CUADRO },
    { .sets = "pacmanpe", .dsw = { 0xCC }, .mandos = &MANDOS_PACMANPE, VECTOR_CUADRO },
};
static const uint16_t VECTORES[] = { 0x3FFA, 0x3F78, 0x3FFC };

const PacJuego pac_juego = { PERFILES, ROM_N(PERFILES), VECTORES, ROM_N(VECTORES), 0 };
