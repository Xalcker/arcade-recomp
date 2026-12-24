/*
 * YM3812 (OPL2): síntesis FM de 9 canales con 2 operadores y sección de ritmo. Es un port a C del núcleo ymfm (Aaron Giles,
 * BSD-3-Clause) que usa MAME 0.289, con la misma aritmética entera, para que cada muestra salga igual.
 * Aquí solo está el generador de sonido; los temporizadores y el estado están en opl2_temporizadores.
 *
 * Una muestra son 72 ciclos del reloj del chip (4 de prescaler por 18 operadores): con 3 MHz, 41 666,67 Hz.
 */
#ifndef OPL2_H
#define OPL2_H

#include <stdint.h>

typedef struct {
    uint32_t fase;           /* fase de 10.10 bits */
    uint16_t att;            /* atenuación del envolvente, 10 bits */
    uint8_t  estado;         /* 1 ataque, 2 caída, 3 sostenido, 4 relajación */
    uint8_t  llave;          /* estado de la tecla */
    uint8_t  llave_viva;     /* bits de tecla pedida: 0 normal, 1 ritmo, 2 CSM */
    /* datos precalculados al preparar */
    uint8_t  forma;          /* forma de onda, 0 a 3 */
    uint8_t  tasa[5];
    uint32_t paso_fase;      /* 1 = recalcular cada muestra (vibrato activo) */
    uint32_t nivel_total;
    uint32_t bloque_freq;
    uint32_t multiplo;       /* x.1 */
    uint32_t sostenido;
} Opl2Op;

typedef struct {
    uint8_t  reg[0x100];
    Opl2Op   op[18];
    int32_t  fb[9][2];
    int32_t  fb_entrada[9];
    uint32_t env_cont;
    uint32_t relojes;        /* muestras generadas desde el arranque */
    uint32_t cuenta_prep;
    uint32_t ruido_lfsr;
    uint16_t lfo_am_cont;
    uint16_t lfo_pm_cont;
    uint16_t activos;        /* canales con algún operador sonando */
    uint8_t  lfo_am;
    uint8_t  modificado;
} Opl2;

/* Deja el chip como al encender */
void opl2_iniciar(Opl2 *o);
/* Reinicio del chip: registros, operadores y canales; no toca los contadores del LFO ni el ruido */
void opl2_reiniciar(Opl2 *o);
/* Escritura de un registro, también el 4 (modo): su efecto en los temporizadores va aparte (opl2_temporizadores) */
void opl2_escribir(Opl2 *o, uint8_t reg, uint8_t dato);
/* Desbordamiento del temporizador 1: con el modo CSM (bit 7 del registro 8) pulsa la tecla de todos los canales */
void opl2_csm(Opl2 *o);
/* Una muestra, ya como sale del DAC YM3014 (16 bits con recorte flotante) */
int32_t opl2_muestra(Opl2 *o);

#endif
