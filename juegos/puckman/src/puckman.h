/*
 * Puck Man / Pac-Man (Namco, 1980): el estado de la placa que ve el Z80. Los núcleos lo toman por Z80_HOST_HEADER (z80_host.h). El
 * mapa está en la ficha (juegos/puckman/ficha.md) y se midió en MAME 0.289 (pacman/pacman.cpp).
 *
 * Los 41 sets usan la misma placa. Lo que cambia es la ROM: en la placa pirata de 6 sets hay otros 16 KB en 0x8000, donde los otros
 * 35 repiten la de 0x0000, y sus ROM tienen líneas cruzadas (lo resuelve el cargador, puckman_load.c).
 */
#ifndef PUCKMAN_H
#define PUCKMAN_H

#include <stddef.h>
#include <stdint.h>

#include "lofi.h"
#include "metrica.h"
#include "namco_wsg.h"
#include "planificador.h"
#include "z80.h"

typedef uint8_t  u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;

/* El programa, como lo ve el Z80 desde la dirección 0: 16 KB, un hueco en ceros donde van la RAM y la E/S, y otros 16 KB en 0x8000 */
#define PM_ROM_TAM   0xC000u
#define PM_ROM_BLOQUE 0x4000u
#define PM_ROM_ALTA  0x8000u
/* Los gráficos (4 KB de caracteres y 4 KB de sprites), los colores y las formas de onda */
#define PM_GFX_TAM   0x2000u
#define PM_PROMS_TAM 0x120u
#define PM_ONDAS_TAM 0x200u

/* La RAM: 0x4000 las losetas, 0x4400 sus colores y 0x4C00 la de trabajo, que acaba en los 8 sprites (0x4FF0). En 0x4800 no hay nada:
 * esa parte del arreglo se queda en cero */
#define PM_RAM_BASE  0x4000u
#define PM_RAM_TAM   0x1000u
#define PM_VIDEO     0x000u
#define PM_COLOR     0x400u
#define PM_TRABAJO   0xC00u
#define PM_SPRITES   0xFF0u
#define PM_PILA_DESDE 0xF00u    /* la pila baja desde 0x4FC0: el volcado deja fuera lo que hay de aquí en adelante */

#define PM_CRISTAL   18432000u
#define PM_RELOJ     (PM_CRISTAL / 6u)
#define PM_PIXEL     (PM_CRISTAL / 3u)
#define PM_WSG_HZ    (PM_RELOJ / 16u)       /* las muestras del sonido de Namco: dos por cada una del chip (namco_wsg.h) */
#define PM_AUD_HZ    48000                  /* la salida, estéreo */
#define PM_FLUJO_ANILLO 8192u               /* las muestras del chip que se guardan, y las de la salida sin leer (potencias de 2) */
#define PM_AUD_ANILLO   16384u

/* El latch de 0x5000-0x5007 (un LS259): un bit por salida */
enum { PM_L_IRQ, PM_L_SONIDO, PM_L_AUXILIAR, PM_L_VOLTEO, PM_L_LUZ1, PM_L_LUZ2, PM_L_MONEDERO, PM_L_CONTADOR };

typedef struct Puckman {
    Z80  cpu;                   /* registros del Z80 */
    u64  cyc;                   /* sus ciclos desde el encendido */
    u32 *trace;                 /* NULL: sin traza de código */
    u32  unmapped;              /* accesos a direcciones sin dispositivo (se cuentan, no se atienden) */
    u32  ult_sin_dispositivo;   /* la última de esas direcciones (para diagnóstico) */

    u8   ram[PM_RAM_TAM];
    u8   sprites_xy[16];        /* 0x5060: dónde va cada sprite. Solo se escribe */

    /* E/S */
    u8   latch;                 /* bit PM_L_* = esa salida */
    u8   vector;                /* lo que el juego dejó en el puerto 0 */
    u8   dsw1;                  /* los interruptores, tal como se leen */
    u8   pirata;                /* 1: la placa pirata (PM_PLACA_PIRATA) */
    u8   p1, p2;                /* palancas, activas altas: bits 0-3 = arriba, abajo, izquierda, derecha */
    u8   monedas;               /* bits 0-1 = las dos ranuras; 2 = crédito de servicio (activos altos) */
    u8   start;                 /* bits 0-1 = Start 1 y 2 */
    u8   servicio;              /* 1: el interruptor de prueba */
    u8   mesa;                  /* 1: el mueble de mesa: el jugador 2 tiene su palanca, y la pantalla se voltea en su turno */
    u8   tableros;              /* 1: la prueba de tableros, que da por pasado cada nivel (el «Rack Test» de MAME) */

    /* La escritura en curso, y lo que la imagen de este cuadro todavía no ve (puckman_bus.c y puckman_video.c) */
    u64  escribe_cyc;           /* cuándo empezó la última instrucción que escribió en el vídeo o en el sonido */
    u8   escribe_n;             /* y cuántas veces */
    u8   tardes;
    struct { u16 donde; u8 antes; } tarde[2];

    /* El sonido (puckman_sonido.c) */
    NamcoWsg wsg;               /* 0x5040 */
    float    wsg_f[PM_FLUJO_ANILLO];    /* sus muestras, 1 = fondo de escala */
    u64      wsg_n;             /* las generadas */
    Lofi     rs;                /* de su frecuencia a la de la salida */
    int16_t  salida[PM_AUD_ANILLO];     /* mono */
    u64      aud_n, aud_leidas;
    u64      mezclas;           /* hechas: la k-ésima es la del instante k / 50 s */

    /* El tiempo */
    u64  cuadros;               /* fotogramas de vídeo terminados */
    Planificador plan;          /* el cuadro, la IRQ y el perro guardián (placas/comun) */

    /* Las ROM van al final: el estado guardado copia lo que hay antes */
    u8   rom[PM_ROM_TAM];
    u8   gfx[PM_GFX_TAM];
    u8   proms[PM_PROMS_TAM];   /* 32 bytes de colores y 256 de la tabla de paletas */
    u8   ondas[PM_ONDAS_TAM];   /* 8 formas de onda de 32 muestras; la segunda mitad es del circuito de tiempos */
} Puckman;

#endif
