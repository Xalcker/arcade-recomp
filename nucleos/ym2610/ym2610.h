/*
 * El YM2610 (OPNB): registros, temporizadores, IRQ, bit de ocupado, indicadores, la síntesis FM, los dos ADPCM y el SSG.
 *
 * Es la lógica de ymfm (Aaron Giles, BSD-3-Clause; el aviso está en ym2610.c), la que usa MAME 0.289. El tiempo va en ciclos del chip
 * (8 MHz en Neo Geo): el A dura (1024 - NA) x 144 y el B (256 - NB) x 2304; el multiplicador de 16 de B corre libre, así que su primer
 * periodo es más corto en (muestras & 15) x 144; tras cada escritura de dato el chip queda ocupado 192 ciclos.
 *
 * El sonido va por muestras, una cada 144 ciclos: quien usa el chip las genera con ym2610_muestra hasta el instante de cada escritura y de
 * cada lectura, antes de hacerla. Los indicadores de fin de los ADPCM avanzan con ellas.
 */
#ifndef YM2610_H
#define YM2610_H

#include <stdint.h>

#define YM2610_NUNCA (~(uint64_t)0)
#define YM2610_CICLOS_POR_MUESTRA 144u

/* Un operador de FM y lo que ya sacó de los registros */
typedef struct {
    uint32_t fase;              /* 10.10 bits */
    uint16_t att;               /* la atenuación de la envolvente, 10 bits */
    uint8_t  estado;            /* 1 ataque, 2 caída, 3 sostenido, 4 relajación */
    uint8_t  llave, llave_viva; /* la tecla, y lo que se pide: bit 0 normal, bit 2 CSM */
    uint8_t  invertida;         /* por la envolvente del SSG */
    uint8_t  tasa[5];
    uint32_t paso_fase;         /* 1: se calcula en cada muestra (vibrato) */
    uint32_t nivel_total, bloque_freq, multiplo, sostenido;
    int32_t  detune;
} Ym2610Op;

typedef struct {
    Ym2610Op op[4];
    int32_t  fb[2], fb_entrada; /* la realimentación del primer operador */
} Ym2610Canal;

/* El SSG: tres tonos, el ruido y la envolvente */
typedef struct {
    uint32_t tono_cont[3], tono[3];
    uint32_t env_cont, env_estado;
    uint32_t ruido_cont, ruido;
    int16_t  ultima[3];         /* lo que sacó cada canal en su último paso */
} Ym2610Ssg;

/* Uno de los seis canales de ADPCM-A */
typedef struct {
    uint8_t  tocando;
    uint8_t  mitad;             /* 1: toca la segunda mitad del byte */
    uint8_t  byte;
    uint32_t dir;               /* el byte siguiente en la ROM */
    int32_t  acumulado;         /* 12 bits, sin signo */
    int32_t  paso;              /* posición en la tabla de pasos */
} Ym2610AdpcmA;

/* El canal de ADPCM-B */
typedef struct {
    uint32_t estado;
    uint32_t bufer, nibbles;    /* lo leído que falta por tocar, pegado a la izquierda */
    uint32_t posicion;          /* la fracción entre dos muestras suyas */
    uint32_t dir;
    int32_t  acumulado, salida, anterior, paso;
} Ym2610AdpcmB;

typedef struct {
    uint8_t  reg[512];          /* lo escrito en cada registro: 0x000 a 0x0FF por el puerto A y 0x100 a 0x1FF por el B */
    uint16_t dir;               /* la dirección puesta; el bit 8 dice por qué puerto */
    uint64_t a, b;              /* instante del próximo desbordamiento; YM2610_NUNCA: parado */
    uint64_t ocupado_fin;
    uint8_t  estado;            /* bit 0: desbordó A; bit 1: desbordó B */
    uint8_t  fin, fin_mascara;  /* los canales ADPCM que terminaron, y los que se dejan ver */
    uint32_t muestras;          /* las generadas desde que se encendió: el reset no las borra */
    uint32_t envolvente;        /* el contador de la envolvente; el ADPCM-A avanza cuando sus dos bits bajos son 0 */
    Ym2610Canal canal[6];       /* el chip usa el 1, el 2, el 4 y el 5 */
    uint32_t lfo_cont;
    uint32_t fm_cuenta;         /* muestras desde que los operadores releyeron los registros */
    uint8_t  lfo_am, fm_modificado, fm_activos;
    Ym2610Ssg ssg;
    Ym2610AdpcmA adpcm_a[6];
    Ym2610AdpcmB adpcm_b;
    const uint8_t *rom_a, *rom_b;   /* las muestras; fuera de ellas se lee 0. No son parte del estado */
    uint32_t tam_a, tam_b;
} Ym2610;

/* Al encender: todo a cero, con las ROM de muestras (con tamaño 0, no hay) y el chip como tras un reset */
void ym2610_iniciar(Ym2610 *y, const uint8_t *rom_a, uint32_t tam_a, const uint8_t *rom_b, uint32_t tam_b);
/* El reset del chip: registros a cero y temporizadores y canales parados */
void ym2610_reiniciar(Ym2610 *y);

/* La siguiente muestra: la FM con los ADPCM, izquierda y derecha ya recortadas a 16 bits, y el SSG, que sale aparte */
void ym2610_muestra(Ym2610 *y, int32_t salida[3]);

/* Los cuatro puertos: 0 dirección A, 1 dato A, 2 dirección B, 3 dato B. `t` es el instante */
void ym2610_escribir(Ym2610 *y, unsigned puerto, uint8_t dato, uint64_t t);
/* 0 estado, 1 datos del SSG, 2 indicadores de ADPCM, 3 (nada) */
uint8_t ym2610_leer(const Ym2610 *y, unsigned puerto, uint64_t t);

/* Para una placa que, como MAME, escribe el registro 0x27 un poco después: el dato del puerto 1 con la dirección en 0x27 ocupa el chip
 * enseguida (ym2610_ocupar) y el modo entra en el instante `t` de la escritura, cuando la placa lo aplique (ym2610_modo) */
void ym2610_ocupar(Ym2610 *y, uint64_t t);
void ym2610_modo(Ym2610 *y, uint8_t dato, uint64_t t);

/* El próximo desbordamiento, y hacerlo */
uint64_t ym2610_siguiente(const Ym2610 *y);
void ym2610_vencer(Ym2610 *y);

/* La línea IRQ (de nivel) */
static inline int ym2610_irq(const Ym2610 *y) { return (y->estado & 3u) != 0; }

#endif
