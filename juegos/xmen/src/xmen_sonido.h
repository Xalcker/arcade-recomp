/*
 * Sonido de X-Men: el Z80 a 8 MHz, el YM2151 a 4 MHz (nucleos/ym2151), los latches del K054321 y la IRQ que el 68000 pide
 * con el bit 10 de 0x108000. Medido en MAME 0.289 (ver la ficha).
 *
 * El Z80 va detrás del 68000: lo que el 68000 le deja (latches e IRQ) lleva su instante y se aplica cuando el Z80 llega a él;
 * xmen_sonido_hasta lo pone al día antes de que el 68000 lea su respuesta y al acabar cada fotograma. Todo el tiempo del Z80
 * se cuenta en sus ciclos T (2 ciclos del 68000) y el del YM2151 en los suyos (2 ciclos T).
 */
#ifndef XMEN_SONIDO_H
#define XMEN_SONIDO_H

#include <stdint.h>

#include "opm.h"
#include "opm_temporizadores.h"
#include "z80.h"

#define XM_ZRAM_TAM     0x2000u         /* 0xC000-0xDFFF */
#define XM_K539_REGS    0x230u          /* 0xE000-0xE22F */
#define XM_AVISOS       64u             /* lo que el 68000 dejó y el Z80 todavía no ha visto */
#define XM_YM_ANILLO    4096u           /* muestras del YM2151 (una cada 64 ciclos suyos = 62500 Hz) */

enum { XM_AVISO_LATCH0, XM_AVISO_LATCH1, XM_AVISO_IRQ };

typedef struct {
    uint64_t t;                 /* ciclo T del Z80 */
    uint8_t  que, dato;
} XmAviso;

typedef struct {
    Z80      z80;
    uint8_t  ram[XM_ZRAM_TAM];
    uint8_t  banco;             /* 0xF800: la ventana de 16 KB en 0x8000 */
    uint8_t  latch[2];          /* lo que el Z80 lee en 0xF002 y 0xF003 */
    uint64_t zreloj;            /* ciclos T ejecutados */

    XmAviso  avisos[XM_AVISOS];
    uint32_t avisos_ini, avisos_n;

    /* acceso en curso: el ciclo T en que el chip ve la lectura (la primera y la segunda) o la escritura */
    uint64_t ins_ini;
    uint8_t  lecturas, escrituras;
    uint8_t  lee_1, lee_2, escribe_1, escribe_2;

    Opm      opm;
    OpmTemp  temp;              /* en ciclos del YM2151 */
    uint8_t  ym_dir;
    float    ym_i[XM_YM_ANILLO], ym_d[XM_YM_ANILLO];
    uint64_t ym_n;              /* muestras generadas */

    uint8_t  k539[XM_K539_REGS];        /* registros del K054539 (las voces van en su núcleo) */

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

/* El 68000 escribe un latch (XM_AVISO_LATCH0/1) o pide la IRQ (XM_AVISO_IRQ) en el ciclo g->cyc */
void xmen_sonido_aviso(struct Xmen *g, int que, uint8_t dato);

#endif
