/*
 * Los vectores de excepción del 68000 que usa una placa sin controlador de interrupciones (las IRQ van por autovector). Son
 * los nombres que nucleos/m68k pide a la cabecera de la placa: cuentan las excepciones en exc_count[VEC_COUNT].
 */
#ifndef M68K_VECTORES_H
#define M68K_VECTORES_H

enum {
    VEC_SSP = 0, VEC_RESET = 1, VEC_BUS = 2, VEC_ADDRESS = 3, VEC_ILLEGAL = 4, VEC_ZERODIV = 5,
    VEC_CHK = 6, VEC_TRAPV = 7, VEC_PRIV = 8, VEC_TRACE = 9, VEC_LINEA = 10, VEC_LINEF = 11,
    VEC_SPURIOUS = 24, VEC_AUTO1 = 25,  /* nivel n: VEC_AUTO1 + n - 1 */
    VEC_TRAP0 = 32, VEC_COUNT = 64
};

#endif
