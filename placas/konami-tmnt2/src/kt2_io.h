/*
 * E/S de la placa konami-tmnt2 en el bus del 68000: las funciones de las filas del mapa (kt2_bus.c). Ver kt2_io.c.
 */
#ifndef KT2_IO_H
#define KT2_IO_H

#include "bus.h"
#include "kt2.h"

BusLeer     kt2_mandos_leer, kt2_monedas_leer, kt2_eeprom_leer, kt2_perro_leer, kt2_proteccion_leer, kt2_k053244_leer,
            kt2_k053260_leer, kt2_k052109_leer, kt2_nada_leer;
BusEscribir kt2_eeprom_escribir, kt2_control_escribir, kt2_perro_escribir, kt2_proteccion_escribir, kt2_k053244_escribir,
            kt2_k053260_escribir, kt2_kludge_escribir, kt2_k053251_escribir, kt2_k052109_escribir, kt2_nada_escribir;

/* NULL, o quien se entera de cada toque al watchdog (la medida de ciclos contra MAME, en tmnt2run) */
extern void (*kt2_gancho_watchdog)(Kt2 *g);

/* NULL, o quien se entera de cada escritura del 68000 a la paleta y a los chips (`a` alineada a palabra; `lanes`, los bytes
 * que cuentan: BUS_PAR, BUS_IMPAR o BUS_PALABRA): la medida del arranque contra MAME, en tmnt2run */
extern void (*kt2_gancho_escritura)(Kt2 *g, u32 a, u16 dato, u16 lanes);
/* NULL, o quien se entera de cada interrupción que atiende el 68000 (al empezar la entrada, con `cyc` en ese ciclo) */
extern void (*kt2_gancho_irq)(Kt2 *g, int level);

/* Pulsar (1) o soltar (0) botones: máscara con los bits del puerto (P1-P4: bits 0-7; monedas: bits 0-3 monedas, 4-7
 * servicios) */
void kt2_pulsar(Kt2 *g, int jugador, u8 mascara, int pulsado);
void kt2_pulsar_monedas(Kt2 *g, u8 mascara, int pulsado);

/* El chip de protección de cada juego, en 0x1C0800 (juegos/<id>/src/<juego>_prot.c). Leer: 1 y el valor en *v si el chip
 * contesta en `a` (dirección de palabra); 0 si ahí no hay nada que leer. Escribir: `palabra` = (a - 0x1C0800) / 2 */
int  kt2_prot_leer(Kt2 *g, u32 a, u16 *v);
void kt2_prot_escribir(Kt2 *g, u32 palabra, u16 dato, u16 lanes);

#endif
