/*
 * TMNT2 (Teenage Mutant Ninja Turtles: Turtles in Time, Konami 1991): estado de la placa que ve el 68000. El núcleo común
 * (nucleos/m68k) lo toma por M68K_HOST_HEADER (m68k_host.h). Mapa según MAME 0.289 (tmnt2_main_map, en
 * src/mame/konami/tmnt2.cpp); está resumido en la ficha (juegos/tmnt2/ficha.md).
 *
 * G1 (CPU y ROM): la ROM del 68000, su RAM de trabajo y el bus.
 * G2 (arranque): las entradas, las monedas, la EEPROM, el perro guardián, la IRQ de nivel 4 y el control de cuadro. La paleta, los
 * sprites, los registros de sprites, la prioridad y el chip de tiles son memoria que se guarda y se lee, sin lógica (hasta G4); la
 * protección 053990 guarda lo que se le escribe (hasta G4); el sonido (el Z80 y el K053260) es de G5.
 * G3 (recompilación): met_c0, para la métrica del código recompilado (tmnt2_recomp.h).
 * G4 (vídeo): el búfer de sprites del K053245, la protección 053990 (tmnt2_prot.c: arma sprites en la RAM de sprites) y el renderizador
 * (tmnt2_video.c).
 */
#ifndef TMNT2_H
#define TMNT2_H

#include <stddef.h>
#include <stdint.h>

#include "eeprom_er5911.h"
#include "m68k.h"
#include "metrica.h"

typedef uint8_t  u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;

/* Vectores de excepción del 68000 (índices en la tabla de 0x000000). El núcleo los usa, así que los define la placa. En
 * este arcade, VEC_AUTO1 + 3 es el nivel 4: la IRQ del K052109 (MAME: irq_handler -> M68K_IRQ_4). */
enum {
    VEC_SSP = 0, VEC_RESET = 1, VEC_BUS = 2, VEC_ADDRESS = 3, VEC_ILLEGAL = 4, VEC_ZERODIV = 5,
    VEC_CHK = 6, VEC_TRAPV = 7, VEC_PRIV = 8, VEC_TRACE = 9, VEC_LINEA = 10, VEC_LINEF = 11,
    VEC_SPURIOUS = 24, VEC_AUTO1 = 25,  /* nivel n: VEC_AUTO1 + n - 1 */
    VEC_TRAP0 = 32, VEC_COUNT = 64
};

/* Programa del 68000: la ventana de ROM es 0x000000-0x0FFFFF (MAME: map(0x000000, 0x0fffff).rom() y ROM_REGION de
 * 0x100000), pero los cuatro archivos de 128 KB solo llenan 0x000000-0x07FFFF; el resto se lee como 0 (medido en MAME). */
#define TMNT2_ROM_TAM    0x100000u
#define TMNT2_ROM_DATOS  0x080000u
/* RAM principal: 0x104000-0x107FFF */
#define TMNT2_RAM_BASE   0x104000u
#define TMNT2_RAM_TAM    0x4000u
/* Programa del Z80 (063b01.2f, 64 KB) y muestras del K053260 (063b06.1d, 2 MB) */
#define TMNT2_ZROM_TAM       0x10000u
#define TMNT2_KMUESTRAS_TAM  0x200000u

/* Tiempo del arcade (MAME: 68000 a 32 MHz / 2 = 16 MHz; pantalla de 384 x 264 píxeles a 6 MHz = 24 MHz / 4, vblank desde la
 * línea 240; como Sunset Riders) */
#define TMNT2_RELOJ_68000   16000000u
#define TMNT2_CICLOS_LINEA  1024u                                  /* 384 píxeles a 6 MHz = 64 µs = 1024 ciclos */
#define TMNT2_LINEAS        264u
#define TMNT2_CICLOS_CUADRO (TMNT2_LINEAS * TMNT2_CICLOS_LINEA)    /* 270336 ciclos por cuadro (~59,19 Hz) */
#define TMNT2_CICLOS_VBLANK (240u * TMNT2_CICLOS_LINEA)            /* IRQ 4 del K052109 al empezar el vblank */
/* Fase del vblank: el primer vblank cae a un periodo del reset (TMNT2_CICLOS_CUADRO ciclos) y los siguientes cada periodo, sin
 * deriva: el primer cuadro de la placa empieza, en tiempo nominal, TMNT2_CICLOS_FASE ciclos después del reset */
#define TMNT2_CICLOS_FASE   (TMNT2_CICLOS_CUADRO - TMNT2_CICLOS_VBLANK)     /* 24 líneas */
#define TMNT2_CICLOS_WATCHDOG 48000000u     /* 3 s sin tocar el watchdog: reinicio (valor por defecto de MAME) */

typedef struct Tmnt2 {
    M68k cpu;                   /* registros del 68000 */
    u64  cyc;                   /* ciclos del 68000 desde el reset */
    void *jb;                   /* jmp_buf del paso actual (el error de dirección vuelve ahí) */
    u32  exc_count[VEC_COUNT];  /* excepciones atendidas por vector (estadística) */
    u32 *trace;                 /* NULL: sin traza de código */
    u8   rom[TMNT2_ROM_TAM];    /* programa, en el orden del bus (big-endian) */
    u8   ram[TMNT2_RAM_TAM];    /* RAM principal */
    u8   zrom[TMNT2_ZROM_TAM];  /* programa del Z80 (G5) */
    u8   kmuestras[TMNT2_KMUESTRAS_TAM];   /* muestras del K053260 (G5) */
    u32  unmapped;              /* accesos a direcciones sin dispositivo (se cuentan, no se atienden) */
    u32  ult_sin_dispositivo;   /* última dirección de esos accesos (para diagnóstico) */

    /* Memoria de dispositivos que aún no tienen lógica (G4): lo que escribe el juego, tal cual */
    u8   pal[0x1000];           /* paleta 0x140000-0x140FFF */
    u8   spr[0x4000];           /* RAM de sprites 0x180000-0x183FFF */
    u8   k52109[0x4000];        /* chip de tiles 0x600000-0x603FFF: byte par en [0..0x1FFF], byte impar en [0x2000..] */
    u8   k53244[0x20];          /* registros de sprites 0x5A0000 */
    u16  k53245_buf[0x400];     /* búfer de sprites del K053245: lo llena el registro 6 del K053244 (G4) y lo vacía el 7 */
    u8   k53251[0x10];          /* prioridad 0x5C0700 (solo bytes impares) */
    u8   k53260[4];             /* K053260 0x5C0600: latches del lado del 68000 (solo bytes impares); el Z80 es de G5 */
    u8   ram1c[0x80];           /* 0x1C0500-0x1C057F */
    u8   prot[0x20];            /* chip de protección 053990, 0x1C0800-0x1C081F (solo escritura): lo escrito, tal cual (G4) */
    u8   reg_1c0200;            /* último valor escrito en 0x1C0200 (atenuación y banco de sprites: G4) */
    u8   reg_1c0300;            /* último valor escrito en 0x1C0300 (monedas, RMRD y atenuación: G4) */

    /* E/S */
    Er5911 eeprom;              /* EEPROM ER5911 de 8 bits: 0x1C0102 (lectura) y 0x1C0200 (escritura) */
    u8   irq_k52109;            /* registro 0x1D00 del K052109: bit 2 = IRQ de vblank */
    u8   pulsado[4];            /* P1-P4: bits como el puerto; 1 = pulsado */
    u8   monedas;               /* COINS: bits 0-3 monedas 1-4, bits 4-7 servicios 1-4; 1 = pulsado */
    u8   servicio;              /* bit 7 del puerto de la EEPROM (servicio, sin rebote) */

    /* Tiempo y cuadros */
    u64  cuadro_ini;            /* ciclo en que empezó el cuadro actual */
    u64  wd_ultimo;             /* ciclo del último toque al watchdog */
    u8   reinicio_wd;           /* 1 si el último tmnt2_despues reinició el 68000 */
    int  vblank_hecho;          /* 1 si ya se emitió la IRQ de este cuadro */
    u32  cuadros;               /* cuadros de vídeo terminados */
    u64  met_c0;                /* G3: ciclo en que empezó la instrucción que corre el código recompilado (para la métrica) */
    struct Tmnt2Video *video;   /* G4: NULL, o el renderizador (tmnt2_video.h): toma una foto del vídeo al empezar el cuadro y el vblank */

    /* Estadística (tmnt2run y las pruebas) */
    u32  est_irq;               /* IRQ 4 emitidas (vblank con IRQ habilitada) */
    u32  est_irq_ack;           /* veces que el juego baja el bit 2 de 0x1D00 */
    u32  est_irq_reg_w;         /* escrituras al registro 0x1D00 del K052109 */
    u32  est_wd_toques;         /* toques al watchdog (escrituras y lecturas de 0x1C0400) */
    u32  est_wd_reset;          /* reinicios por watchdog */
    u32  est_prot_escrituras;   /* escrituras al chip de protección */
    u32  est_prot_sprites;      /* G4: sprites que la protección escribió en la RAM de sprites (órdenes 0x82 completas) */
    u32  est_prot_ignoradas;    /* G4: disparos de la protección con otra orden (se ignoran, como MAME) */
    u32  est_sonido;            /* accesos del 68000 a 0x5C0600-0x5C0605 (latches y kludge) */
    u32  est_sin_logica;        /* lecturas de E/S de solo escritura o sin lógica */
} Tmnt2;

/* Las esperas no cambian nada: el bus ya cuenta sus 4 ciclos por acceso */
static inline void m68k_idle(Tmnt2 *g, uint32_t n) { g->cyc += n; }

#endif
