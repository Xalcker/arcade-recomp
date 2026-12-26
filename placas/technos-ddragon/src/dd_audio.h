/*
 * Lo que el sonido de los juegos de la placa technos-ddragon tiene igual: el pestillo por el que la principal manda órdenes, el YM2151 con sus
 * temporizadores y la mezcla. Cada juego pone en juegos/<id>/src su CPU del sonido y sus voces: los dos MSM5205 de Double Dragon o el MSM6295 de
 * Double Dragon II.
 *
 * El altavoz es mono. La mezcla es la de MAME, con su remuestreador (nucleos/remuestreo), 50 veces por segundo: los dos canales del YM2151 con la
 * ganancia DD_YM_GANANCIA y las DD_VOCES voces, con DD_VOZ_GANANCIA.
 */
#ifndef DD_AUDIO_H
#define DD_AUDIO_H

#include "estado_placa.h"
#include "lofi.h"
#include "opm.h"
#include "opm_temporizadores.h"

#define DD_YM_RELOJ   3579545u
#define DD_YM_HZ      55930u    /* sus muestras: una cada 64 ciclos, sin la fracción, como en MAME */
#define DD_AUD_HZ     48000u
#define DD_YM_FLUJO   4096u     /* las que se guardan, y las de la salida sin leer (potencias de 2) */
#define DD_AUD_ANILLO 16384u

typedef struct DdAudio {
    u8   pestillo, pendiente;   /* lo que dejó la principal, y si falta leerlo */
    Opm  opm;
    OpmTemp temp;               /* en attosegundos desde `origen` */
    u8   ym_dir, ym_pide;       /* el registro elegido, y si pide su interrupción */

    u64  origen;                /* la hora de la última mezcla */
    u64  mezclas;               /* y cuántas van: la k-ésima es la del instante k / 50 s */
    u64  ym_n, voz_n;           /* las muestras que lleva cada chip */
    float ym_flujo[2][DD_YM_FLUJO], voz_flujo[DD_VOCES][DD_VOZ_FLUJO];  /* y las últimas (1, el fondo de escala) */
    Lofi rs_ym, rs_voz;
    int16_t salida[DD_AUD_ANILLO];
    u64  aud_n, aud_leidas;
} DdAudio;

struct Dd;

/* --- Para la CPU del sonido de cada juego, en la hora g->rep.ahora ---
 * Leer el pestillo y escribir el registro 0x14 del YM2151 cortan el tramo (reparto_cortado) */
u8   dd_pestillo_leer(struct Dd *g);
u8   dd_ym_leer(struct Dd *g, int dir);
void dd_ym_escribir(struct Dd *g, int dir, u8 v);
/* Genera las voces hasta esa hora, contando la muestra que cae en ella. Antes de tocar sus chips */
void dd_voces_hasta(struct Dd *g, u64 hora);

/* --- Para la placa --- */
void dd_audio_encender(struct Dd *g);
void dd_audio_reiniciar(struct Dd *g);
void dd_audio_mezclar(struct Dd *g, u64 hora);
void dd_ym_vence(struct Dd *g, u64 hora);
void dd_audio_aviso(struct Dd *g, int que, int32_t dato);
/* Qué parte de las colas todavía se va a leer */
void dd_audio_estado(struct Dd *g, EstadoPlaca *e);
/* Entrega hasta `max` muestras estéreo que no se habían leído; devuelve cuántas */
size_t dd_audio_leer(struct Dd *g, int16_t *dst, size_t max);

#endif
