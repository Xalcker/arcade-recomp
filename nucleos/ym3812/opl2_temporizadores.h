/*
 * Temporizadores 1 y 2, indicadores de estado y línea de IRQ del YM3812 (OPL2), sin la síntesis. Registros y estado según la
 * hoja de datos del chip; los periodos y el multiplicador de 16 que corre libre, como los hace ymfm (ver PROCEDENCIA.md).
 *
 * El tiempo lo pone la placa en sus propias unidades: al iniciar dice cuántas son un ciclo del reloj del chip (con un Z80 al
 * doble de la frecuencia del YM3812, 2).
 */
#ifndef OPL2_TEMPORIZADORES_H
#define OPL2_TEMPORIZADORES_H

#include <stdint.h>

#define OPL2_NUNCA (~(uint64_t)0)

typedef struct {
    uint64_t t1, t2;            /* instante del próximo desbordamiento; OPL2_NUNCA: parado */
    uint32_t unidades;          /* unidades de tiempo de la placa por ciclo del reloj del chip */
    uint8_t  reg2, reg3, reg4;  /* valor del temporizador 1, del 2 y control */
    uint8_t  estado;            /* bit 6: desbordó el 1; bit 5: el 2 */
} Opl2Temp;

void opl2_temp_iniciar(Opl2Temp *t, uint32_t unidades);
/* Escritura de dato en el registro 2, 3 o 4 en el instante `ahora`; los demás registros no cambian nada aquí */
void opl2_temp_escribir(Opl2Temp *t, uint8_t registro, uint8_t dato, uint64_t ahora);
/* Instante del próximo desbordamiento */
uint64_t opl2_temp_siguiente(const Opl2Temp *t);
/* Hace el desbordamiento de opl2_temp_siguiente */
void opl2_temp_vencer(Opl2Temp *t);
/* Lo que se lee del puerto de estado */
uint8_t opl2_temp_estado(const Opl2Temp *t);
/* La línea IRQ del chip (de nivel) */
int opl2_temp_irq(const Opl2Temp *t);

#endif
