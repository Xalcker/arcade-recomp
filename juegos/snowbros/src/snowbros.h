/*
 * Snow Bros - Nick & Tom (Toaplan 1990, placa Kaneko): estado de la placa que ve el 68000. El núcleo común (nucleos/m68k)
 * lo toma por M68K_HOST_HEADER (m68k_host.h). Mapa medido en MAME 0.289 (kaneko/snowbros.cpp) con un script de Lua; está
 * resumido en la ficha (juegos/snowbros/ficha.md).
 *
 * La ROM, la RAM de trabajo, la paleta y la RAM de sprites son memorias; la E/S (puertos, latches, IRQ y perro guardián) está
 * en snowbros_bus.c y snowbros_placa.c.
 */
#ifndef SNOWBROS_H
#define SNOWBROS_H

#include <stddef.h>
#include <stdint.h>

#include "m68k.h"
#include "lofi.h"
#include "metrica.h"
#include "opl2.h"
#include "opl2_temporizadores.h"
#include "z80.h"

typedef uint8_t  u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;

/* Vectores de excepción del 68000 (índices en la tabla de 0x000000). El núcleo los usa, así que los define la placa. Este
 * arcade usa las IRQ autovector de nivel 2, 3 y 4 (líneas 240, 128 y 32 del cuadro). */
enum {
    VEC_SSP = 0, VEC_RESET = 1, VEC_BUS = 2, VEC_ADDRESS = 3, VEC_ILLEGAL = 4, VEC_ZERODIV = 5,
    VEC_CHK = 6, VEC_TRAPV = 7, VEC_PRIV = 8, VEC_TRACE = 9, VEC_LINEA = 10, VEC_LINEF = 11,
    VEC_SPURIOUS = 24, VEC_AUTO1 = 25,  /* nivel n: VEC_AUTO1 + n - 1 */
    VEC_TRAP0 = 32, VEC_COUNT = 64
};

/* Programa del 68000: 0x000000-0x03FFFF, dos archivos de 128 KB entrelazados por byte */
#define SB_ROM_TAM      0x40000u
/* RAM de trabajo: 0x100000-0x103FFF */
#define SB_RAM_BASE     0x100000u
#define SB_RAM_TAM      0x4000u
/* Paleta: 256 palabras en 0x600000-0x6001FF */
#define SB_PAL_BASE     0x600000u
#define SB_PAL_TAM      0x200u
/* RAM de sprites del Kaneko Pandora: 0x700000-0x701FFF. Cada palabra guarda un byte (el bajo de lo que se escribe) y se lee
 * duplicado en las dos mitades */
#define SB_SPR_BASE     0x700000u
#define SB_SPR_VENTANA  0x2000u
#define SB_SPR_TAM      0x1000u
/* RAM del Z80: 0x8000-0x87FF */
#define SB_ZRAM_BASE    0x8000u
#define SB_ZRAM_TAM     0x800u
#define SB_Z80_HZ       6000000u
#define SB_YM_HZ        41666u          /* las muestras del YM3812: 3 MHz / 72, entero como en MAME */
#define SB_AUD_HZ       48000u          /* la salida mono */
#define SB_FLUJO_ANILLO 8192u           /* muestras del YM3812 guardadas (potencia de 2) */
#define SB_AUD_ANILLO   16384u          /* muestras de salida sin leer (potencia de 2) */
/* Programa del Z80 (sbros-4.29, 32 KB) y gráficos de sprites (sbros-1.41, 512 KB) */
#define SB_ZROM_TAM     0x8000u
#define SB_GFX_TAM      0x80000u

typedef struct Snowbros {
    M68k cpu;                   /* registros del 68000 */
    u64  cyc;                   /* ciclos del 68000 desde el reset */
    void *jb;                   /* jmp_buf del paso actual (el error de dirección vuelve ahí) */
    u32  exc_count[VEC_COUNT];  /* excepciones atendidas por vector (estadística) */
    u32 *trace;                 /* NULL: sin traza de código */
    u8   ram[SB_RAM_TAM];       /* RAM de trabajo */
    u8   pal[SB_PAL_TAM];       /* paleta, big-endian */
    u8   pal_escrita[SB_PAL_TAM / 2]; /* 1 si el 68000 ya escribió esa entrada (ver snowbros_video.c) */
    u8   spr[SB_SPR_TAM];       /* RAM de sprites, un byte por palabra */
    u8   spr_vblank[SB_SPR_TAM]; /* la que había al empezar el vblank: la que se dibuja */
    u32  unmapped;              /* accesos a direcciones sin dispositivo (se cuentan, no se atienden) */
    u32  ult_sin_dispositivo;   /* última dirección de esos accesos (para diagnóstico) */

    /* E/S */
    u8   dip_a, dip_b;          /* interruptores DIP (byte bajo de DSW1 y DSW2) */
    u8   p1, p2;                /* mandos, activos altos: bits 0-6 = arriba, abajo, izquierda, derecha, B1, B2, B3 */
    u8   monedas;               /* bits 0-2 = moneda 1, 2 y 3 (activos altos) */
    u8   start;                 /* bits 0-1 = start 1 y 2 */
    u8   tilt;
    u8   latch_z80;             /* lo que el 68000 dejó para el Z80 */
    u8   latch_68k;             /* lo que el Z80 deja para el 68000 */
    u8   volteo;                /* último byte alto escrito en 0x400000 */

    /* sonido (snowbros_sonido.c) */
    Z80      z80;
    u8       zram[SB_ZRAM_TAM];
    u64      zt;                /* ciclos T del Z80 desde el reset */
    Opl2Temp opl;               /* temporizadores del YM3812, en ciclos T del Z80 */
    u8       opl_dir;           /* registro elegido */
    u8       opl_reg[256];
    /* La instrucción del Z80 en curso y lo que escribió en la RAM, para la foto del oráculo (ver snowbros_sonido_foto) */
    u64      z_ins_ini;
    u8       z_ins_ciclos, z_tras_escribir, z_escritas;
    struct { u16 dir; u8 antes; } z_escrita[2];
    u8       latch_pendiente;   /* línea de la NMI: el Z80 no ha leído lo que dejó el 68000 */
    Opl2     ym;                /* la síntesis del YM3812 */
    float    ym_f[SB_FLUJO_ANILLO];     /* sus muestras, 1 = fondo de escala */
    u64      ym_n;              /* generadas */
    Lofi     rs_ym;             /* de la frecuencia del chip a la de la salida */
    int16_t  salida[SB_AUD_ANILLO];     /* mono */
    u64      aud_n, aud_leidas;
    u64      mezclas;           /* hechas: la k-ésima es la del instante k / 50 s */
    int      z_es_t;            /* ciclo de la instrucción en curso en que cae su acceso a un puerto */
    u32      z_sin_dispositivo;
    u16      z_ult_sin_dispositivo;

    /* control de cuadro e IRQ (snowbros_placa.c) */
    u64  cuadros;               /* fotogramas de vídeo terminados */
    u64  fin_cuadro;            /* ciclo en que empieza el vblank siguiente */
    int  evento;                /* siguiente IRQ de este cuadro por pedir */
    u8   irq_pend;              /* bit n = la línea de nivel n está pedida */
    u64  irq_ciclo[5];          /* ciclo en que se pidió cada una */
    u64  irq_hasta;             /* hasta qué ciclo ve una IRQ la instrucción que terminó */
    u64  ins_ini;               /* ciclo en que empezó la instrucción en curso */
    u16  ins_op;                /* su código */
    u32  entradas, entradas_vistas; /* entradas a una IRQ, para saber si el paso fue una */
    u32  irq_por_nivel[8];      /* estadística */
    u64  wd_ini;                /* ciclo del último toque al perro guardián */
    u8   wd_armado;             /* MAME lo arma con el primer toque */
    u32  wd_reinicios;          /* reinicios que provocó */
    u8   reinicio_wd;           /* 1 si el último snowbros_despues reinició el 68000 (lo mira el código recompilado) */
    u64  met_c0;                /* ciclo en que empezó lo que el código recompilado aún no ha anotado en la métrica */

    /* ganchos de medida (NULL si no se usan) */
    void (*al_tocar_wd)(struct Snowbros *g);
    void (*al_leer_vector)(struct Snowbros *g, int nivel);

    /* Las ROM van al final: el estado guardado copia lo que hay antes */
    u8   rom[SB_ROM_TAM];       /* programa, en el orden del bus (big-endian) */
    u8   zrom[SB_ZROM_TAM];     /* programa del Z80 */
    u8   gfx[SB_GFX_TAM];       /* gráficos de sprites (8x8x4 empaquetado, los lee el vídeo en G4) */
} Snowbros;

/* Las esperas no cambian nada: el bus ya cuenta sus 4 ciclos por acceso */
static inline void m68k_idle(Snowbros *g, uint32_t n) { g->cyc += n; }

#endif
