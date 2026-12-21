/*
 * YM2151 (OPM): síntesis FM de 8 canales con 4 operadores. Es un port a C del núcleo ymfm (Aaron Giles, BSD-3-Clause)
 * que usa MAME 0.289, con las mismas tablas y la misma aritmética entera, para que cada muestra salga igual.
 * Aquí solo está el generador de sonido; los temporizadores, el estado y el ocupado van en cada juego (el sonido de la placa).
 *
 * Copia común de arcade-recomp (ver PROCEDENCIA.md). Sale de ss_opm.c, ss_opm.h y ss_opm_tablas.h de Sunset Riders; lo único
 * que cambia es el nombre de los archivos y las guardas, y el respaldo de __builtin_clz para MSVC (el de Simpsons).
 *
 * Una muestra son 64 ciclos del reloj del chip (3,579545 MHz / 64 = 55930 Hz), 2 de prescaler por 32 operadores.
 */
#ifndef OPM_H
#define OPM_H

#include <stdint.h>

typedef struct {
    uint32_t fase;           /* fase de 10.10 bits */
    uint16_t att;            /* atenuación del envolvente, 10 bits */
    uint8_t  estado;         /* 1 ataque, 2 caída, 3 sostenido, 4 relajación */
    uint8_t  llave;          /* estado de la tecla */
    uint8_t  llave_viva;     /* bits de tecla pedida: 0 normal, 2 CSM */
    uint8_t  canal;          /* canal al que pertenece (registros del canal) */
    /* datos precalculados al preparar */
    uint32_t paso_fase;      /* 1 = recalcular cada muestra (PM activo) */
    uint32_t nivel_total;
    uint32_t bloque_freq;
    int32_t  detune;
    uint32_t multiplo;       /* x.1 */
    uint32_t sostenido;
    uint8_t  tasa[6];
} OpmOp;

typedef struct {
    uint8_t  reg[0x100];
    uint32_t lfo_cont;
    uint32_t ruido_lfsr;
    uint8_t  ruido_cont;
    uint8_t  ruido_est;
    uint8_t  lfo_am;
    int16_t  lfo_onda[4][256];     /* AM en el byte bajo, PM en el alto */
    OpmOp    op[32];
    int32_t  fb[8][2];
    int32_t  fb_entrada[8];
    uint32_t env_cont;
    uint32_t relojes;              /* muestras generadas desde el arranque (m_total_clocks) */
    uint32_t cuenta_prep;
    uint8_t  modificado;
    uint8_t  activos;              /* canales con algún operador sonando */
} Opm;

/* Deja el chip como al encender (registros a cero y operadores en relajación) */
void opm_iniciar(Opm *o);
/* Reinicio del chip: registros, operadores y canales; no toca el LFO ni el ruido */
void opm_reiniciar(Opm *o);
/* Escritura de un registro (todos menos el 0x14, que es de los temporizadores y solo se guarda con opm_modo) */
void opm_escribir(Opm *o, uint8_t reg, uint8_t dato);
/* Escritura del registro de modo 0x14: se guarda; la lógica de los temporizadores está fuera */
void opm_modo(Opm *o, uint8_t dato);
/* Tecla CSM en todos los canales (desbordamiento del timer A con el bit 7 del 0x14) */
void opm_csm(Opm *o);
/* Una muestra: salida[0] izquierda y salida[1] derecha, ya como en el DAC (16 bits con recorte flotante) */
void opm_muestra(Opm *o, int32_t salida[2]);

#endif
