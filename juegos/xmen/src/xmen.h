/*
 * X-Men (Konami 1992, GX065): estado de la placa que ve el 68000. El núcleo común (nucleos/m68k) lo toma por
 * M68K_HOST_HEADER (m68k_host.h). Mapa medido en MAME 0.289 (konami/xmen.cpp) con scripts de Lua; está resumido en la ficha
 * (juegos/xmen/ficha.md).
 *
 * La ROM, la RAM y la paleta son memorias; los chips (K052109, K053246/K053247, K053251 y K054321) y los puertos están en
 * xmen_bus.c. Las ROM van al final de la estructura: el estado guardado copia lo que hay antes.
 */
#ifndef XMEN_H
#define XMEN_H

#include <stddef.h>
#include <stdint.h>

#include "eeprom_er5911.h"
#include "k052109.h"
#include "k053247.h"
#include "k053251.h"
#include "m68k.h"
#include "metrica.h"
#include "xmen_sonido.h"

typedef uint8_t  u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;

/* Vectores de excepción del 68000 (índices en la tabla de 0x000000). El núcleo los usa, así que los define la placa. Este
 * arcade usa las IRQ autovector de nivel 3 (inicio del vblank) y 5 (línea 0). */
enum {
    VEC_SSP = 0, VEC_RESET = 1, VEC_BUS = 2, VEC_ADDRESS = 3, VEC_ILLEGAL = 4, VEC_ZERODIV = 5,
    VEC_CHK = 6, VEC_TRAPV = 7, VEC_PRIV = 8, VEC_TRACE = 9, VEC_LINEA = 10, VEC_LINEF = 11,
    VEC_SPURIOUS = 24, VEC_AUTO1 = 25,  /* nivel n: VEC_AUTO1 + n - 1 */
    VEC_TRAP0 = 32, VEC_COUNT = 64
};

/* Programa del 68000: 0x000000-0x0FFFFF. Dos archivos de 128 KB entrelazados en 0x000000-0x03FFFF, un hueco en ceros y dos
 * de 256 KB en 0x080000-0x0FFFFF */
#define XM_ROM_TAM        0x100000u
/* RAM de sprites del K053247: 4 KB en 0x100000 */
#define XM_SPR_BASE       0x100000u
#define XM_SPR_TAM        0x1000u
/* RAM sin más en 0x101000 (4 KB) y RAM de trabajo en 0x110000 (16 KB) */
#define XM_RAM2_BASE      0x101000u
#define XM_RAM2_TAM       0x1000u
#define XM_RAM_BASE       0x110000u
#define XM_RAM_TAM        0x4000u
/* Paleta: 2048 palabras en 0x104000 */
#define XM_PAL_BASE       0x104000u
#define XM_PAL_TAM        0x1000u
/* K052109: solo los bytes impares de 0x18C000-0x197FFF (los pares se leen como 0 y no escriben) */
#define XM_TILES_BASE     0x18C000u
#define XM_TILES_VENTANA  0xC000u
/* Reloj del 68000. El de píxel es de 6 MHz y la trama de 384 x 264, así que una línea dura 1024 ciclos y un fotograma 270336 */
#define XM_RELOJ          16000000u
/* ROM del Z80 y de gráficos y muestras, en el orden de las regiones de MAME */
#define XM_ZROM_TAM       0x20000u
#define XM_TILES_TAM      0x200000u
#define XM_SPRITES_TAM    0x400000u
#define XM_PCM_TAM        0x200000u
/* La EEPROM ER5911: 128 bytes; la imagen de fábrica viene con cada set */
#define XM_NV_TAM         128u
/* Lo que tarda la escritura interna de la ER5911 (1750 us, como MAME), en ciclos: RDY queda en 0. Medido contra las imágenes
 * de MAME en el modo de prueba, que escribe las 128 celdas */
#define XM_EE_ESCRITURA   (1750u * (XM_RELOJ / 1000000u))

typedef struct Xmen {
    M68k cpu;                   /* registros del 68000 */
    u64  cyc;                   /* ciclos del 68000 desde el reset */
    void *jb;                   /* jmp_buf del paso actual (el error de dirección vuelve ahí) */
    u32  exc_count[VEC_COUNT];  /* excepciones atendidas por vector (estadística) */
    u32 *trace;                 /* NULL: sin traza de código */

    u8   ram[XM_RAM_TAM];       /* RAM de trabajo (0x110000), big-endian */
    u8   ram2[XM_RAM2_TAM];     /* RAM de 0x101000 */
    u8   spr[XM_SPR_TAM];       /* RAM de sprites del K053247 (0x100000) */
    u8   pal[XM_PAL_TAM];       /* paleta xBGR555, big-endian */
    u8   pal_escrita[XM_PAL_TAM / 2]; /* 1 si el 68000 ya escribió esa entrada (ver xmen_video.c) */
    u32  unmapped;              /* accesos a direcciones sin dispositivo (se cuentan, no se atienden) */
    u32  ult_sin_dispositivo;   /* última dirección de esos accesos (para diagnóstico) */

    /* E/S. Los puertos son activos bajos: los campos guardan el nivel que se lee */
    u16  p1p3, p2p4;            /* 0x10A002 y 0x10A000 */
    u16  eeprom_puerto;         /* 0x10A004: start y servicio; los bits 6 y 7 salen de la EEPROM */
    u16  control;               /* último valor escrito en 0x108000 */
    u64  ee_listo_en;           /* la EEPROM está escribiendo (RDY a 0) hasta este ciclo */
    u8   latch_z80[2];          /* 0x10804C y 0x10804E: lo que el 68000 deja para el Z80 */
    u8   latch_68k;             /* 0x108054: lo que el Z80 deja para el 68000 */

    XmenSonido son;             /* Z80, YM2151, latches y K054539 (xmen_sonido.c) */

    /* Chips (nucleos/) */
    K052109 k052109;            /* tiles; su RAM es la ventana de 0x18C000 */
    K053247 k053247;            /* K053246 y K053247: sprites */
    K053251 k053251;            /* prioridad y bases de color */
    Er5911  ee;                 /* EEPROM */

    /* Control de cuadro e IRQ (xmen_placa.c) */
    u64  cuadros;               /* fotogramas de vídeo terminados */
    u64  fin_cuadro;            /* ciclo en que empieza el vblank siguiente */
    int  evento;                /* 1 cuando ya se pidió la IRQ de la línea 0 de este cuadro */
    u8   irq_pend;              /* bit n = la línea de nivel n está pedida */
    u64  irq_ciclo[8];          /* ciclo en que se pidió cada una */
    u64  irq_hasta;             /* hasta qué ciclo ve una IRQ la instrucción que terminó */
    u64  ins_ini;               /* ciclo en que empezó la instrucción en curso */
    u16  ins_op;                /* su código */
    u32  entradas, entradas_vistas; /* entradas a una IRQ, para saber si el paso fue una */
    u32  irq_por_nivel[8];      /* estadística */
    u64  wd_ini;                /* ciclo del último toque al perro guardián */
    u8   wd_armado;             /* MAME lo arma con el primer toque */
    u32  wd_reinicios;          /* reinicios que provocó */
    u8   reinicio_wd;           /* 1 si el último xmen_despues reinició el 68000 (lo mira el código recompilado) */
    u64  met_c0;                /* ciclo en que empezó lo que el código recompilado aún no ha anotado en la métrica */

    /* ganchos de medida (NULL si no se usan) */
    void (*al_tocar_wd)(struct Xmen *g);
    void (*al_leer_vector)(struct Xmen *g, int nivel);

    /* Las ROM van al final: el estado guardado copia lo que hay antes */
    u8   rom[XM_ROM_TAM];       /* programa del 68000, en el orden del bus (big-endian) */
    u8   zrom[XM_ZROM_TAM];
    u8   tiles[XM_TILES_TAM];   /* gráficos del K052109 */
    u8   sprites[XM_SPRITES_TAM];
    u8   pcm[XM_PCM_TAM];       /* muestras del K054539 */
    u8   nv_fabrica[XM_NV_TAM]; /* contenido de la EEPROM que trae el set */
} Xmen;

/* Las esperas no cambian nada: el bus ya cuenta sus 4 ciclos por acceso */
static inline void m68k_idle(Xmen *g, uint32_t n) { g->cyc += n; }

/* Pone los puertos en reposo (sin nada pulsado) */
void xmen_puertos_en_reposo(Xmen *g);

/* La función de tiles del K052109 (como el tile_callback de MAME), para la lectura de su ROM y para dibujar */
void xmen_tile(int capa, int banco, int color, uint8_t codigo_bajo, uint32_t *codigo, int *colsel);

#endif
