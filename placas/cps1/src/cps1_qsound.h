/*
 * La placa de sonido QSound de CPS1, en lugar de la de cps1_sonido.h: un Z80 Kabuki a 8 MHz (nucleos/z80 y nucleos/kabuki) con el QSound a 60 MHz
 * (nucleos/qsound). La llevan los sets con ROM en la región CPS1_REG_VOCES, y con ella vienen una EEPROM 93C46 (nucleos/er5911) y sitio para dos
 * jugadores más. Mapas según MAME 0.289 (qsound_main_map y qsound_sub_map de cps1.cpp).
 *
 *   El 68000                                              El Z80
 *   0xF00000-0xF0FFFF  la ROM del Z80 sin descifrar,      0x0000-0x7FFF  ROM. Los códigos de instrucción se descifran de otra forma
 *                      si el set deja leerla              0x8000-0xBFFF  banco de ROM (hasta 6 de 16 KiB), sin cifrar
 *   0xF18000-0xF19FFF  RAM común, un byte por palabra     0xC000-0xCFFF  RAM común, la primera
 *   0xF1C000-0xF1C003  jugadores 3 y 4                    0xD000-0xD002  QSound: dato alto, dato bajo y registro
 *   0xF1C004           monedas 3 y 4                      0xD003         banco
 *   0xF1C006           EEPROM                             0xD007         QSound: si está listo
 *   0xF1E000-0xF1FFFF  la otra RAM común                  0xF000-0xFFFF  RAM común, la segunda
 *
 * Tiempo: las dos CPU se hablan por la RAM común sin avisarse, así que lo que ve cada una depende de cuándo corre la otra. En MAME corren por tramos:
 * primero el 68000 y luego el Z80, hasta la misma hora. O sea que el 68000 ve la RAM como la dejó el Z80 al empezar el tramo, y el Z80, todo lo que
 * el 68000 escribió en él. En esta placa los tramos solo terminan donde vence un reloj (la IRQ del Z80, la mezcla del sonido y los del vblank) y
 * donde el 68000 acaba de reconocer su IRQ. Ninguno depende de lo que hagan los programas, así que aquí se calculan: el Z80 va por detrás y se
 * lleva hasta el último corte cuando el 68000 toca la RAM común. Por eso no hace falta placas/comun/src/reparto.h.
 *
 * El Z80 atiende una IRQ cada 4 ms exactos, que se suelta sola.
 *
 * Audio: el altavoz es estéreo, a 48000 Hz, mezclado como MAME (nucleos/remuestreo, 50 veces por segundo).
 */
#ifndef CPS1_QSOUND_H
#define CPS1_QSOUND_H

#include "cps1.h"
#include "eeprom_er5911.h"
#include "kabuki.h"
#include "lofi.h"
#include "qsound.h"
#include "z80_tramos.h"

#define CPS1_QS_Z80_HZ     8000000u
#define CPS1_QS_RAM_TAM    0x1000u
#define CPS1_QS_FIJA       0x8000u         /* la parte de su ROM que va cifrada */
#define CPS1_QS_ANILLO     4096u           /* muestras del QSound guardadas (potencia de 2) */
#define CPS1_QS_AUD_ANILLO 16384u          /* muestras de salida sin leer (potencia de 2) */
#define CPS1_QS_NV_TAM     ER5911_CELDAS

/* Dónde está cada cosa para el 68000 */
#define CPS1_QS_BASE       0xF00000u
#define CPS1_QS_FIN        0xF1FFFFu
#define CPS1_QS_J3         0xF1C000u
#define CPS1_QS_J4         0xF1C002u
#define CPS1_QS_MONEDAS    0xF1C004u
#define CPS1_QS_EEPROM     0xF1C006u

typedef struct Cps1QSound {
    Z80Tramos z;                        /* z.hasta: los ciclos del Z80 que ya corrieron */
    u8  ram[2][CPS1_QS_RAM_TAM];        /* las que comparte con el 68000 */
    u8  banco;
    u64 irqs;                           /* las que se le han pedido: la k-ésima, a los k x 4 ms */
    u64 iack;                           /* ciclo del 68000 en que acabó de reconocer su última IRQ */
    u64 proximo;                        /* el primero en el que un acceso suyo ya es de otro tramo */
    Er5911 ee;

    Qsound chip;
    u64 muestras;                       /* las que ha dado */
    float izq[CPS1_QS_ANILLO], der[CPS1_QS_ANILLO];     /* 1 = fondo de escala */
    Lofi rs;
    int16_t salida[CPS1_QS_AUD_ANILLO][2];
    u64 aud_n, aud_leidas;

    u32 est_irq, est_chip, est_sin_dispositivo;

    /* De aquí en adelante, lo que pone el cargador: no es del estado */
    QsoundRom rom;                      /* las muestras, que se reservan aparte, y la ROM del DSP */
    u8 *voces;
    u32 voces_tam;
    int abierta;                        /* 1: el 68000 puede leer la ROM del Z80 */
    u8  dsp[QSOUND_DSP_BYTES];
    u8  codigo[CPS1_QS_FIJA];           /* lo que lee como instrucción; lo que lee como dato queda descifrado en Cps1.zrom */
    u8  crudo[CPS1_QS_FIJA];            /* la ROM como viene */
} Cps1QSound;

/* Reserva g->qs con sitio para `voces` bytes de muestras y lo enciende (0 si va bien), y lo suelta. g->maquina ya está puesta */
int  cps1_qsound_crear(Cps1 *g, u32 voces);
void cps1_qsound_destruir(Cps1 *g);

/* Con las ROM ya en su sitio, descifra la del Z80. Sin clave se queda como está */
void cps1_qsound_descifrar(Cps1 *g, const KabukiClave *clave);

/* Encendido: el Z80 en reset, las RAM y el chip a cero, y la EEPROM borrada */
void cps1_qsound_encender(Cps1 *g);

/* Lo que guarda la EEPROM (CPS1_QS_NV_TAM bytes), o NULL si la placa no la tiene */
u8  *cps1_qsound_eeprom(Cps1 *g);

/* Lo que el 68000 lee y escribe entre CPS1_QS_BASE y CPS1_QS_FIN. El ciclo de la placa ya cuenta los 4 del acceso */
u16  cps1_qsound_leer(Cps1 *g, u32 a);
void cps1_qsound_escribir(Cps1 *g, u32 a, u16 dato, u16 mascara);

/* El bus del Z80 (lo llama el de cps1_sonido.c) */
u8   cps1_qsound_z80_leer(Cps1 *g, u16 a);
void cps1_qsound_z80_escribir(Cps1 *g, u16 a, u8 v);

/* El 68000 acaba de reconocer su IRQ en el ciclo `fin`: ahí termina un tramo */
void cps1_qsound_atender(Cps1 *g, u64 fin);
/* Lleva el Z80 hasta el último corte que haya a los `ciclo` ciclos del 68000 */
void cps1_qsound_al_dia(Cps1 *g, u64 ciclo);

/* Entrega hasta `max` muestras estéreo que no se habían leído; devuelve cuántas */
size_t cps1_qsound_audio(Cps1 *g, int16_t *dst, size_t max);

#endif
