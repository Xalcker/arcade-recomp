/*
 * La placa de Konami que comparten TMNT2 (Turtles in Time) y Sunset Riders (MAME: src/mame/konami/tmnt2.cpp): 68000, Z80,
 * K053260, YM2151, EEPROM ER5911, K052109, K053244/K053245 y K053251. Aquí va lo que ven las dos; lo propio de cada juego
 * está en juegos/<id>/src, empezando por su kt2_juego.h, que este archivo incluye y que define:
 *
 *   KT2_ROM_TAM, KT2_ROM_DATOS  la ventana de ROM del 68000 y los bytes que de verdad llenan los archivos
 *   KT2_KMUESTRAS_TAM           las muestras del K053260
 *   KT2_SPRITES_TAM             la región de sprites de MAME
 *   KT2_ANCHO, KT2_X0           el área visible (la línea de arriba, en las dos, es la 16)
 *   y las diferencias de comportamiento entre las dos placas, cada una con su comentario
 *   struct Kt2                  el estado de la placa, con los campos en el orden en que van en el estado guardado
 *
 * El núcleo del 68000 (nucleos/m68k) toma este tipo por M68K_HOST_HEADER (m68k_host.h).
 */
#ifndef KT2_H
#define KT2_H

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
 * estos arcades, VEC_AUTO1 + 3 es el nivel 4: la IRQ del K052109 (MAME: irq_handler -> M68K_IRQ_4). */
enum {
    VEC_SSP = 0, VEC_RESET = 1, VEC_BUS = 2, VEC_ADDRESS = 3, VEC_ILLEGAL = 4, VEC_ZERODIV = 5,
    VEC_CHK = 6, VEC_TRAPV = 7, VEC_PRIV = 8, VEC_TRACE = 9, VEC_LINEA = 10, VEC_LINEF = 11,
    VEC_SPURIOUS = 24, VEC_AUTO1 = 25,  /* nivel n: VEC_AUTO1 + n - 1 */
    VEC_TRAP0 = 32, VEC_COUNT = 64
};

/* RAM principal: 0x104000-0x107FFF */
#define KT2_RAM_BASE   0x104000u
#define KT2_RAM_TAM    0x4000u
/* Programa del Z80 (64 KB) y tiles del K052109 (1 MB en los dos juegos; los sprites, KT2_SPRITES_TAM) */
#define KT2_ZROM_TAM   0x10000u
#define KT2_TILES_TAM  0x100000u
/* Sonido (MAME: tmnt2_state::tmnt2 y ssriders_state::ssriders): el Z80 a 8 MHz (1 T = 2 ciclos del 68000) y el YM2151 y el
 * K053260 a 3,579545 MHz, que generan una muestra cada 64 ciclos de su reloj (55930 Hz). Los timers A y B del YM2151 y el
 * temporizador del K053260 cuentan en ese reloj. */
#define KT2_CLK_K053260    3579545u
#define KT2_CLK_YM         3579545u
#define KT2_AUD_FRECUENCIA 55930u
#define KT2_AUD_ANILLO     8192u      /* muestras estéreo que guarda el anillo de audio (~0,15 s) */

/* Tiempo del arcade (MAME: 68000 a 32 MHz / 2 = 16 MHz; pantalla de 384 x 264 píxeles a 6 MHz = 24 MHz / 4, vblank desde
 * la línea 240) */
#define KT2_RELOJ_68000   16000000u
#define KT2_CICLOS_LINEA  1024u                                  /* 384 píxeles a 6 MHz = 64 µs = 1024 ciclos */
#define KT2_LINEAS        264u
#define KT2_CICLOS_CUADRO (KT2_LINEAS * KT2_CICLOS_LINEA)        /* 270336 ciclos por cuadro (~59,19 Hz) */
#define KT2_CICLOS_VBLANK (240u * KT2_CICLOS_LINEA)              /* IRQ 4 del K052109 al empezar el vblank */
/* Fase del vblank: en MAME el primer vblank cae a un periodo del reset (KT2_CICLOS_CUADRO ciclos) y los siguientes cada
 * periodo, sin deriva. Por eso el primer cuadro de la placa empieza, en tiempo nominal, KT2_CICLOS_FASE ciclos después del
 * reset (su línea 240 es el ciclo KT2_CICLOS_CUADRO) y los demás cada KT2_CICLOS_CUADRO desde ahí, sin sumar lo que se
 * pasa la última instrucción de cada cuadro. */
#define KT2_CICLOS_FASE   (KT2_CICLOS_CUADRO - KT2_CICLOS_VBLANK)     /* 24 líneas */
#define KT2_CICLOS_WATCHDOG 48000000u     /* 3 s sin tocar el watchdog: reinicio (valor por defecto de MAME) */

typedef struct Kt2 Kt2;

/* --- Los tramos de struct Kt2 que las dos placas tienen iguales ---
 * El estado guardado es la estructura tal cual, así que el orden de los campos de cada juego no se puede cambiar: cada
 * kt2_juego.h arma la suya con estos tramos y con sus campos propios. */

#define KT2_CAMPOS_CPU                                                                                              \
    M68k cpu;                   /* registros del 68000 */                                                          \
    u64  cyc;                   /* ciclos del 68000 desde el reset */                                              \
    void *jb;                   /* jmp_buf del paso actual (el error de dirección vuelve ahí) */                   \
    u32  exc_count[VEC_COUNT];  /* excepciones atendidas por vector (estadística) */                               \
    u32 *trace;                 /* NULL, o por palabra de ROM: 0 = no ejecutada; si no, $80000000 | dirección */   \
    u8   rom[KT2_ROM_TAM];      /* programa, en el orden del bus (big-endian) */                                   \
    u8   ram[KT2_RAM_TAM];      /* RAM principal */

/* Accesos sin dispositivo y la memoria de los chips de vídeo tal como la escribe el juego */
#define KT2_CAMPOS_MEMORIA                                                                                          \
    u32  unmapped;              /* accesos a direcciones sin dispositivo (se cuentan, no se atienden) */           \
    u32  ult_sin_dispositivo;   /* última dirección de esos accesos (para diagnóstico) */                          \
    u8   pal[0x1000];           /* paleta 0x140000-0x140FFF */                                                     \
    u8   spr[0x4000];           /* RAM de sprites 0x180000-0x183FFF */                                             \
    u8   k52109[0x4000];        /* chip de tiles 0x600000-0x603FFF: byte par en [0..0x1FFF], impar en [0x2000..] */ \
    u8   k53244[0x20];          /* registros de sprites 0x5A0000 */

#define KT2_CAMPOS_PUERTOS                                                                                          \
    u8   k53260[4];             /* K053260 0x5C0600: latches y estado (solo bytes impares); el lado del Z80 está en \
                                 * kt2_sonido.c */                                                                 \
    u8   ram1c[0x80];           /* 0x1C0500-0x1C057F */

#define KT2_CAMPOS_REG_1C                                                                                           \
    u8   reg_1c0200;            /* último valor escrito en 0x1C0200 (atenuación y banco de sprites) */             \
    u8   reg_1c0300;            /* último valor escrito en 0x1C0300 (monedas, RMRD y atenuación) */

/* Sonido (kt2_sonido.c): el Z80 con su RAM, el YM2151 y la línea NMI que ve desde el K053260 */
#define KT2_CAMPOS_Z80_YM                                                                                           \
    u8   zram[0x800];           /* RAM del Z80: 0xF000-0xF7FF */                                                   \
    u8   ym_dir;                /* YM2151: registro elegido (escritura en 0xF800) */                               \
    Opm  opm;                   /* YM2151: registros y voces (nucleos/ym2151) */                                   \
    u8   ym_estado;             /* YM2151: flags de los timers A (bit 0) y B (bit 1); los lee el Z80 en 0xF801 */  \
    u64  ym_a_proximo;          /* ciclo del 68000 del siguiente desbordamiento del timer A (~0: parado) */        \
    u64  ym_b_proximo;          /* igual para el timer B */                                                        \
    u64  ym_a_resto;            /* parte fraccionaria (en 1/KT2_CLK_YM de ciclo del 68000) que arrastra el timer A \
                                 * de un periodo al siguiente */                                                   \
    u64  ym_b_resto;            /* igual para el timer B */                                                        \
    u64  ym_ocupado_fin;        /* ciclo del 68000 hasta el que el YM2151 está ocupado tras una escritura (bit 7    \
                                 * del estado) */                                                                  \
    u64  zreloj;                /* tiempo del Z80 en ciclos del 68000 */                                           \
    u8   nmi_linea;             /* línea NMI vista desde el K053260: 1 hasta que el Z80 escriba 0xFC00 */

#define KT2_CAMPOS_K260                                                                                             \
    u32  k_disparo;             /* disparos del temporizador del K053260 ya procesados */                          \
    u64  k_proximo;             /* ciclo del 68000 del siguiente disparo del temporizador */                       \
    K260 k260;                  /* K053260: voces, teclas y modo que escribe el Z80 (nucleos/k053260) */

/* Audio: una muestra cada 64 ciclos del reloj de los chips (55930 Hz, estéreo), generada al ritmo del Z80 */
#define KT2_CAMPOS_AUDIO                                                                                            \
    u64  aud_n;                 /* muestras generadas desde el encendido */                                        \
    int16_t aud_anillo[2 * KT2_AUD_ANILLO];   /* últimas muestras (izquierda, derecha) para quien las lea */       \
    u64  aud_leidas;            /* muestras que ya entregó kt2_audio_leer */

#define KT2_CAMPOS_ENTRADAS                                                                                         \
    Er5911 eeprom;              /* EEPROM ER5911 de 8 bits: 0x1C0102 (lectura) y 0x1C0200 (escritura) */           \
    u8   irq_k52109;            /* registro 0x1D00 del K052109: bit 2 = IRQ de vblank */                           \
    u8   pulsado[4];            /* P1-P4: bits como el puerto; 1 = pulsado */                                      \
    u8   monedas;               /* COINS: bits 0-3 monedas 1-4, bits 4-7 servicios 1-4; 1 = pulsado */             \
    u8   servicio;              /* bit 7 del puerto de la EEPROM (servicio, sin rebote) */

#define KT2_CAMPOS_EST_IRQ                                                                                          \
    u32  est_irq;               /* IRQ 4 emitidas (vblank con IRQ habilitada) */                                   \
    u32  est_irq_ack;           /* veces que el juego baja el bit 2 de 0x1D00 */                                   \
    u32  est_irq_reg_w;         /* escrituras al registro 0x1D00 del K052109 */

#define KT2_CAMPOS_EST_WD                                                                                           \
    u32  est_wd_toques;         /* toques al watchdog (escrituras y lecturas de 0x1C0400) */                       \
    u32  est_wd_reset;          /* reinicios por watchdog */

#define KT2_CAMPOS_EST_SONIDO                                                                                       \
    u32  est_sonido;            /* accesos del 68000 a 0x5C0600-0x5C0605 (latches y kludge) */                     \
    u32  est_z80_nmi;           /* NMI pendientes creados por el K053260 (aceptados por el Z80) */                 \
    u32  est_z80_irq;           /* escrituras del 68000 al kludge 0x5C0604 (piden la IRQ del Z80) */               \
    u32  est_z80_irq_acep;      /* IRQ del Z80 aceptadas */                                                        \
    u32  est_z80_latch;         /* lecturas del Z80 de los latches del 68000 (0xFA00-0xFA01) */                    \
    u32  est_z80_estado;        /* escrituras del Z80 al estado para el 68000 (0xFA02-0xFA03) */                   \
    u32  est_z80_ym;            /* accesos al YM2151 (0xF800-0xF801) */                                            \
    u32  est_z80_sin_dispositivo; /* accesos del Z80 a direcciones o puertos sin dispositivo */                    \
    u16  z80_ult_sin_dispositivo; /* última de esas direcciones */                                                  \
    u32  est_sin_logica;        /* accesos a E/S mapeada sin lógica (se lee lo de una dirección sin dispositivo) */

#include "kt2_juego.h"

/* Las esperas no cambian nada: el bus ya cuenta sus 4 ciclos por acceso */
static inline void m68k_idle(Kt2 *g, uint32_t n) { g->cyc += n; }

#endif
