/*
 * La E/S de CPS1 (0x800000-0x8001FF): entradas, interruptores, monedas, registros del CPS-A y del CPS-B y latches de sonido.
 *
 * Cada set tiene su perfil: el CPS-B de cada tirada de la placa contesta con registros distintos, y muchos piratas mueven
 * las entradas. Los perfiles están en cada juego (cps1_juego.h). Se midieron en MAME 0.289 con placas/cps1/mame/perfil_es.lua (lo
 * que contesta cada palabra y en qué bit aparece cada botón), sin leer su código; la prueba repite la comparación en todos los
 * sets.
 */
#ifndef CPS1_ES_H
#define CPS1_ES_H

#include "cps1.h"

#define CPS1_SIN 0xFF       /* en mul y en id_reg: la placa no lo tiene */

enum {
    CPS1_IN2_NADA,          /* los botones 4 a 6 no van en IN2 */
    CPS1_IN2_BAJO,          /* en el byte bajo; el alto se lee 00 */
    CPS1_IN2_ALTO,          /* en el byte alto; el bajo se lee FF */
    CPS1_IN2_DOBLE          /* repetidos en los dos bytes */
};

/* Un byte que un chip de protección devuelve en la ventana de ROM, donde no hay programa */
typedef struct { u32 dir; u8 valor; } Cps1Fija;

typedef struct Cps1Placa {
    u16 cpsb;               /* dónde empiezan los 32 registros del CPS-B, desde 0x800000 */
    u16 cpsb_espejo;        /* otra ventana a los mismos registros, o 0 */
    u8  mul[4];             /* multiplicador: factor, factor, mitad baja y mitad alta (desplazamientos en el CPS-B) */
    u8  id_reg;             /* registro de identificación y lo que contesta */
    u16 id;
    u16 in2;                /* dónde están los botones 4 a 6, desde 0x800000 */
    u8  in2_forma;          /* CPS1_IN2_* */
    u8  in0;                /* monedas y Start; los tres interruptores van en las palabras siguientes */
    u8  in1;                /* mandos: 0x00 (repetido hasta 0x07) o 0x10 */
    u8  doble;              /* IN0 y los interruptores repiten el byte en las dos mitades (si no, la baja se lee FF) */
    u8  botones;            /* cuántos tiene cada jugador, si son menos de tres (los que faltan se leen sueltos); 0: los demás */
    u8  changer;            /* CPS Changer: Select en vez de monedas, B5 y B6 en IN0 y B4 en IN1 */
    u32 extra[2];           /* dónde van los jugadores 3 y 4, desde 0x800000, o 0: en el byte bajo, el mando, los botones 1 y 2, la moneda
                             * y Start; el alto se lee 00 */
    u32 extra_cierre;       /* sus monedas no las cierra 0x800030, sino el byte bajo de este registro, desde 0x800000, */
    u8  extra_abre[2];      /* y las abren estos bits. Hasta que el juego lo escribe están abiertas */
    u8  extra_b3;           /* 1: el botón 3 de los jugadores 3 y 4 va con los mandos del 1 y del 2, en el bit 7 de cada uno */
    u8  sin_prueba;         /* 1: MAME no le pone interruptor de prueba, y su bit se lee suelto */
    u8  dip[3];             /* interruptores A, B y C de fábrica */
    u16 latch;              /* dónde está el latch de sonido 1, desde 0x800000 (el 2, 8 más allá) */
    const Cps1Fija *fijas;  /* lo que contesta el chip de protección que tienen algunos piratas, o NULL */
    int n_fijas;
} Cps1Placa;

/* Escribe en la ventana de ROM las lecturas fijas del chip de protección, si la placa lo tiene */
void cps1_es_proteger(Cps1 *g);

/* La palabra en 0x800000 + desp (desp par). Sin perfil, 0. Con la placa QSound también llegan aquí sus jugadores 3 y 4, que van fuera de
 * CPS1_ES_TAM */
u16 cps1_es_leer(const Cps1 *g, u32 desp);

/* Escribe en 0x800000 + desp los bytes de dato que diga la máscara (0xFF00 el par, 0x00FF el impar) */
void cps1_es_escribir(Cps1 *g, u32 desp, u16 dato, u16 mascara);

/* Las entradas. `botones` es una máscara de CPS1_DER...; los jugadores, de 0 a 3 */
void cps1_pulsar(Cps1 *g, int jugador, u16 botones, int pulsado);
void cps1_pulsar_monedas(Cps1 *g, u8 monedas, int pulsado);

/* El vblank: desde aquí y hasta el siguiente, las monedas se ven según cómo esté abierta la entrada en este instante. MAME
 * aplica el bloqueo al actualizar las entradas, una vez por cuadro; el juego lo abre y lo cierra a mitad de cuadro */
void cps1_es_vblank(Cps1 *g);

#endif
