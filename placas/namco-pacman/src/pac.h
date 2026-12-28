/*
 * La placa de Pac-Man (Namco, 1980; pacman/pacman.cpp en MAME): su estado, el que ve el Z80. Los núcleos lo toman por Z80_HOST_HEADER
 * (z80_host.h). El mapa está en la ficha de Pac-Man (juegos/puckman/ficha.md) y se midió en MAME 0.289.
 *
 * Lo que cambia de un juego a otro, y de un set a otro, no está aquí: lo dice el perfil de cada set (pac_juego.h).
 */
#ifndef PAC_H
#define PAC_H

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

/* El programa, como lo ve el Z80 desde la dirección 0: 16 KB, un hueco en ceros donde van la RAM y la E/S, y otros 16 KB en 0x8000 */
#define PAC_ROM_TAM   0xC000u
#define PAC_ROM_BLOQUE 0x4000u
#define PAC_ROM_ALTA  0x8000u
/* Los gráficos (4 KB de caracteres y 4 KB de sprites), los colores y las formas de onda */
#define PAC_GFX_TAM   0x2000u
#define PAC_PROMS_TAM 0x120u
#define PAC_ONDAS_TAM 0x200u

#define PAC_BANCOS    2             /* los de interruptores: DSW1 y DSW2 */

/* La RAM: 0x4000 las losetas, 0x4400 sus colores y 0x4C00 la de trabajo, que acaba en los 8 sprites (0x4FF0). En 0x4800 no hay nada:
 * esa parte del arreglo se queda en cero */
#define PAC_RAM_BASE  0x4000u
#define PAC_RAM_TAM   0x1000u
#define PAC_VIDEO     0x000u
#define PAC_COLOR     0x400u
#define PAC_TRABAJO   0xC00u
#define PAC_SPRITES   0xFF0u
#define PAC_PILA_DESDE 0xF00u    /* la pila baja desde 0x4FC0: el volcado deja fuera lo que hay de aquí en adelante */

#define PAC_CRISTAL   18432000u
#define PAC_RELOJ     (PAC_CRISTAL / 6u)
#define PAC_PIXEL     (PAC_CRISTAL / 3u)
#define PAC_AUD_HZ    WSG_SALIDA_HZ          /* la salida, estéreo */

#define PAC_BOTON     0x10u         /* el del botón, en los mandos de un jugador (p1, p2) */

/* El latch de 0x5000-0x5007 (un LS259): un bit por salida. Estas son las de Pac-Man; las de cada juego, en su PacMapa */
enum { PAC_L_IRQ, PAC_L_SONIDO, PAC_L_AUXILIAR, PAC_L_VOLTEO, PAC_L_LUZ1, PAC_L_LUZ2, PAC_L_MONEDERO, PAC_L_CONTADOR };

typedef struct Pac {
    Z80  cpu;                   /* registros del Z80 */
    u64  cyc;                   /* sus ciclos desde el encendido */
    u32 *trace;                 /* NULL: sin traza de código */
    u32  unmapped;              /* accesos a direcciones sin dispositivo (se cuentan, no se atienden) */
    u32  ult_sin_dispositivo;   /* la última de esas direcciones (para diagnóstico) */

    u8   ram[PAC_RAM_TAM];
    u8   sprites_xy[16];        /* dónde va cada sprite (PacMapa). Solo se escribe */

    /* E/S */
    u8   latch;                 /* bit n = la salida n */
    u8   vector;                /* lo que el juego dejó en el puerto 0 */
    u8   dsw[PAC_BANCOS];       /* los interruptores, tal como se leen */
    u8   perfil;                /* cuál de los perfiles del juego es el de este set (pac_juego.h) */
    u8   p1, p2;                /* los mandos, activos altos: bits 0-3 = arriba, abajo, izquierda, derecha; 4 = el botón */
    u8   monedas;               /* bits 0-1 = las dos ranuras; 2 = crédito de servicio (activos altos) */
    u8   start;                 /* bits 0-1 = Start 1 y 2 */
    u8   servicio;              /* 1: el interruptor de prueba */
    u8   mesa;                  /* 1: el mueble de mesa: el jugador 2 tiene sus mandos, y la pantalla se voltea en su turno */
    u8   tableros;              /* 1: la prueba de tableros, que da por pasado cada nivel (PacMandos) */

    Z80Escritura escritura;     /* la que está en curso en el vídeo o en el sonido */
    PacmanCorte corte;          /* lo que la imagen de este cuadro todavía no ve */
    WsgSalida sonido;           /* el generador de Namco, que el Z80 maneja directamente (PacMapa), y la salida */

    /* El tiempo */
    u64  cuadros;               /* fotogramas de vídeo terminados */
    Planificador plan;          /* el cuadro, la IRQ y el perro guardián (placas/comun) */

    /* Las ROM van al final: el estado guardado copia lo que hay antes */
    u8   rom[PAC_ROM_TAM];
    u8   gfx[PAC_GFX_TAM];
    u8   proms[PAC_PROMS_TAM];   /* 32 bytes de colores y 256 de la tabla de paletas */
    u8   ondas[PAC_ONDAS_TAM];   /* 8 formas de onda de 32 muestras; la segunda mitad es del circuito de tiempos */
} Pac;

#endif
