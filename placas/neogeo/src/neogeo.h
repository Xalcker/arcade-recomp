/*
 * Neo Geo MVS (SNK): la placa de un cartucho, como la «neobase» de MAME 0.289 (snk/neogeo.cpp). El núcleo común del 68000
 * (nucleos/m68k) la toma por M68K_HOST_HEADER (m68k_host.h) y el del Z80 por z80_host.h.
 *
 * El 68000 corre a 12 MHz la BIOS del sistema (0xC00000) y el programa del cartucho (0x000000); el Z80, a 4 MHz, el programa de sonido,
 * con un YM2610; el LSPC dibuja sprites y una capa fija de 8 x 8. El mapa está en neogeo_bus.c, y los tiempos, en neogeo_placa.c.
 */
#ifndef NEOGEO_H
#define NEOGEO_H

#include <stddef.h>
#include <stdint.h>

#include "m68k.h"
#include "m68k_vectores.h"
#include "metrica.h"
#include "planificador.h"
#include "reparto.h"
#include "upd4990a.h"
#include "lofi.h"
#include "ym2610.h"
#include "z80_tramos.h"

typedef uint8_t  u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;

/* Relojes: el maestro de 24 MHz entre 2, 6 y 4 */
#define NG_RELOJ            12000000u
#define NG_Z80_HZ           4000000u
#define NG_YM_HZ            8000000u
#define NG_PIXEL_HZ         6000000u
/* La pantalla: 384 x 264 puntos y 768 ciclos del 68000 por línea. El cuadro empieza en el vblank (línea 240 de MAME) */
#define NG_LINEA_CICLOS     768u
#define NG_LINEAS           264u
#define NG_LINEA_VBLANK     240u
#define NG_ANCHO            320
#define NG_ALTO             224
#define NG_PRIMERA_VISIBLE  16u
#define NG_CUADRO_CICLOS    ((uint64_t)NG_LINEA_CICLOS * NG_LINEAS)
#define NG_AUD_HZ           48000u
#define NG_MEZCLAS_HZ       50u                     /* las veces por segundo que MAME mezcla el sonido */
#define NG_FM_HZ            (NG_YM_HZ / 144u)       /* las muestras del YM2610: 55555 Hz */
#define NG_FLUJO_ANILLO     4096u                   /* las del chip que aún no se mezclan (unas 1111 por mezcla) */
#define NG_AUD_ANILLO       8192u                   /* las mezcladas que aún no se entregan, estéreo */

/* El reparto del tiempo (placas/comun/src/reparto.h), en attosegundos como MAME */
enum { NG_CPU_68000, NG_CPU_Z80, NG_CPUS };
/* Cada temporizador de MAME corta el tramo: la línea (de los sprites), los tres de las IRQ, los del YM2610, el del reloj y la mezcla del
 * sonido */
enum { NG_R_LINEA, NG_R_VBLANK, NG_R_RECARGA, NG_R_POSICION, NG_R_YM, NG_R_RTC, NG_R_MEZCLA };
/* Lo que una CPU pide y entra al terminar el tramo: cortarlo nada más, el byte para el Z80, el byte para el 68000 y el modo del YM2610 */
enum { NG_A_CORTE, NG_A_LATCH, NG_A_RESPUESTA, NG_A_MODO_YM };
enum { NG_L_NMI, NG_L_IRQ };

#define NG_AS_68000     ((u64)(REPARTO_SEGUNDO / NG_RELOJ))
#define NG_AS_YM        ((u64)(REPARTO_SEGUNDO / NG_YM_HZ))
#define NG_AS_PUNTO     ((u64)(REPARTO_SEGUNDO / NG_PIXEL_HZ))
#define NG_AS_MAESTRO   ((u64)(REPARTO_SEGUNDO / 24000000u))
#define NG_AS_LINEA     (NG_AS_PUNTO * 384u)
#define NG_AS_CUADRO    (NG_AS_LINEA * NG_LINEAS)

/* La BIOS: 128 KB en 0xC00000, con espejos */
#define NG_BIOS_BASE        0xC00000u
#define NG_BIOS_TAM         0x20000u
/* El programa del cartucho: la ventana fija, de 1 MB. Los cartuchos con más, por bancos, todavía no caben */
#define NG_ROM_TAM          0x100000u
/* RAM de trabajo (0x100000) y RAM con pila (0xD00000) */
#define NG_RAM_BASE         0x100000u
#define NG_RAM_TAM          0x10000u
#define NG_SRAM_BASE        0xD00000u
#define NG_SRAM_TAM         0x10000u
/* Paleta: dos bancos de 4096 colores de 16 bits, en 0x400000 */
#define NG_PAL_BASE         0x400000u
#define NG_PAL_BANCO        0x2000u
#define NG_PAL_TAM          (2u * NG_PAL_BANCO)
/* VRAM del LSPC: 64 KB lentos y 4 KB rápidos, en palabras */
#define NG_VRAM_PALABRAS    0x8800u
/* RAM del Z80: 0xF800-0xFFFF */
#define NG_ZRAM_BASE        0xF800u
#define NG_ZRAM_TAM         0x800u
/* Gráficos de la capa fija (de la BIOS y del cartucho), tabla de zoom y BIOS de sonido */
#define NG_FIJA_TAM         0x20000u
#define NG_ZOOM_TAM         0x20000u
#define NG_SM1_TAM          0x20000u
/* El programa del Z80 del cartucho, como lo arma MAME: los primeros 64 KB y detrás el archivo entero */
#define NG_M1_MAX           0x90000u

/* Lo que escribe el latch del sistema (un HC259): cada bit, una señal */
enum {
    NG_LATCH_SOMBRA,            /* 0: toda la pantalla más oscura */
    NG_LATCH_VECTORES,          /* 1: los vectores salen del cartucho, no de la BIOS */
    NG_LATCH_TARJETA1,          /* 2 a 4: la tarjeta de memoria */
    NG_LATCH_TARJETA2,
    NG_LATCH_TARJETA_REG,
    NG_LATCH_CARTUCHO,          /* 5: el Z80 y la capa fija usan las ROM del cartucho */
    NG_LATCH_SRAM,              /* 6: la RAM con pila se puede escribir */
    NG_LATCH_PALETA             /* 7: el banco de la paleta */
};

typedef struct Neogeo {
    M68k cpu;                   /* registros del 68000 */
    u64  cyc;                   /* ciclos del 68000 desde el encendido */
    void *jb;                   /* jmp_buf del paso actual (el error de dirección vuelve ahí) */
    u32  exc_count[VEC_COUNT];  /* excepciones atendidas por vector (estadística) */
    u32 *trace;                 /* NULL: sin traza de código */
    u8   ram[NG_RAM_TAM];
    u8   sram[NG_SRAM_TAM];     /* se conserva al apagar (NVRAM) */
    u8   pal[NG_PAL_TAM];       /* los dos bancos, big-endian */
    u16  vram[NG_VRAM_PALABRAS];
    u8   zram[NG_ZRAM_TAM];
    u32  unmapped;              /* accesos a direcciones sin dispositivo (se cuentan, no se atienden) */
    u32  ult_sin_dispositivo;

    /* E/S */
    u8   dip;                   /* el banco de interruptores (DSW) */
    u8   p1, p2;                /* mandos, activos altos: bits 0-7 = arriba, abajo, izquierda, derecha, A, B, C, D */
    u8   start;                 /* bits 0 y 2 = Start 1 y 2; 1 y 3, Select */
    u8   monedas;               /* bits 0 y 1 = monedas 1 y 2 (activas altas) */
    u8   servicio;              /* la moneda de servicio */
    u8   prueba;                /* el botón de prueba del gabinete */
    u8   latch;                 /* las 8 señales del latch del sistema (NG_LATCH_*) */
    u8   latch_z80;             /* lo que el 68000 dejó para el Z80 */
    u8   latch_pendiente;       /* 1: el Z80 no lo ha leído */
    u8   latch_68k;             /* lo que el Z80 deja para el 68000 */
    u8   nmi_abierta;           /* el Z80 habilitó su NMI */
    u8   linea_nmi;             /* la que ve: pendiente y habilitada */

    /* LSPC (neogeo_video.c) */
    u16  vram_dir, vram_lectura, vram_modulo;
    u8   anim_vel, anim_apagada, anim_cont, anim_cuenta;
    u8   irq2_ctrl;             /* bits 4 a 7: habilita, carga al escribir, recarga en el vblank y repite */
    u32  contador;              /* la recarga del temporizador de la posición de pantalla, en puntos */
    u64  linea;                 /* la siguiente que falta por hacer, contada desde el encendido */
    u64  parse_desde;           /* desde qué línea se arma la lista de sprites (la primera 0 tras el reinicio) */

    Upd4990a rtc;

    /* sonido (neogeo_sonido.c) */
    Z80Tramos z;
    u8   zbanco[4];             /* las ventanas de 0xF000, 0xE000, 0xC000 y 0x8000 */
    int  z_es;                  /* ciclo de la instrucción en curso en que cae su acceso a un puerto */
    u32  z_sin_dispositivo;
    u16  z_ult_sin_dispositivo;
    Ym2610 ym;
    u8   ym_irq;                /* la línea IRQ del YM2610 como la ve el reparto */
    u64  ym_modo_t;             /* cuándo se escribió el modo que todavía no entra, en ciclos del chip */
    Lofi rs_fm;                 /* de la FM y el ADPCM al altavoz */
    float fm_i[NG_FLUJO_ANILLO], fm_d[NG_FLUJO_ANILLO], ssg[NG_FLUJO_ANILLO];
    u64  mezclas;               /* las hechas desde el encendido */
    u64  aud_n;                 /* muestras estéreo mezcladas */
    u64  aud_leidas;            /* muestras estéreo entregadas */
    int16_t aud[2 * NG_AUD_ANILLO];

    /* tiempo */
    Reparto rep;                /* el del 68000 y el Z80, como MAME (neogeo_placa.c) */
    u64  corte_en;              /* si el 68000 cortó el tramo, el ciclo en que termina ese acceso; 0 si no */
    u64  cuadros;               /* fotogramas de vídeo terminados */
    Planificador plan;          /* el cuadro, las IRQ y el perro guardián (placas/comun) */
    u64  irq_hasta;             /* hasta qué ciclo ve una IRQ la instrucción que terminó */
    u64  ins_ini;               /* ciclo en que empezó la instrucción en curso */
    u16  ins_op;                /* su código */
    u64  met_c0;                /* ciclo en que empezó lo que el código recompilado aún no ha anotado en la métrica */

    /* para medir (NULL si no se usa) */
    void (*al_leer_vector)(struct Neogeo *g, int nivel);

    /* Las ROM van al final: el estado guardado copia lo que hay antes */
    u8   rom[NG_ROM_TAM];       /* programa del cartucho, en el orden del bus (big-endian) */
    u8   bios[NG_BIOS_TAM];     /* BIOS del sistema, igual */
    u8   fija_bios[NG_FIJA_TAM];        /* sfix.sfix */
    u8   fija[NG_FIJA_TAM];             /* la capa fija del cartucho (S1) */
    u32  fija_tam;                      /* lo que mide la del cartucho (potencia de 2) */
    u8   zoom[NG_ZOOM_TAM];             /* 000-lo.lo */
    u8   sm1[NG_SM1_TAM];               /* la BIOS de sonido */
    u8   m1[NG_M1_MAX];                 /* el programa de sonido del cartucho */
    u32  m1_tam;
    u8  *sprites;               /* los gráficos de los sprites, ya descodificados: un byte por punto */
    u32  sprites_mascara;       /* su tamaño, potencia de 2, menos 1 */
    u8  *adpcm_a, *adpcm_b;
    u32  adpcm_a_tam, adpcm_b_tam;

    /* La imagen del cuadro en curso: no es del estado, se vuelve a dibujar línea por línea */
    u8   imagen[NG_ANCHO * NG_ALTO * 3];
} Neogeo;

/* Las esperas no cambian nada: el bus ya cuenta sus 4 ciclos por acceso */
static inline void m68k_idle(Neogeo *g, uint32_t n) { g->cyc += n; }

/* La señal n del latch del sistema */
static inline int ng_latch(const Neogeo *g, int n) { return g->latch >> n & 1; }

#endif
