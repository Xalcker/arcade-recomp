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
#include "konami_sonido.h"
#include "m68k.h"
#include "m68k_vectores.h"      /* VEC_AUTO1 + 3 es el nivel 4: la IRQ del K052109 (MAME: irq_handler -> M68K_IRQ_4) */
#include "metrica.h"
#include "planificador.h"
#include "z80.h"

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
/* Sonido (nucleos/konami_sonido, con lo que dice z80_host.h): el Z80 a 8 MHz y el YM2151 y el K053260 a 3,579545 MHz */
#define KT2_CLK_CHIPS      3579545u

/* Tiempo del arcade (MAME: 68000 a 32 MHz / 2 = 16 MHz). La pantalla está en kt2_maquina.c; esto es para la E/S que mira en qué
 * línea va, contada desde que empieza el cuadro */
#define KT2_RELOJ_68000   16000000u
#define KT2_CICLOS_LINEA  1024u                                  /* 384 píxeles a 6 MHz = 64 µs = 1024 ciclos */
#define KT2_CICLOS_CUADRO (264u * KT2_CICLOS_LINEA)              /* 270336 ciclos por cuadro (~59,19 Hz) */
#define KT2_CICLOS_VBLANK (240u * KT2_CICLOS_LINEA)

typedef struct Kt2 Kt2;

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
    u8   ram1c[0x80];           /* 0x1C0500-0x1C057F */

#define KT2_CAMPOS_REG_1C                                                                                           \
    u8   reg_1c0200;            /* último valor escrito en 0x1C0200 (atenuación y banco de sprites) */             \
    u8   reg_1c0300;            /* último valor escrito en 0x1C0300 (monedas, RMRD y atenuación) */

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
    u32  est_sin_logica;        /* accesos a E/S mapeada sin lógica (se lee lo de una dirección sin dispositivo) */

#include "kt2_juego.h"

/* Las esperas no cambian nada: el bus ya cuenta sus 4 ciclos por acceso */
static inline void m68k_idle(Kt2 *g, uint32_t n) { g->cyc += n; }

#endif
