/*
 * Volcado por cuadro del oráculo (formato v1, docs/ORACULO.md). El mismo que escribe mame/volcado_cuadros.lua.
 *
 * Cuadro: cada entrada del 68000 a la IRQ de nivel 4 (línea 32). La muestra se toma con el contexto ya apilado, antes de la
 * primera instrucción del manejador. Regiones: la RAM de trabajo, la paleta, la RAM de sprites (con cada byte duplicado, como
 * la ve el 68000), la RAM del Z80 (llevado antes hasta ese instante) y la RAM sin las pilas.
 */
#ifndef SNOWBROS_ORACULO_H
#define SNOWBROS_ORACULO_H

#include "snowbros.h"

/* La RAM sin las pilas: se deja fuera desde aquí hasta el final de la RAM (la de supervisor nace en 0x103FFE) */
#define SB_PILA_DESDE 0x103E00u

extern int snowbros_oraculo_activo;

/* Abre el volcado. maximo: cuántas entradas se anotan (0 = todas). 0 si va bien */
int snowbros_oraculo_abrir(Snowbros *g, const char *ruta, const char *set, u64 maximo);
void snowbros_oraculo_cerrar(void);
int snowbros_oraculo_hecho(void);       /* ¿ya se anotó la última entrada pedida? */
void snowbros_oraculo_binarios(const char *carpeta);    /* además, la RAM, la paleta y los sprites de cada muestra */

void snowbros_oraculo_irq(Snowbros *g, int nivel);
void snowbros_oraculo_despues(Snowbros *g);
void snowbros_oraculo_lectura(Snowbros *g, u32 a, u16 valor, int bytes);
void snowbros_oraculo_escritura(Snowbros *g, u32 a, u16 dato, u16 mascara);
/* OUT del Z80 al YM3812 o al latch, en el ciclo T `t` */
void snowbros_oraculo_z80(Snowbros *g, u16 puerto, u8 v, u64 t);

#endif
