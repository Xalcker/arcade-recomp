/*
 * Sonido de X-Men: el Z80 a 8 MHz, el YM2151 a 4 MHz (nucleos/ym2151), el K054539 a 18,432 MHz (nucleos/k054539), el K054321
 * (nucleos/k054321: latches y volumen) y la IRQ que el 68000 pide con el bit 10 de 0x108000. Medido en MAME 0.289 (ver la ficha).
 *
 * El Z80 va detrás del 68000: lo que el 68000 le deja (registros del K054321, la IRQ y el silencio) lleva su instante y se aplica
 * cuando el Z80 llega a él; xmen_sonido_hasta lo pone al día antes de que el 68000 lea su respuesta y al acabar cada fotograma.
 * Todo el tiempo se cuenta en ciclos T del Z80 (2 ciclos del 68000), salvo el del YM2151, que va en los suyos (2 ciclos T).
 *
 * Audio: como en MAME, las muestras de cada chip se generan hasta el instante de cada escritura, inclusive, y se mezclan a
 * 48000 Hz en estéreo, en bloques, 50 veces por segundo.
 */
#ifndef XMEN_SONIDO_H
#define XMEN_SONIDO_H

#include <stddef.h>
#include <stdint.h>

#include "k321.h"
#include "k539.h"
#include "lofi.h"
#include "opm.h"
#include "opm_temporizadores.h"
#include "z80.h"

#define XM_ZRAM_TAM     0x2000u         /* 0xC000-0xDFFF */
#define XM_AVISOS       64u             /* lo que el 68000 dejó y el Z80 todavía no ha visto */
#define XM_YM_HZ        62500u          /* una muestra cada 64 ciclos del YM2151 */
#define XM_AUD_HZ       48000u          /* la salida, que es también la frecuencia del K054539 */
#define XM_FLUJO_ANILLO 4096u           /* muestras de cada chip */
#define XM_AUD_ANILLO   16384u          /* muestras de salida sin leer (potencia de 2) */

/* Los avisos de 0 a 15 son registros del K054321 vistos por el 68000 */
enum { XM_AVISO_IRQ = 16, XM_AVISO_MUDO };

typedef struct {
    uint64_t t;                 /* ciclo T del Z80 */
    uint8_t  que, dato;
} XmAviso;

typedef struct {
    Z80      z80;
    uint8_t  ram[XM_ZRAM_TAM];
    uint8_t  banco;             /* 0xF800: la ventana de 16 KB en 0x8000 */
    uint64_t zreloj;            /* ciclos T ejecutados */

    XmAviso  avisos[XM_AVISOS];
    uint32_t avisos_ini, avisos_n;

    /* acceso en curso: el ciclo T en que el chip ve la lectura (la primera y la segunda) o la escritura */
    uint64_t ins_ini;
    uint8_t  lecturas, escrituras;
    uint8_t  lee_1, lee_2, escribe_1, escribe_2;
    /* las escrituras en la RAM de la instrucción en curso, con lo que había antes (para la foto del vblank) */
    uint8_t  escritas, tras_escribir, ins_ciclos;
    struct { uint16_t dir; uint8_t antes; } escrita[2];

    K321     k321;
    uint8_t  mudo;              /* 0x108000, bit 11 a 0 */

    Opm      opm;
    OpmTemp  temp;              /* en ciclos del YM2151 */
    uint8_t  ym_dir;
    float    ym_0[XM_FLUJO_ANILLO], ym_1[XM_FLUJO_ANILLO];      /* salidas 0 y 1 del chip */
    uint64_t ym_n;              /* muestras generadas */

    K539     k539;
    float    pcm_0[XM_FLUJO_ANILLO], pcm_1[XM_FLUJO_ANILLO];
    uint64_t pcm_n;

    Lofi     rs_ym;             /* de la frecuencia del YM2151 a la de la salida */
    int16_t  salida[XM_AUD_ANILLO][2];  /* izquierdo y derecho */
    uint64_t aud_n, aud_leidas, mezclas;        /* la mezcla k-ésima es la del instante k / 50 s */

    /* estadísticas */
    uint32_t est_ym, est_k539, est_latch, est_sin_dispositivo, est_irq;
} XmenSonido;

struct Xmen;

/* Deja el Z80 en reset, los chips y la RAM a cero */
void xmen_sonido_encender(struct Xmen *g);

/* El reinicio de la placa (perro guardián): el Z80 y los chips vuelven a empezar; la RAM no cambia */
void xmen_sonido_reiniciar(struct Xmen *g);

/* Lleva el Z80 hasta el ciclo del 68000 dado (acaba la instrucción que cruza ese instante) */
void xmen_sonido_hasta(struct Xmen *g, uint64_t ciclo68);

/* La RAM del Z80 como está en el ciclo del 68000 dado, a mitad de instrucción si cae dentro de una */
void xmen_sonido_foto(struct Xmen *g, uint64_t ciclo68, uint8_t *zram);

/* El 68000 escribe en el K054321 (que = registro), pide la IRQ o calla la salida, en el ciclo g->cyc */
void xmen_sonido_aviso(struct Xmen *g, int que, uint8_t dato);

/* Saca hasta `max` muestras estéreo (izquierdo, derecho) de las ya mezcladas; devuelve cuántas */
size_t xmen_sonido_audio(struct Xmen *g, int16_t *dst, size_t max);

#endif
