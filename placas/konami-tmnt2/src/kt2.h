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
#include "lofi.h"
#include "m68k.h"
#include "m68k_vectores.h"      /* VEC_AUTO1 + 3 es el nivel 4: la IRQ del K052109 (MAME: irq_handler -> M68K_IRQ_4) */
#include "metrica.h"
#include "opm.h"
#include "planificador.h"
#include "z80.h"
#include "z80_escritura.h"

typedef uint8_t  u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;

/* RAM principal: 0x104000-0x107FFF */
#define KT2_RAM_BASE   0x104000u
#define KT2_RAM_TAM    0x4000u
/* Programa del Z80 (64 KB) y tiles del K052109 (1 MB en los dos juegos; los sprites, KT2_SPRITES_TAM) */
#define KT2_ZROM_TAM   0x10000u
#define KT2_TILES_TAM  0x100000u
/* Sonido (MAME: tmnt2_state::tmnt2 y ssriders_state::ssriders): el Z80 a 8 MHz (1 T = 2 ciclos del 68000) y el YM2151 y el
 * K053260 a 3,579545 MHz, que generan una muestra cada 64 ciclos de su reloj. Los timers A y B del YM2151 y el temporizador del
 * K053260 cuentan en ese reloj. */
#define KT2_CLK_K053260    3579545u
#define KT2_CLK_YM         3579545u
#define KT2_CHIPS_HZ       55930u     /* las muestras de cada chip, sin la fracción, como en MAME */
#define KT2_FLUJO          4096u      /* las que se guardan de cada uno (potencia de 2) */
#define KT2_AUD_FRECUENCIA 48000u     /* la salida */
#define KT2_AUD_ANILLO     8192u      /* muestras estéreo que guarda el anillo de audio (~0,17 s; potencia de 2) */

/* Tiempo del arcade (MAME: 68000 a 32 MHz / 2 = 16 MHz). La pantalla está en kt2_maquina.c; esto es para la E/S que mira en qué
 * línea va, contada desde que empieza el cuadro */
#define KT2_RELOJ_68000   16000000u
#define KT2_CICLOS_LINEA  1024u                                  /* 384 píxeles a 6 MHz = 64 µs = 1024 ciclos */
#define KT2_CICLOS_CUADRO (264u * KT2_CICLOS_LINEA)              /* 270336 ciclos por cuadro (~59,19 Hz) */
#define KT2_CICLOS_VBLANK (240u * KT2_CICLOS_LINEA)

typedef struct Kt2 Kt2;

/* La instrucción del Z80 que está corriendo, o la última que corrió (kt2_sonido.c) */
typedef struct {
    u64 limite;                 /* dónde acaba la franja de tiempo que corre, en ciclos del 68000 */
    u8  en_curso;
    u8  op[2], mas;             /* sus dos primeros códigos, y las T que se suman a sus escrituras */
    u8  lecturas, escrituras;   /* las que ya hizo */
    u8  toco, para;             /* 1 si ya tocó un chip; 1 si lo toca después del límite y hay que deshacerla */
    u8  debe;                   /* 1 si la anterior se deshizo: es la primera de la franja siguiente */
    u8  justo;                  /* 1 si puede cruzar el límite: guarda lo que había en la RAM */
    u8  guardadas;
    struct { u64 ciclo; u16 dir; u8 antes; } guardada[2];
} Kt2Paso;

/* --- Los tramos de struct Kt2 que las dos placas tienen iguales ---
 * El estado guardado es la estructura tal cual: al cambiar los campos hay que subir KT2_ESTADO_VERSION. Cada
 * kt2_juego.h arma la suya con estos tramos y con sus campos propios. */

#define KT2_CAMPOS_CPU                                                                                              \
    M68k cpu;                   /* registros del 68000 */                                                          \
    u64  cyc;                   /* ciclos del 68000 desde el reset */                                              \
    u64  ins_ini;               /* el ciclo en que empezó la instrucción que está por ejecutarse */                \
    u16  ins_op;                /* su código */                                                                    \
    u64  irq_hasta;             /* la última instrucción atiende una IRQ puesta en este ciclo o antes */           \
    void *jb;                   /* jmp_buf del paso actual (el error de dirección vuelve ahí) */                   \
    void (*al_leer_vector)(struct Kt2 *g, int nivel);       /* para medir; NULL si no se usa */                    \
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
    Kt2Paso paso;               /* su instrucción en curso */                                                      \
    u8   nmi_linea;             /* línea NMI vista desde el K053260: 1 hasta que el Z80 escriba 0xFC00 */          \
    u64  nmi_fin;               /* hasta cuándo el K053260 no puede pedir NMI (4 T tras escribir 0xFC00) */

#define KT2_CAMPOS_K260                                                                                             \
    u32  k_disparo;             /* disparos del temporizador del K053260 ya procesados */                          \
    u64  k_proximo;             /* ciclo del 68000 del siguiente disparo del temporizador */                       \
    K260 k260;                  /* K053260: voces, teclas y modo que escribe el Z80 (nucleos/k053260) */

/* Audio: las muestras de cada chip, generadas al ritmo del Z80, y la mezcla */
#define KT2_CAMPOS_AUDIO                                                                                            \
    float ym_flujo[2][KT2_FLUJO], k_flujo[2][KT2_FLUJO];    /* las últimas de cada uno (izquierda y derecha) */    \
    u64  ym_n, k_n;             /* las que lleva cada uno desde el encendido */                                    \
    Lofi rs;                    /* de su frecuencia a la de la salida */                                           \
    u64  mezclas;               /* la mezcla k-ésima es la del instante k / 50 s */                                \
    u64  aud_n;                 /* muestras mezcladas desde el encendido */                                        \
    int16_t aud_anillo[2 * KT2_AUD_ANILLO];   /* últimas muestras (izquierda, derecha) para quien las lea */       \
    u64  aud_leidas;            /* muestras que ya entregó kt2_audio_leer */

#define KT2_CAMPOS_ENTRADAS                                                                                         \
    Er5911 eeprom;              /* EEPROM ER5911 de 8 bits: 0x1C0102 (lectura) y 0x1C0200 (escritura) */           \
    u8   irq_k52109;            /* registro 0x1D00 del K052109: bit 2 = IRQ de vblank */                           \
    u8   pulsado[4];            /* P1-P4: bits como el puerto; 1 = pulsado */                                      \
    u8   monedas;               /* COINS: bits 0-3 monedas 1-4, bits 4-7 servicios 1-4; 1 = pulsado */             \
    u8   servicio;              /* bit 7 del puerto de la EEPROM (servicio, sin rebote) */

#define KT2_CAMPOS_EST_IRQ                                                                                          \
    u32  est_irq_ack;           /* veces que el juego baja el bit 2 de 0x1D00 */                                   \
    u32  est_irq_reg_w;         /* escrituras al registro 0x1D00 del K052109 */

#define KT2_CAMPOS_EST_WD                                                                                           \
    u32  est_wd_toques;         /* toques al watchdog (escrituras y lecturas de 0x1C0400) */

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
