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
 * G5 (sonido): el Z80 con su mapa, el YM2151, el K053260 (las voces y el NMI que pide al Z80), los latches con el 68000 y el audio
 * mezclado (tmnt2_sonido.c).
 */
#ifndef TMNT2_H
#define TMNT2_H

#include <stddef.h>
#include <stdint.h>

#include "eeprom_er5911.h"
#include "k260.h"
#include "m68k.h"
#include "metrica.h"
#include "opm.h"
#include "z80.h"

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
/* Sonido (MAME: tmnt2_state::tmnt2): el Z80 a 8 MHz (1 T = 2 ciclos del 68000) y el YM2151 y el K053260 a 3,579545 MHz, que
 * generan una muestra cada 64 ciclos de su reloj (55930 Hz). Los timers A y B del YM2151 y el temporizador del K053260 cuentan en
 * ese reloj. */
#define TMNT2_CLK_K053260    3579545u
#define TMNT2_CLK_YM         3579545u
#define TMNT2_AUD_FRECUENCIA 55930u
#define TMNT2_AUD_ANILLO     8192u      /* muestras estéreo que guarda el anillo de audio (~0,15 s) */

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
    u8   zrom[TMNT2_ZROM_TAM];  /* programa del Z80 (063b01.2f): se leen 0x0000-0xEFFF */
    u8   kmuestras[TMNT2_KMUESTRAS_TAM];   /* muestras del K053260 (063b06.1d) */
    u32  unmapped;              /* accesos a direcciones sin dispositivo (se cuentan, no se atienden) */
    u32  ult_sin_dispositivo;   /* última dirección de esos accesos (para diagnóstico) */

    /* Memoria de dispositivos que aún no tienen lógica (G4): lo que escribe el juego, tal cual */
    u8   pal[0x1000];           /* paleta 0x140000-0x140FFF */
    u8   spr[0x4000];           /* RAM de sprites 0x180000-0x183FFF */
    u8   k52109[0x4000];        /* chip de tiles 0x600000-0x603FFF: byte par en [0..0x1FFF], byte impar en [0x2000..] */
    u8   k53244[0x20];          /* registros de sprites 0x5A0000 */
    u16  k53245_buf[0x400];     /* búfer de sprites del K053245: lo llena el registro 6 del K053244 (G4) y lo vacía el 7 */
    u8   k53251[0x10];          /* prioridad 0x5C0700 (solo bytes impares) */
    u8   k53260[4];             /* K053260 0x5C0600: latches y estado (solo bytes impares); el lado del Z80 está en tmnt2_sonido.c */
    u8   ram1c[0x80];           /* 0x1C0500-0x1C057F */
    u8   prot[0x20];            /* chip de protección 053990, 0x1C0800-0x1C081F (solo escritura): lo escrito, tal cual (G4) */
    u8   reg_1c0200;            /* último valor escrito en 0x1C0200 (atenuación y banco de sprites: G4) */
    u8   reg_1c0300;            /* último valor escrito en 0x1C0300 (monedas, RMRD y atenuación: G4) */

    /* Sonido (G5, tmnt2_sonido.c): el Z80 a 8 MHz (1 T = 2 ciclos del 68000) con su memoria de MAME */
    Z80  z80;                   /* registros del Z80 (núcleo común nucleos/z80) */
    u8   zram[0x800];           /* RAM del Z80: 0xF000-0xF7FF */
    u8   ym_dir;                /* YM2151: registro elegido (escritura en 0xF800) */
    Opm  opm;                   /* YM2151: registros y voces (núcleo común nucleos/ym2151) */
    u8   ym_estado;             /* YM2151: flags de los timers A (bit 0) y B (bit 1); los lee el Z80 en 0xF801 */
    u64  ym_a_proximo;          /* ciclo del 68000 del siguiente desbordamiento del timer A (~0: parado) */
    u64  ym_b_proximo;          /* igual para el timer B */
    u64  ym_a_resto;            /* parte fraccionaria (en 1/TMNT2_CLK_YM de ciclo del 68000) que arrastra el timer A de un periodo al siguiente */
    u64  ym_b_resto;            /* igual para el timer B */
    u64  ym_ocupado_fin;        /* ciclo del 68000 hasta el que el YM2151 está ocupado tras una escritura (bit 7 del estado) */
    u64  zreloj;                /* tiempo del Z80 en ciclos del 68000 */
    u8   nmi_linea;             /* línea NMI vista desde el K053260: 1 hasta que el Z80 escriba 0xFC00 */
    u64  nmi_fin;               /* hasta cuándo el K053260 no puede pedir NMI (4 T tras escribir 0xFC00) */
    u8   z80_en_paso;           /* 1 mientras corre una instrucción del Z80 */
    u8   nmi_rearme;            /* 1 si la instrucción escribió 0xFC00: se aplica al acabar, en el ciclo de la escritura */
    u32  k_disparo;             /* disparos del temporizador del K053260 ya procesados */
    u64  k_proximo;             /* ciclo del 68000 del siguiente disparo del temporizador */
    K260 k260;                  /* K053260: voces, teclas y modo que escribe el Z80 (núcleo común nucleos/k053260) */
    /* Audio: una muestra cada 64 ciclos del reloj de los chips (55930 Hz, estéreo), generada al ritmo del Z80 */
    u64  aud_n;                 /* muestras generadas desde el encendido */
    int16_t aud_anillo[2 * TMNT2_AUD_ANILLO];   /* últimas muestras (izquierda, derecha) para quien las lea */
    u64  aud_leidas;            /* muestras que ya entregó tmnt2_audio_leer */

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
    u32  est_z80_nmi;           /* G5: NMI pendientes creados por el K053260 (aceptados por el Z80) */
    u32  est_z80_irq;           /* escrituras del 68000 al kludge 0x5C0604 (piden la IRQ del Z80) */
    u32  est_z80_irq_acep;      /* IRQ del Z80 aceptadas */
    u32  est_z80_latch;         /* lecturas del Z80 de los latches del 68000 (0xFA00-0xFA01) */
    u32  est_z80_estado;        /* escrituras del Z80 al estado para el 68000 (0xFA02-0xFA03) */
    u32  est_z80_ym;            /* accesos al YM2151 (0xF800-0xF801) */
    u32  est_z80_sin_dispositivo; /* accesos del Z80 a direcciones o puertos sin dispositivo */
    u16  z80_ult_sin_dispositivo; /* última de esas direcciones */
    u32  est_sin_logica;        /* lecturas de E/S de solo escritura o sin lógica */
} Tmnt2;

/* Las esperas no cambian nada: el bus ya cuenta sus 4 ciclos por acceso */
static inline void m68k_idle(Tmnt2 *g, uint32_t n) { g->cyc += n; }

#endif
