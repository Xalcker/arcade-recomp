/*
 * Sunset Riders: estado de la placa que ve el 68000. El núcleo (nucleos/m68k) lo toma por
 * M68K_HOST_HEADER (m68k_host.h). Mapa según MAME (ssriders_main_map, src/mame/konami/tmnt2.cpp).
 * En F2: ROM, RAM, entradas, monedas, EEPROM, watchdog, IRQ de nivel 4 y la protección 0x1C0800.
 * El sonido (F2, adelantado): el Z80 con sus latches, su NMI y su IRQ (ss_sonido.c); las voces y el
 * YM2151 y el audio (F5). La paleta, los sprites y el chip de tiles son memoria sin lógica hasta F4.
 */
#ifndef SS_H
#define SS_H

#include <stddef.h>
#include <stdio.h>
#include <stdint.h>

#include "m68k.h"
#include "metrica.h"
#include "eeprom_er5911.h"
#include "z80.h"
#include "opm.h"
#include "k260.h"

/* Muestras del K053260 (064e06.1d): 1 MB */
#define SS_KMUESTRAS_TAM 0x100000u

typedef uint8_t  u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;

/* Vectores de excepción del 68000 (índices en la tabla de 0x000000). El núcleo los usa, así que los
 * define la placa, como en GENRecomp (gen/src/runtime/gen.h). En el arcade, VEC_AUTO1 + 3 es el nivel 4. */
enum {
    VEC_SSP = 0, VEC_RESET = 1, VEC_BUS = 2, VEC_ADDRESS = 3, VEC_ILLEGAL = 4, VEC_ZERODIV = 5,
    VEC_CHK = 6, VEC_TRAPV = 7, VEC_PRIV = 8, VEC_TRACE = 9, VEC_LINEA = 10, VEC_LINEF = 11,
    VEC_SPURIOUS = 24, VEC_AUTO1 = 25,  /* nivel n: VEC_AUTO1 + n - 1 */
    VEC_TRAP0 = 32, VEC_COUNT = 64
};

/* Programa del 68000: 0x000000-0x0BFFFF (768 KB, cuatro archivos entrelazados por byte) */
#define SS_ROM_SIZE 0xC0000u
/* RAM principal: 0x104000-0x107FFF */
#define SS_RAM_BASE 0x104000u
#define SS_RAM_SIZE 0x4000u

/* Tiempo del arcade (MAME: 68000 a 16 MHz; pantalla de 384 x 264 píxeles a 6 MHz, vblank desde la línea 240) */
#define SS_CICLOS_LINEA   1024u                              /* 384 píxeles a 6 MHz = 64 µs = 1024 ciclos */
#define SS_LINEAS         264u
#define SS_CICLOS_CUADRO  (SS_LINEAS * SS_CICLOS_LINEA)      /* 270336 ciclos por cuadro (~59,19 Hz) */
#define SS_CICLOS_VBLANK  (240u * SS_CICLOS_LINEA)           /* IRQ 4 del K052109 al empezar el vblank */
/* Fase del vblank: en MAME el primer vblank cae a un periodo del reset (SS_CICLOS_CUADRO ciclos) y los siguientes cada
 * periodo, sin deriva. Por eso el primer cuadro de la placa empieza, en tiempo nominal, SS_CICLOS_FASE ciclos después del
 * reset (su línea 240 es el ciclo SS_CICLOS_CUADRO) y los demás cada SS_CICLOS_CUADRO desde ahí, sin sumar lo que se pasa
 * la última instrucción de cada cuadro. */
#define SS_CICLOS_FASE    (SS_CICLOS_CUADRO - SS_CICLOS_VBLANK)                /* 24 líneas */
#define SS_AUD_ANILLO 8192u                                  /* muestras estéreo que guarda el anillo de audio (~0,15 s) */
#define SS_CICLOS_WATCHDOG 48000000u                         /* 3 s sin tocar el watchdog: reinicio (valor por defecto de MAME) */

typedef struct Ss {
    M68k cpu;                   /* registros del 68000 */
    u64  cyc;                   /* ciclos del 68000 desde el reset */
    void *jb;                   /* jmp_buf del paso actual (el error de dirección vuelve ahí) */
    u32  exc_count[64];         /* excepciones atendidas por vector (estadística) */
    u32 *trace;                 /* NULL, o por palabra de ROM: 0 = no ejecutada; si no, $80000000 | dirección */
    u8   rom[SS_ROM_SIZE];      /* programa, en el orden del bus (big-endian) */
    u8   ram[SS_RAM_SIZE];      /* RAM principal */
    u32  unmapped;              /* accesos a direcciones sin dispositivo (se cuentan, no se atienden) */
    u32  ult_sin_dispositivo;   /* última dirección de esos accesos (para diagnóstico) */

    /* Memoria de dispositivos que aún no tienen lógica (F4): lo que escribe el juego, tal cual */
    u8   pal[0x1000];           /* paleta 0x140000-0x140FFF */
    u8   spr[0x4000];           /* RAM de sprites 0x180000-0x183FFF */
    u8   k52109[0x4000];        /* chip de tiles 0x600000-0x603FFF: byte par en [0..0x1FFF], byte impar en [0x2000..] */
    u8   k53244[0x20];          /* registros de sprites 0x5A0000 */
    u8   k53251[0x20];          /* prioridad 0x5C0700 (solo bytes impares) */
    u16  k53245_buf[0x400];     /* búfer de sprites del K053245 (128 sprites de 8 palabras): se copia de la RAM al tocar el registro 6 */
    struct SsVideo *video;      /* NULL, o el renderizador (ss_video.h): toma una foto del vídeo al empezar el cuadro y el vblank */
    u8   k53260[4];             /* K053260 0x5C0600: latches y estado (solo bytes impares); lado del Z80 en ss_sonido.c */
    u8   ram1c[0x80];           /* 0x1C0500-0x1C057F */
    u8   reg_1c0200;            /* último valor escrito en 0x1C0200 (dimmer y banco de sprites: F4) */
    u8   reg_1c0300;            /* último valor escrito en 0x1C0300 (monedas, RMRD, dimmer: F4) */

    /* Sonido (ss_sonido.c): el Z80 a 8 MHz (1 T = 2 ciclos del 68000) con su memoria de MAME */
    Z80  z80;                   /* registros del Z80 (núcleo común de retrorecomp) */
    u8   zrom[0x10000];         /* 064e01.2f: se leen 0x0000-0xEFFF */
    u8   zram[0x800];           /* RAM del Z80: 0xF000-0xF7FF */
    u8   ym_dir;                /* YM2151: registro elegido (escritura en 0xF800) */
    Opm  opm;                   /* YM2151: registros y voces (nucleos/ym2151/opm.c) */
    u8   ym_estado;             /* YM2151: flags de los timers A (bit 0) y B (bit 1); los lee el Z80 en 0xF801 */
    u64  ym_a_proximo;          /* ciclo del 68000 del siguiente desbordamiento del timer A (~0: parado) */
    u64  ym_b_proximo;          /* igual para el timer B */
    u64  ym_a_resto;            /* parte fraccionaria (en 1/SS_CLK_YM de ciclo del 68000) que arrastra el timer A de un periodo al siguiente */
    u64  ym_b_resto;            /* igual para el timer B */
    u64  ym_ocupado_fin;        /* ciclo del 68000 hasta el que el YM2151 está ocupado tras una escritura (bit 7 del estado) */
    u64  zreloj;                /* tiempo del Z80 en ciclos del 68000 */
    u8   nmi_linea;             /* línea NMI vista desde el K053260: 1 hasta que el Z80 escriba 0xFC00 */
    u8   z80_en_paso;           /* 1 mientras corre una instrucción del Z80 */
    u8   nmi_rearme;            /* 1 si la instrucción escribió 0xFC00: se aplica al acabar, en el ciclo de la escritura */
    u64  nmi_fin;               /* hasta cuándo el K053260 no puede pedir NMI (4 T tras escribir 0xFC00) */
    u32  k_disparo;             /* disparos del temporizador del K053260 ya procesados */
    u64  k_proximo;             /* ciclo del 68000 del siguiente disparo del temporizador */
    K260 k260;                  /* K053260: voces, teclas y modo que escribe el Z80 (núcleo común, nucleos/k053260) */
    u8   kmuestras[SS_KMUESTRAS_TAM];   /* 064e06.1d: muestras del K053260 */

    /* Audio: una muestra cada 64 ciclos del reloj de los chips (55930 Hz, estéreo), generada al ritmo del Z80 */
    u64  aud_n;                 /* muestras generadas desde el encendido */
    int16_t aud_anillo[2 * SS_AUD_ANILLO];   /* últimas muestras (izquierda, derecha) para quien las lea */
    u64  aud_leidas;            /* muestras que ya entregó ss_audio_leer */

    /* E/S */
    Er5911 eeprom;              /* EEPROM ER5911 de 8 bits: 0x1C0102 (lectura) y 0x1C0200 (escritura) */
    u8   irq_k52109;            /* registro 0x1D00 del K052109: bit 2 = IRQ de vblank */
    u8   pulsado[4];            /* P1-P4: bits como el puerto; 1 = pulsado */
    u8   monedas;               /* COINS: bit 0 moneda 1, bit 1 moneda 2, bit 4 servicio 1, bit 5 servicio 2 */
    u8   servicio;              /* bit 7 del puerto de la EEPROM (servicio, sin rebote) */

    /* Tiempo y cuadros */
    u64  cuadro_ini;            /* ciclo en que empezó el cuadro actual */
    u64  wd_ultimo;            /* ciclo del último toque al watchdog */
    u8   reinicio_wd;          /* 1 si el último ss_despues reinició el 68000 (lo lee el código recompilado) */
    u64  met_c0;               /* ciclo en que empezó la instrucción en curso del código recompilado (métrica) */
    int  vblank_hecho;          /* 1 si ya se emitió la IRQ de este cuadro */
    u32  cuadros;

    /* Estadística (sscheck y las pruebas) */
    u32  est_irq;               /* IRQ 4 emitidas (vblank con IRQ habilitada) */
    u32  est_irq_ack;           /* veces que el juego baja el bit 2 de 0x1D00 */
    u32  est_irq_reg_w;         /* escrituras al registro 0x1D00 del K052109 */
    u32  irq_reg_pc, irq_reg_val; /* PC y valor de la última escritura a 0x1D00 */
    u32  est_wd_toques;         /* toques al watchdog (escrituras y lecturas de 0x1C0400) */
    u32  est_wd_reset;          /* reinicios por watchdog */
    u32  est_prot_lecturas;     /* lecturas de 0x1C0800 (todas) */
    u32  est_prot_desconocida;  /* lecturas de 0x1C0800 con un comando que la simulación no conoce */
    u32  prot_pc, prot_cmd;     /* PC y comando de la última lectura desconocida */
    u32  est_prot_prio;         /* escrituras a 0x1C0802 (prioridad de sprites: se aplica en F4) */
    u32  est_sonido;            /* accesos del 68000 a 0x5C0600-0x5C0605 (latches y kludge) */
    u32  est_z80_nmi;           /* NMI pendientes creados por el K053260 (aceptados por el Z80) */
    u32  est_z80_irq;           /* escrituras del 68000 al kludge 0x5C0604 (piden la IRQ del Z80) */
    u32  est_z80_irq_acep;      /* IRQ del Z80 aceptadas */
    u32  est_z80_latch;         /* lecturas del Z80 de los latches del 68000 (0xFA00-0xFA01) */
    u32  est_z80_estado;        /* escrituras del Z80 al estado para el 68000 (0xFA02-0xFA03) */
    u32  est_z80_ym;            /* accesos al YM2151 (0xF800-0xF801) */
    u32  est_z80_sin_dispositivo; /* accesos del Z80 a direcciones o puertos sin dispositivo */
    u16  z80_ult_sin_dispositivo; /* última de esas direcciones */
    u32  est_sin_logica;        /* accesos a E/S mapeada sin lógica (se leen 0xFFFF) */
} Ss;

/* Las esperas no cambian nada: el bus ya cuenta sus 4 ciclos por acceso */
static inline void m68k_idle(Ss *g, uint32_t n) { g->cyc += n; }

/* Encendido: carga la EEPROM (eeprom: 128 bytes, o NULL para una borrada) y hace el reset */
void ss_encender(Ss *g, const u8 *eeprom);

/* Reset de la placa: reinicia el 68000 (SSP y PC de los vectores 0 y 1), la EEPROM en espera, el
 * watchdog y la IRQ. No borra la RAM ni los datos de la EEPROM, como un reinicio real. */
void ss_reset(Ss *g);

#endif
