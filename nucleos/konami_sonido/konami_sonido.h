/*
 * El sonido de las placas de Konami con un Z80, un YM2151 y un K053260: TMNT2, Sunset Riders y The Simpsons. Lleva el Z80 con su mapa, el
 * K053260 visto desde los dos lados (lo que se dejan las dos CPU), la IRQ que le pide la CPU principal, el NMI que le pide el K053260, y el
 * audio: el YM2151 (nucleos/ym2151) y las voces del K053260 (nucleos/k053260), mezclados como en MAME (nucleos/remuestreo) en estéreo a
 * 48000 Hz, en bloques, 50 veces por segundo.
 *
 * El Z80 va detrás de la CPU principal y se pone al día solo cuando hace falta: si ella toca el K053260 o pide la IRQ, y al terminar cada
 * cuadro. Hasta dónde llega lo dicen las franjas de tiempo de MAME (ver konami_sonido.c).
 *
 * El z80_host.h de la placa define Z80_HOST (su estructura) y Z80_HOST_HEADER (su cabecera), que incluye esta y pone KS_CAMPOS en la
 * estructura. Y define:
 *
 *   KS_UNIDADES                 en cuántas partes se divide un segundo: la unidad de todos los tiempos de aquí. Un ciclo de cada CPU tiene
 *                               que ser entero
 *   KS_T                        lo que dura una T del Z80
 *   KS_CHIP_NUM, KS_CHIP_DEN    lo que dura un ciclo del reloj de los dos chips, que es el mismo, como fracción
 *   KS_YM_DIR                   YM2151 (y la siguiente)
 *   KS_K053260_DIR              K053260 (0x30 direcciones)
 *   KS_NMI_DIR                  donde el Z80 escribe para que le llegue otro NMI
 *   KS_BANCO_DIR, KS_BANCO      donde elige el banco de su ROM y KS_BANCO(g, v), que lo guarda. Sin KS_BANCO_DIR no hay bancos
 *   KS_ROM(g, a)                el byte de la ROM en esa dirección, por debajo de 0xF000, o -1 si ahí no hay nada
 *   KS_VACIO                    lo que se lee donde no hay nada
 *   KS_MUESTRAS(g), KS_MUESTRAS_TAM     las del K053260
 *   KS_GANANCIA_YM, KS_GANANCIA_K053260
 *   KS_YM_LADO(c)               la salida del YM2151 que suena en el lado c (0, la izquierda)
 *   KS_ANOTAR(g, a, v)          lo que quiera hacer con cada escritura del Z80 a los chips (el volcado del oráculo)
 */
#ifndef KONAMI_SONIDO_H
#define KONAMI_SONIDO_H

#include <stddef.h>
#include <stdint.h>

#include "k260.h"
#include "lofi.h"
#include "opm.h"
#include "z80.h"

#define KS_AUD_HZ     48000u    /* la salida */
#define KS_AUD_ANILLO 8192u     /* muestras estéreo que guarda el anillo de audio (~0,17 s; potencia de 2) */
#define KS_CHIPS_HZ   55930u    /* las muestras de cada chip: una cada 64 ciclos de 3,579545 MHz, sin la fracción, como en MAME */
#define KS_FLUJO      4096u     /* las que se guardan de cada uno (potencia de 2) */

/* La instrucción del Z80 que está corriendo, o la última que corrió */
typedef struct {
    uint64_t limite;            /* dónde acaba la franja de tiempo que corre */
    uint8_t  en_curso;
    uint8_t  op[2], mas;        /* sus dos primeros códigos, y las T que se suman a sus escrituras */
    uint8_t  lecturas, escrituras;      /* las que ya hizo */
    uint8_t  toco, para;        /* 1 si ya tocó un chip; 1 si lo toca después del límite y hay que deshacerla */
    uint8_t  debe;              /* 1 si la anterior se deshizo: es la primera de la franja siguiente */
    uint8_t  justo;             /* 1 si puede cruzar el límite: guarda lo que había en la RAM */
    uint8_t  guardadas;
    struct { uint64_t ciclo; uint16_t dir; uint8_t antes; } guardada[2];
} KsPaso;

/* Los campos de la estructura de la placa. Todos son del estado guardado */
#define KS_CAMPOS                                                                                                                  \
    Z80  z80;                                                                                                                      \
    uint8_t  zram[0x800];       /* su RAM: 0xF000-0xF7FF */                                                                        \
    uint8_t  k53260[4];         /* lo que se dejan en el K053260: 0 y 1, la CPU principal; 2 y 3, el Z80 */                        \
    uint8_t  ym_dir;            /* YM2151: el registro elegido */                                                                  \
    Opm  opm;                   /* registros y voces */                                                                            \
    uint8_t  ym_estado;         /* los avisos de los temporizadores A (bit 0) y B (bit 1) */                                       \
    uint64_t ym_a_proximo, ym_b_proximo;        /* cuándo desborda cada uno (~0: parado) */                                        \
    uint64_t ym_a_resto, ym_b_resto;            /* la fracción de unidad que arrastran, en 1/KS_CHIP_DEN */                        \
    uint64_t ym_ocupado_fin;    /* hasta cuándo está ocupado tras una escritura (bit 7 del estado) */                              \
    uint64_t zreloj;            /* por dónde va el Z80 */                                                                          \
    KsPaso paso;                /* su instrucción en curso */                                                                      \
    uint8_t  nmi_linea;         /* la línea NMI: 1 hasta que el Z80 escriba en KS_NMI_DIR */                                       \
    uint64_t nmi_fin;           /* hasta cuándo el K053260 no puede pedir NMI (4 T después) */                                     \
    uint32_t k_disparo;         /* disparos del temporizador del K053260 ya procesados */                                          \
    uint64_t k_proximo;         /* y cuándo cae el siguiente */                                                                    \
    K260 k260;                  /* voces, teclas y modo */                                                                         \
    float ym_flujo[2][KS_FLUJO], k_flujo[2][KS_FLUJO];  /* las últimas muestras de cada chip (izquierda y derecha) */              \
    uint64_t ym_n, k_n;         /* las que lleva cada uno desde el encendido */                                                    \
    Lofi rs;                    /* de su frecuencia a la de la salida */                                                           \
    uint64_t mezclas;           /* la mezcla k-ésima es la del instante k / 50 s */                                                \
    uint64_t aud_n;             /* muestras mezcladas desde el encendido */                                                        \
    int16_t  aud_anillo[2 * KS_AUD_ANILLO];     /* las últimas (izquierda, derecha) */                                             \
    uint64_t aud_leidas;        /* las que ya entregó ks_audio */                                                                  \
    /* Estadística */                                                                                                              \
    uint32_t est_z80_nmi;       /* NMI que pidió el K053260 */                                                                     \
    uint32_t est_z80_irq, est_z80_irq_acep;     /* IRQ que pidió la CPU principal, y las que aceptó */                             \
    uint32_t est_z80_latch;     /* lecturas de lo que deja la CPU principal */                                                     \
    uint32_t est_z80_estado;    /* escrituras de lo que lee la CPU principal */                                                    \
    uint32_t est_z80_ym;        /* accesos al YM2151 */                                                                            \
    uint32_t est_z80_sin_dispositivo;           /* accesos donde no hay nada, */                                                   \
    uint16_t z80_ult_sin_dispositivo;           /* y el último */

struct Z80_HOST;

/* Encendido: el Z80 en reset, su RAM y lo que se dejan las CPU en 0, y los chips y el audio desde el principio */
void ks_encender(struct Z80_HOST *g);

/* Reinicio de la placa en ese instante: el Z80 y los chips vuelven a empezar. La RAM del Z80 y lo que se dejan las CPU no cambian */
void ks_reiniciar(struct Z80_HOST *g, uint64_t t);

/* Las franjas que ya terminaron en ese instante: es lo que la CPU principal puede ver del Z80 */
void ks_franjas(struct Z80_HOST *g, uint64_t t);
/* Todo, hasta ese instante (el Z80 acaba la instrucción que lo cruza, salvo que toque un chip después) */
void ks_hasta(struct Z80_HOST *g, uint64_t t);

/* La CPU principal, en ese instante: lee uno de los dos bytes que le deja el Z80, escribe uno de los suyos o le pide la IRQ (HOLD_LINE en
 * MAME) */
uint8_t ks_leer(struct Z80_HOST *g, unsigned i, uint64_t t);
void ks_escribir(struct Z80_HOST *g, unsigned i, uint8_t dato, uint64_t t);
void ks_pedir_irq(struct Z80_HOST *g, uint64_t t);

/* La RAM del Z80 como la ve MAME desde la CPU principal en ese instante, a media instrucción si hace falta (el volcado del oráculo) */
void ks_foto(struct Z80_HOST *g, uint64_t t, uint8_t *zram);

/* Entrega hasta `max` muestras estéreo intercaladas (izquierda, derecha) que no se habían leído; devuelve cuántas. El anillo guarda las
 * últimas KS_AUD_ANILLO: quien no lea cada pocos cuadros pierde las más viejas */
size_t ks_audio(struct Z80_HOST *g, int16_t *dst, size_t max);

#endif
