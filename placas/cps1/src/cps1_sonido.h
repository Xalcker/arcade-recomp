/*
 * La placa de sonido de CPS1: un Z80 a 3,579545 MHz (nucleos/z80) con un YM2151 al mismo reloj (nucleos/ym2151) y un OKI
 * MSM6295 a 1 MHz (nucleos/okim6295). Mapa según MAME 0.289 (sub_map de cps1.cpp):
 *
 *   0x0000-0x7FFF  ROM                       0x8000-0xBFFF  banco de ROM (2 x 16 KiB)
 *   0xD000-0xD7FF  RAM                       0xF000-0xF001  YM2151
 *   0xF002         OKI                       0xF004         banco (bit 0)
 *   0xF006         pin 7 del OKI (bit 0)     0xF008, 0xF00A los dos latches que escribe el 68000
 *
 * El banco solo tiene un bit también con una ROM de 128 KiB (megamana, rockmanj; medido en MAME): lo que pasa de 0x18000 no se ve.
 * Lo demás se lee como 0. La IRQ del Z80 es la de los temporizadores del YM2151.
 *
 * Tiempo: en ciclos del Z80 desde el reset (los del YM2151 también). El ciclo c del 68000 es el ciclo c x 3579545 / su reloj
 * del Z80. El Z80 no puede tocar nada del 68000, así que va por detrás: se lleva hasta poco antes del vblank una vez por cuadro, y lo que el
 * 68000 escribe en los latches se guarda con su instante. Cada acceso del Z80 a los chips cae en el ciclo de su instrucción en
 * que el chip lo ve.
 *
 * Audio: el altavoz de la placa es mono, a 48000 Hz, mezclado como MAME (YM2151 izquierdo y derecho a 0,35 y OKI a 0,30, con su
 * remuestreador, nucleos/remuestreo, 50 veces por segundo).
 *
 * Los últimos juegos llevan otra placa de sonido (cps1_qsound.h). La placa CPS1 no lo distingue: las funciones de aquí sirven para la que haya.
 */
#ifndef CPS1_SONIDO_H
#define CPS1_SONIDO_H

#include "cps1.h"
#include "lofi.h"
#include "okim6295.h"
#include "opm.h"
#include "opm_temporizadores.h"
#include "z80.h"

#define CPS1_Z80_HZ       3579545u
#define CPS1_YM_HZ        55930u        /* 3579545 / 64, entero como en MAME */
#define CPS1_OKI_RELOJ    1000000u
#define CPS1_AUD_HZ       48000u
#define CPS1_ZRAM_TAM     0x800u
#define CPS1_LATCH_COLA   256u
#define CPS1_FLUJO_ANILLO 8192u         /* muestras guardadas de cada chip (potencia de 2) */
#define CPS1_AUD_ANILLO   16384u        /* muestras de salida sin leer (potencia de 2) */

typedef struct Cps1Sonido {
    Z80 z80;
    u8  zram[CPS1_ZRAM_TAM];
    u8  zram_foto[CPS1_ZRAM_TAM];       /* la RAM en el último cps1_sonido_foto: la del volcado del oráculo */
    /* Lo que la instrucción en curso escribió en la RAM y lo que había, para esa foto: MAME deja al Z80 a media instrucción */
    struct { u16 dir; u8 antes; } ram_escrita[2];
    u8  ram_escritas, ins_ciclos;
    u8  tras_escribir;                  /* ciclos de la instrucción que quedan después de su última escritura en la RAM */
    u8  banco;
    u8  latch[2];                       /* lo que ve el Z80 en 0xF008 y 0xF00A */
    struct { u64 t; u8 cual, dato; } cola[CPS1_LATCH_COLA];     /* escrituras del 68000 pendientes */
    u32 cola_ini, cola_n;

    u32 hz68;                           /* reloj del 68000 */
    u64 zreloj;                         /* ciclos del Z80 ejecutados */
    u64 ins_ini;                        /* en que empezó la instrucción en curso */
    u8  acceso_1, acceso_n, accesos;    /* cuándo caen dentro de ella su primer acceso a los chips y los siguientes */
    u64 corte;                          /* durante cps1_sonido_foto, su instante en ciclos del Z80; si no, ~0 */

    Opm opm;
    OpmTemp temp;
    u8  ym_dir;
    Okim6295 oki;
    u8  pin7;

    /* Lo que sale de cada chip, en coma flotante (1 = fondo de escala), y lo mezclado */
    float ym_i[CPS1_FLUJO_ANILLO], ym_d[CPS1_FLUJO_ANILLO], oki_f[CPS1_FLUJO_ANILLO];
    u64 ym_n, oki_n;                    /* muestras generadas */
    Lofi rs_ym, rs_oki;
    int16_t salida[CPS1_AUD_ANILLO];    /* mono */
    u64 aud_n, aud_leidas;
    u64 actualizaciones;                /* mezclas hechas: la k-ésima es la del instante k / 50 s */

    u32 est_irq, est_latch, est_ym, est_oki, est_sin_dispositivo;
} Cps1Sonido;

/* Reserva g->son (0 si va bien) y lo suelta. Sin él la placa no suena y lo que el 68000 escribe en los latches se pierde */
int  cps1_sonido_crear(Cps1 *g);
void cps1_sonido_destruir(Cps1 *g);

/* Encendido: el Z80 en reset, los chips y la RAM a cero */
void cps1_sonido_encender(Cps1 *g);

/* El 68000 escribe `dato` en el latch `cual` (0: 0x800180; 1: 0x800188) en su ciclo actual */
void cps1_sonido_latch(Cps1 *g, int cual, u8 dato);

/* Lleva el Z80 hasta el ciclo `ciclo` del 68000 (acaba la instrucción que lo cruza) */
void cps1_sonido_hasta(Cps1 *g, u64 ciclo);

/* El vblank de cada cuadro: lleva el Z80 hasta poco antes de su inicio */
void cps1_sonido_vblank(Cps1 *g);

/* Para el volcado del oráculo: lleva el Z80 hasta el ciclo del 68000 en que acaba su reconocimiento de la IRQ, que es donde
 * MAME junta las dos CPU (o hasta el temporizador del YM2151 que venza antes de que se lea el vector), y copia la RAM a
 * zram_foto como está en ese instante */
void cps1_sonido_foto(Cps1 *g, u64 ciclo);

/* Entrega hasta `max` muestras estéreo (izquierda y derecha iguales) que no se habían leído; devuelve cuántas. El anillo guarda
 * las últimas CPS1_AUD_ANILLO */
size_t cps1_sonido_audio(Cps1 *g, int16_t *dst, size_t max);

#endif
