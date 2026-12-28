/*
 * CPS1 (Capcom, 1988): la placa, sin nada de ningún juego (eso va en su <id>_juego.c; ver cps1_juego.h). Aquí está lo que ve el
 * 68000; el núcleo común (nucleos/m68k) lo toma por M68K_HOST_HEADER (m68k_host.h). Mapa según MAME 0.289 (cps1.cpp, main_map):
 *
 *   0x000000-0x3FFFFF  ROM de programa (lo que no tiene chip se lee como 0)
 *   0x800000-0x8001FF  E/S, CPS-A, CPS-B y latches de sonido (cps1_es.h; cambia de un set a otro)
 *   0x900000-0x92FFFF  RAM de vídeo (192 KiB)
 *   0xFF0000-0xFFFFFF  RAM de trabajo (64 KiB)
 *
 * Dos piratas (sf2m10 y sf2ceupl) tienen además RAM en 0xE00000-0xEFFFFF y en 0xFEFF00-0xFEFFFF, sin espejos (medido
 * en MAME).
 *
 * Los últimos juegos llevan otra placa de sonido, que ocupa 0xF00000-0xF1FFFF (cps1_qsound.h).
 *
 * La única interrupción es la de vblank, de nivel 2 (cps1_placa.h). El dibujo del CPS-A y el CPS-B está en cps1_video.h, y
 * el sonido (Z80, YM2151 y OKI), en cps1_sonido.h.
 */
#ifndef CPS1_H
#define CPS1_H

#include <stddef.h>
#include <stdint.h>

#include "m68k.h"
#include "m68k_vectores.h"      /* la IRQ de vblank es la de nivel 2 (VEC_AUTO1 + 1) */
#include "metrica.h"
#include "planificador.h"

typedef uint8_t  u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;

/* Regiones de ROM con los tamaños de MAME. La de gráficos depende del juego (6 MiB en los SF2, 8 MiB en sfzch): se
 * reserva al cargar. */
#define CPS1_PROG_TAM     0x400000u
#define CPS1_Z80_TAM      0x28000u     /* 32 KiB fijos en 0 y lo demás desde 0x10000 (ROM_CONTINUE): 32 KiB o, con ROM de 128, 96 */
#define CPS1_OKI_TAM      0x40000u

#define CPS1_RAM_BASE     0xFF0000u
#define CPS1_RAM_TAM      0x10000u
#define CPS1_VRAM_BASE    0x900000u
#define CPS1_VRAM_TAM     0x30000u
/* La RAM extra de algunos piratas, en un solo bloque: primero la de 0xE00000 y detrás la de 0xFEFF00 */
#define CPS1_EXT_TAM      0x100000u
#define CPS1_EXT2_TAM     0x100u

#define CPS1_ES_BASE      0x800000u
#define CPS1_ES_TAM       0x200u

/* Dibujo (cps1_video.h): la paleta interna (6 páginas de 512 colores) y la tabla de sprites (256 de 4 palabras) */
#define CPS1_PALETA_TAM   0xC00
#define CPS1_OBJ_PALABRAS 0x400

/* Botones de un jugador, un bit cada uno. Los ocho primeros van en el orden de IN1; dónde lee el juego los botones 4 a 6
 * lo dice el perfil de la placa (cps1_es.c) */
enum {
    CPS1_DER = 0x001, CPS1_IZQ = 0x002, CPS1_ABA = 0x004, CPS1_ARR = 0x008,
    CPS1_B1 = 0x010, CPS1_B2 = 0x020, CPS1_B3 = 0x040, CPS1_B4 = 0x080, CPS1_B5 = 0x100, CPS1_B6 = 0x200,
    CPS1_START = 0x400
};
#define CPS1_JUGADORES 4        /* el 3 y el 4, solo en las placas que los tienen (Cps1Placa.extra) */

struct Cps1Placa;               /* cps1_es.h */
struct Cps1VideoCfg;            /* cps1_video.h */
struct Cps1Sonido;              /* cps1_sonido.h */
struct Cps1QSound;              /* cps1_qsound.h */

typedef struct Cps1 {
    M68k cpu;                   /* registros del 68000 */
    u64  cyc;                   /* ciclos del 68000 desde el reset */
    void *jb;                   /* jmp_buf del paso actual (el error de dirección vuelve ahí) */
    u32  exc_count[VEC_COUNT];  /* excepciones atendidas por vector (estadística) */
    u32 *trace;                 /* NULL: sin traza de código */

    u8   rom[CPS1_PROG_TAM];    /* programa, en el orden del bus (big-endian) */
    u8   ram[CPS1_RAM_TAM];     /* RAM de trabajo */
    u8   vram[CPS1_VRAM_TAM];   /* RAM de vídeo */
    u8   zrom[CPS1_Z80_TAM];    /* programa del Z80 */
    u8   oki[CPS1_OKI_TAM];     /* muestras del OKI MSM6295 */
    u8  *gfx;                   /* gráficos (lo reserva el cargador; cps1_liberar lo suelta) */
    u32  gfx_tam;
    u8  *ext;                   /* RAM extra, o NULL si la placa del set no la tiene (también la reserva el cargador) */

    u32  unmapped;              /* accesos a direcciones sin dispositivo (se cuentan, no se atienden) */
    u32  ult_sin_dispositivo;   /* última dirección de esos accesos (para diagnóstico) */

    /* Lo que pone el cargador según el juego y el set */
    const struct Cps1Placa *placa;  /* dónde está cada cosa de la E/S; NULL: sin E/S */
    const ArcadeMaquina *maquina;   /* con el 68000 a 10 o a 12 MHz */

    /* E/S */
    u16  pulsado[CPS1_JUGADORES];   /* CPS1_DER... */
    u8   monedas;               /* bit j: la moneda j está entrando */
    u8   servicio, prueba;
    u8   dip[3];                /* los interruptores A, B y C, como se leen. Los de fábrica los pone el cargador */
    u8   ctl_monedas;           /* byte alto de 0x800030: contadores (bits 0-1) y entrada de monedas abierta (bits 2-3) */
    u8   monedas_abiertas;      /* ctl_monedas en el último vblank: ahí decide MAME si la moneda que entra se ve */
    u8   ctl_extra, extra_abiertas;     /* lo mismo para las monedas 3 y 4 (Cps1Placa.extra_cierre) */
    u16  cps_a[0x20];
    u16  cps_b[0x20];
    u8   latch[2];              /* órdenes para el Z80 (0x800181 y 0x800189) */

    /* Dibujo (cps1_video.h) */
    const struct Cps1VideoCfg *video;   /* lo pone el cargador; NULL: no se dibuja ni se copia la paleta */
    u16  paleta[CPS1_PALETA_TAM];       /* la del CPS-B: se copia de la RAM de vídeo al escribir su base */
    u16  obj[CPS1_OBJ_PALABRAS];        /* la tabla de sprites copiada en el último vblank */

    /* El sonido, que reserva el cargador: uno de los dos, o los dos a NULL si no lo hay */
    struct Cps1Sonido *son;     /* con el YM2151 y el OKI (cps1_sonido.h) */
    struct Cps1QSound *qs;      /* con el QSound, y lo que viene en su placa (cps1_qsound.h) */

    /* Tiempo (cps1_placa.h) */
    Planificador plan;          /* el cuadro y la IRQ (placas/comun) */
    u64  cuadros;               /* cuadros de vídeo terminados */
    u64  ins_ini;               /* ciclo en que empezó la instrucción que está por ejecutarse */
    u16  ins_op;                /* y su código */
    u64  irq_hasta;             /* la última instrucción atiende una IRQ puesta en este ciclo o antes (nucleos/m68k_irq) */
    u64  met_c0;                /* ciclo en que empezó lo que el código recompilado aún no ha anotado en la métrica */
} Cps1;

static inline void m68k_idle(Cps1 *g, uint32_t n) { g->cyc += n; }

#endif
