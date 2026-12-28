/*
 * Reloj de tiempo real NEC uPD4990A, el calendario de Neo Geo y de otras placas arcade. Port a C de la clase upd4990a_device de MAME
 * 0.289 (src/devices/machine/upd1990a.cpp).
 *
 * SPDX-License-Identifier: BSD-3-Clause
 * copyright-holders: Curt Coder, hap
 * Port a C para arcade-recomp (ver PROCEDENCIA.md).
 *
 * Tiempo: el chip no tiene un reloj propio. Quien lo usa dice en cuántas unidades se mide un segundo (`hz`, por ejemplo los ciclos de la
 * CPU) y en qué instante está cada vez que le escribe o le lee; el chip hace entonces lo que tocaba hasta ahí.
 */
#ifndef UPD4990A_H
#define UPD4990A_H

#include <stdint.h>

/* La hora del calendario. Los campos, en binario; `dsem` va de 1 (domingo) a 7 */
typedef struct {
    uint8_t anio, mes, dia, dsem, hora, minuto, segundo;
} Upd4990aHora;

typedef struct {
    uint32_t hz;                /* unidades de tiempo por segundo */
    Upd4990aHora hora;          /* el calendario, que avanza solo */
    uint8_t cuenta[6];          /* segundo, minuto, hora y día en BCD, mes << 4 | (día de la semana - 1), y año en BCD */
    uint8_t desp[7];            /* el registro de desplazamiento (48 bits) y, el último, el de la orden en modo serie */
    uint8_t orden;              /* la que entró con el último flanco de STB */
    uint8_t cs, oe, c, stb, clk, din, dout, tp;
    uint8_t prueba;             /* modo de prueba */
    uint8_t cuenta_parada;      /* 1: el calendario no avanza */
    /* Lo que vence: el segundo del calendario y los tres pulsos. Cada pulso cambia en base + n * hz * num / den */
    uint64_t t_segundo;
    struct { uint64_t base, n; uint32_t num, den; uint8_t activo; } dout_p, tp_p, prueba_p;
} Upd4990a;

/* Enciende el chip en el instante 0, con esa hora. Queda como lo deja Neo Geo: seleccionado, con la salida habilitada y en modo serie */
void upd4990a_iniciar(Upd4990a *u, uint32_t hz, const Upd4990aHora *hora);

/* Lo que vence hasta el instante t, inclusive. Las funciones de abajo ya lo llaman */
void upd4990a_hasta(Upd4990a *u, uint64_t t);

/* La hora del próximo vencimiento en attosegundos (módulo 2^64), con `as_unidad` los que MAME da a una unidad de tiempo, y en `unidades` el
 * instante para upd4990a_hasta. Es para las placas que cortan sus tramos donde MAME (placas/comun/src/reparto.h): ahí cada pulso es un
 * temporizador */
uint64_t upd4990a_siguiente_as(const Upd4990a *u, uint64_t as_unidad, uint64_t *unidades);

/* Las tres líneas que escribe la placa, a la vez y en este orden, como MAME: dato, reloj y STB */
void upd4990a_escribir(Upd4990a *u, uint64_t t, int dato, int reloj, int stb);

int upd4990a_dout(Upd4990a *u, uint64_t t);     /* DATA OUT */
int upd4990a_tp(Upd4990a *u, uint64_t t);       /* TP, el pulso de tiempo */

#endif
