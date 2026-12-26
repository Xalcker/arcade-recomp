/*
 * La CPU del Hitachi HD6301 (y HD6303, HD63701...): un 6801 con seis instrucciones más y otros ciclos. Aquí solo está la CPU. Los puertos, los
 * temporizadores y el puerto serie del chip son direcciones de su bus (de 0000 a 0027 según el modelo), así que los pone la placa; la que no los
 * use, no tiene que hacer nada.
 *
 * La placa pone un hd6301_host.h con el nombre de una estructura (HD6301_HOST) y el de su cabecera (HD6301_HOST_HEADER). De ella se usan cpu
 * (Hd6301) y cyc: si el chip no es la CPU principal, es una aparte y no la de la placa. Y define las dos funciones del bus.
 *
 * cyc avanza al terminar cada instrucción: todos sus accesos llevan la hora a la que empieza, como en MAME.
 */
#ifndef HD6301_H
#define HD6301_H

#include <stdint.h>

#include "hd6301_host.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Las banderas de cc */
enum { HD_C = 0x01, HD_V = 0x02, HD_Z = 0x04, HD_N = 0x08, HD_I = 0x10, HD_H = 0x20 };

typedef struct {
    uint8_t  a, b, cc;
    uint8_t  irq;               /* el nivel de la línea IRQ1 */
    uint8_t  nmi_linea, nmi;    /* el de la NMI, que se atiende por flanco, y si queda una por atender */
    uint8_t  espera;            /* HD_EN_WAI o HD_EN_SLP: parada hasta la siguiente interrupción */
    uint8_t  ilegal;            /* 1: pasó por un código que no existe, que esta CPU atiende como una interrupción (TRAP) */
    uint16_t x, s, pc;
    uint16_t ilegal_pc;         /* y dónde estaba el primero */
} Hd6301;

enum { HD_EN_WAI = 1, HD_EN_SLP = 2 };

struct HD6301_HOST;

/* --- Lo que define la placa --- */

uint8_t hd6301_leer(struct HD6301_HOST *g, uint16_t a);
void    hd6301_escribir(struct HD6301_HOST *g, uint16_t a, uint8_t v);

/* --- La CPU --- */

/* El reset: el PC sale de FFFE y las interrupciones quedan cerradas. A, B, X y S se quedan como estaban */
void hd6301_reiniciar(struct HD6301_HOST *g);

/* El nivel de la línea de la NMI. El de la IRQ1 se pone en su campo */
void hd6301_linea_nmi(Hd6301 *k, int nivel);

/* Entra en la NMI o en la IRQ1 si toca. 1 si entró */
int hd6301_atender(struct HD6301_HOST *g);

/* Una instrucción, sin mirar antes las interrupciones; un ciclo si está parada. TAP y CLI corren también la que sigue, que va siempre antes de la
 * interrupción que dejan pasar */
void hd6301_paso(struct HD6301_HOST *g);

/* Lo que tarda cada código, para las pruebas; 0 si no existe */
extern const uint8_t hd6301_ciclos[256];

#ifdef __cplusplus
}
#endif

#endif
