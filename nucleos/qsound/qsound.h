/*
 * QSound de Capcom (DL-1425): un DSP16 con su programa dentro, que saca 16 voces PCM de 8 bits y 3 ADPCM en estéreo, con eco, un filtro por
 * lado y un retardo. No corre el programa del DSP: hace lo mismo que él. Port a C de qsoundhle.cpp de MAME 0.289 (ver PROCEDENCIA.md).
 *
 * Se maneja con tres escrituras: el byte alto del dato, el bajo y el número de registro, que lo guarda. Después de cada una el chip está ocupado hasta
 * que saca otra muestra; al leerlo, el bit 7 dice si ya está listo.
 *
 * Al encender pasa cuatro muestras preparándose. El registro 0xE3 le pide otra rutina: una de los dos modos de filtro o prepararse otra vez.
 *
 * Saca una muestra cada 1248 ciclos del DSP, que va a la mitad del reloj del chip (60 MHz): 24 038 por segundo. La placa decide en qué momento sale
 * cada una y guarda las dos ROM: la de las muestras y la del DSP, de la que aquí solo se leen las tablas (volumen por posición, pasos del ADPCM y
 * coeficientes de los filtros).
 */
#ifndef QSOUND_H
#define QSOUND_H

#include <stdint.h>

#define QSOUND_VOCES       16
#define QSOUND_ADPCM       3
#define QSOUND_TODAS       (QSOUND_VOCES + QSOUND_ADPCM)
#define QSOUND_DSP_BYTES   0x2000u              /* lo que se usa de dl-1425.bin */
#define QSOUND_RELOJ       60000000u
#define QSOUND_HZ          (QSOUND_RELOJ / 2u / 1248u)

/* Las ROM: son de quien usa el chip y no entran en su estado */
typedef struct {
    const uint8_t *muestras;
    uint32_t mascara;           /* su tamaño, que es potencia de 2, menos 1 */
    const uint8_t *dsp;         /* QSOUND_DSP_BYTES: palabras con el byte bajo primero */
} QsoundRom;

typedef struct {
    uint16_t banco;
    int16_t  dir;               /* la muestra en curso, dentro de su banco */
    uint16_t fase, paso;
    int16_t  repite, fin;       /* al llegar a `fin` vuelve `repite` muestras atrás */
    int16_t  volumen, eco;
} QsoundVoz;

typedef struct {
    uint16_t inicio, fin, banco;
    int16_t  volumen;
    uint16_t arranca;           /* distinto de 0: empieza */
    int16_t  volumen_ahora, tam_paso;
    uint16_t dir;
} QsoundAdpcm;

typedef struct {
    int32_t  tomas, pos;
    uint16_t tabla;             /* dónde están sus coeficientes en la ROM del DSP */
    int16_t  coef[95], linea[95];
} QsoundFiltro;

typedef struct {
    int16_t retardo, volumen, escribe, lee;
    int16_t linea[51];
} QsoundRetardo;

typedef struct {
    uint16_t fin;
    int16_t  realimenta, largo, ultima;
    int16_t  linea[1024];
    int16_t  pos;
} QsoundEco;

typedef struct {
    uint16_t dato;                      /* las dos primeras escrituras */
    uint16_t estado, sigue;             /* la rutina del DSP que corre, y a cuál pasa */
    uint16_t mueve_retardos;
    int32_t  cuenta;
    uint8_t  listo;                     /* 0x80 o 0: lo que se lee */
    int16_t  sale[2];
    QsoundVoz   voz[QSOUND_VOCES];
    QsoundAdpcm adpcm[QSOUND_ADPCM];
    uint16_t lugar[QSOUND_TODAS];       /* de dónde suena cada voz: su sitio en las tablas de volumen */
    int16_t  da[QSOUND_TODAS];          /* lo que dio cada una en la última muestra */
    QsoundEco eco;
    QsoundFiltro filtro[2], filtro_seco[2];     /* izquierda y derecha */
    QsoundRetardo mojado[2], seco[2];
} Qsound;

void qsound_iniciar(Qsound *q);

/* `lugar`: 0 y 1, el byte alto y el bajo del dato; 2, el registro. Antes de la tercera, la placa saca las muestras hasta ese momento */
void qsound_escribir(Qsound *q, int lugar, uint8_t v);

/* 0x80 si está listo. Antes, las muestras hasta ese momento */
static inline uint8_t qsound_leer(const Qsound *q) { return q->listo; }

/* La muestra siguiente: izquierda y derecha */
void qsound_muestra(Qsound *q, const QsoundRom *rom, int16_t m[2]);

#endif
