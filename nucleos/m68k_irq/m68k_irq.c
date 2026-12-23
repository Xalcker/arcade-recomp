/*
 * Ver m68k_irq.h.
 */
#include "m68k_irq.h"
#include "m68k_irq_tabla.h"

#define N_ENTRADAS ((int)(sizeof ENTRADAS / sizeof ENTRADAS[0]))

static uint16_t indice[65536];      /* 1 + la primera entrada que cumple; 0: ninguna */
static int listo;

/* De la última entrada a la primera, escribiendo en todos los opcodes que cumple: así gana la primera */
static void iniciar(void)
{
    for (int i = N_ENTRADAS - 1; i >= 0; i--) {
        uint32_t libres = ~(uint32_t)ENTRADAS[i].mascara & 0xFFFFu, sub = libres;
        for (;;) {
            indice[ENTRADAS[i].valor | sub] = (uint16_t)(i + 1);
            if (!sub) break;
            sub = (sub - 1) & libres;
        }
    }
    listo = 1;
}

uint32_t m68k_irq_punto(uint16_t op, uint32_t ciclos)
{
    if (!listo) iniciar();
    if (indice[op]) {
        int primero = ENTRADAS[indice[op] - 1].primero, fin = primero + ENTRADAS[indice[op] - 1].n, ninguno = 1;
        for (int i = primero; i < fin; i++) {
            if (CAMINOS[i].total == ciclos) return CAMINOS[i].k < 0 ? 0 : (uint32_t)CAMINOS[i].k;
            if (CAMINOS[i].k >= 0) ninguno = 0;
        }
        if (ninguno) return 0;      /* RESET: ningún camino tiene un acceso antes del muestreo */
    }
    /* Una duración que la tabla no tiene: el caso común, la última lectura es la de la siguiente palabra */
    return ciclos >= 4 ? ciclos - 4 : 0;
}
