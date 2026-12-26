/*
 * Pengo (Sega, 1982): el estado de la placa que ve el Z80. Los núcleos lo toman por Z80_HOST_HEADER (z80_host.h). El
 * mapa está en la ficha (juegos/pengo/ficha.md) y se midió en MAME 0.289 (pacman/pengo.cpp).
 */
#ifndef PENGO_H
#define PENGO_H

#include <stddef.h>
#include <stdint.h>

#include "metrica.h"
#include "planificador.h"
#include "z80.h"

typedef uint8_t  u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;

/* Las ROM. La del programa, como la ve el Z80: el byte de la dirección a está en rom[a], y lo que en medio no es ROM queda en 0 */
#define PENGO_ROM_TAM          0x8000u
#define PENGO_GFX1_TAM         0x3000u
#define PENGO_PROMS_TAM        0x420u
#define PENGO_NAMCO_TAM        0x200u

/* POR COMPLETAR (G1): la RAM de trabajo, y aparte cada memoria que ve el Z80 (losetas, colores, sprites...) */
#define PENGO_RAM_BASE   0x8000u
#define PENGO_RAM_TAM    0x1000u

#define PENGO_RELOJ      3072000u
#define PENGO_AUD_HZ     48000u               /* la salida, estéreo */
#define PENGO_IRQ_CUADRO 1                    /* la línea INT del Z80, que para el chasis es el nivel 1 */

typedef struct Pengo {
    Z80  cpu;                   /* registros del Z80 */
    u64  cyc;                   /* sus ciclos desde el encendido */
    u32 *trace;                 /* NULL: sin traza de código */
    u32  unmapped;              /* accesos a direcciones sin dispositivo (se cuentan, no se atienden) */
    u32  ult_sin_dispositivo;   /* la última de esas direcciones (para diagnóstico) */

    u8   ram[PENGO_RAM_TAM];

    /* E/S, activa alta */
    u8   mando[4];              /* bits 0-3 = arriba, abajo, izquierda, derecha; 4 en adelante = B1, B2... */
    u8   monedas, start;        /* bit j = la del jugador j */

    /* El tiempo */
    u64  cuadros;               /* fotogramas de vídeo terminados */
    Planificador plan;          /* el cuadro, la IRQ y el perro guardián (placas/comun) */

    /* Las ROM van al final: el estado guardado copia lo que hay antes */
    u8   rom[PENGO_ROM_TAM];
    u8   rom_gfx1[PENGO_GFX1_TAM];
    u8   rom_proms[PENGO_PROMS_TAM];
    u8   rom_namco[PENGO_NAMCO_TAM];
} Pengo;

#endif
