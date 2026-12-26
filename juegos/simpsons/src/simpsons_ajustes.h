/*
 * Los ajustes de The Simpsons que el arcade guarda en su EEPROM (los de las opciones 7 y 8 de su modo de prueba), sobre la imagen de 128
 * bytes. El juego los lee al arrancar.
 */
#ifndef SIMPSONS_AJUSTES_H
#define SIMPSONS_AJUSTES_H

#include "simpsons.h"

typedef struct {
    const char *clave, *nombre;
    const char *const *valores;
    int n;                      /* cuántos valores; el que se guarda es su número */
    int donde;                  /* su byte de la EEPROM */
} SimpsonsAjuste;

#define SI_AJUSTES 8
extern const SimpsonsAjuste simpsons_ajuste[SI_AJUSTES];

int simpsons_ajuste_leer(const u8 *nv, int i);
/* Lo cambia y corrige la suma: con una que no cuadra, el juego vuelve a poner los de fábrica */
void simpsons_ajuste_poner(u8 *nv, int i, int valor);

/* 1 si esa imagen sirve para encender. Con una borrada (todo 0xFF) el juego arranca con la pantalla volteada y la da por mala */
int simpsons_nv_vale(const u8 *nv);

#endif
