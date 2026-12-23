/*
 * En qué momento el 68000 decide si atiende una interrupción, instrucción por instrucción, como lo hace MAME 0.289 (su núcleo
 * sigue el microcódigo). No es «al terminar la instrucción»: la decisión se toma antes, normalmente en la última lectura de la
 * siguiente palabra, así que una IRQ que llega después espera una instrucción más. Sin esto una placa se separa de MAME en
 * pocos cuadros. Es un complemento de nucleos/m68k, que no lo necesita para nada más. Datos y licencia: PROCEDENCIA.md.
 */
#ifndef M68K_IRQ_H
#define M68K_IRQ_H

#include <stdint.h>

/*
 * Para la instrucción de código `op` que duró `ciclos`: desde su comienzo, hasta qué ciclo tiene que estar puesta la IRQ para
 * atenderse al terminarla. 0 = tenía que estar puesta antes de que empezara.
 */
uint32_t m68k_irq_punto(uint16_t op, uint32_t ciclos);

#endif
