/*
 * Pengo (Sega, 1982): el estado de la placa que ve el Z80. Los núcleos lo toman por Z80_HOST_HEADER (z80_host.h). El
 * mapa está en la ficha (juegos/pengo/ficha.md) y se midió en MAME 0.289 (pacman/pengo.cpp).
 *
 * Es el circuito de Pac-Man con más ROM: el doble de programa, de gráficos y de colores, y un bit para elegir cada mitad.
 */
#ifndef PENGO_H
#define PENGO_H

#include <stddef.h>
#include <stdint.h>

#include "metrica.h"
#include "pacman_video.h"
#include "planificador.h"
#include "wsg_salida.h"
#include "z80.h"
#include "z80_escritura.h"

typedef uint8_t  u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;

/* Las ROM. La del programa, como la ve el Z80: el byte de la dirección a está en rom[a] */
#define PENGO_ROM_TAM    0x8000u
#define PENGO_GFX_TAM    (4u * PACV_GFX_BANCO)      /* los dos bancos de losetas y los dos de sprites */
#define PENGO_PROMS_TAM  0x420u
#define PENGO_ONDAS_TAM  0x200u

/* La RAM: 0x8000 las losetas, 0x8400 sus colores y 0x8800 la de trabajo, que acaba en los 8 sprites (0x8FF0) */
#define PENGO_RAM_BASE   0x8000u
#define PENGO_RAM_TAM    0x1000u
#define PENGO_VIDEO      0x000u
#define PENGO_COLOR      0x400u
#define PENGO_TRABAJO    0x800u
#define PENGO_SPRITES    0xFF0u
#define PENGO_PILA_DESDE 0xF00u /* la pila baja desde 0x8FF0: el volcado deja fuera lo que hay de aquí en adelante */

#define PENGO_CRISTAL    18432000u
#define PENGO_RELOJ      (PENGO_CRISTAL / 6u)
#define PENGO_PIXEL      (PENGO_CRISTAL / 3u)
#define PENGO_AUD_HZ     WSG_SALIDA_HZ  /* la salida, estéreo */

/* El latch de 0x9040-0x9047 (un LS259): un bit por salida. Las tres mitades son las de los colores, las paletas y los gráficos */
enum { PENGO_L_IRQ, PENGO_L_SONIDO, PENGO_L_COLORES, PENGO_L_VOLTEO, PENGO_L_CONTADOR1, PENGO_L_CONTADOR2, PENGO_L_TABLA, PENGO_L_GRAFICOS };

/* Los interruptores de fábrica, y los bits de DSW1 que cambian pengorun y sus pruebas */
#define PENGO_DSW1       0xB0u
#define PENGO_DSW2       0xCCu
#define PENGO_DSW1_MESA      0x04u      /* 1: el mueble de mesa */
#define PENGO_DSW1_TABLEROS  0x20u      /* 0: la prueba de tableros, que da por pasado cada nivel (el «Rack Test» de MAME) */

typedef struct Pengo {
    Z80  cpu;                   /* registros del Z80 */
    u64  cyc;                   /* sus ciclos desde el encendido */
    u32 *trace;                 /* NULL: sin traza de código */
    u32  unmapped;              /* accesos a direcciones sin dispositivo (se cuentan, no se atienden) */
    u32  ult_sin_dispositivo;   /* la última de esas direcciones (para diagnóstico) */

    u8   ram[PENGO_RAM_TAM];
    u8   sprites_xy[16];        /* 0x9020: dónde va cada sprite. Solo se escribe */

    /* E/S */
    u8   latch;                 /* bit PENGO_L_* = esa salida */
    u8   dsw1, dsw2;            /* los interruptores, tal como se leen */
    u8   p1, p2;                /* los mandos, activos altos: bits 0-3 = arriba, abajo, izquierda, derecha; 4 = el botón */
    u8   monedas;               /* bits 0-2 = la moneda que pasa por cada ranura (activos altos) */
    u8   ranuras;               /* las que se pidieron en el cuadro anterior */
    u8   pulso[3];              /* los cuadros que le quedan a cada moneda */
    u8   start;                 /* bits 0-1 = Start 1 y 2 */
    u8   servicio;              /* 1: el interruptor de prueba */

    Z80Escritura escritura;     /* la que está en curso en el vídeo o en el sonido */
    PacmanCorte corte;          /* lo que la imagen de este cuadro todavía no ve */
    WsgSalida sonido;           /* 0x9000: el generador de Namco, que el Z80 maneja directamente, y la salida */

    /* El tiempo */
    u64  cuadros;               /* fotogramas de vídeo terminados */
    Planificador plan;          /* el cuadro, la IRQ y el perro guardián (placas/comun) */

    /* Las ROM van al final: el estado guardado copia lo que hay antes */
    u8   rom[PENGO_ROM_TAM];
    u8   gfx[PENGO_GFX_TAM];
    u8   proms[PENGO_PROMS_TAM];        /* 32 bytes de colores y 1024 de la tabla de paletas */
    u8   ondas[PENGO_ONDAS_TAM];        /* 8 formas de onda de 32 muestras; la segunda mitad es del circuito de tiempos */
} Pengo;

#endif
