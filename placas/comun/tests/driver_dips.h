/*
 * Los interruptores DIP de cada set, en las pruebas del driver (test_driver.c de aquí y el de cps1): que su tabla esté bien hecha, que quepan
 * en una página del menú, y que la placa se abra con los de fábrica. Devuelve cuántas cosas no se cumplen, dichas una a una.
 */
#ifndef DRIVER_DIPS_H
#define DRIVER_DIPS_H

#include <stdio.h>

#include "arcade_juego.h"

static int interruptores_mal(const char *carpeta)
{
    const ArcadeSets *t = arcade_juego.sets;
    int mal = 0, vistos = 0;
#define DIP_OK(c) do { if (!(c)) { mal++; printf("FALLO en los interruptores de %s, %s: %s\n", s, d->clave, #c); } } while (0)
    for (int i = 0; i < t->n; i++) {
        const char *s = t->sets[i].set;
        const ArcadeDips *dips = arcade_dips(t, s);
        char err[1200] = "";
        void *m = dips && arcade_juego.interruptor ? arcade_juego.abrir(carpeta, s, 0, err, sizeof err) : NULL;
        uint8_t banco[ARCADE_BANCOS] = { 0 };
        int filas = 0;
        if (dips && !arcade_juego.interruptor) { printf("FALLO: %s tiene interruptores y el driver no dice dónde están\n", s); return mal + 1; }
        for (int b = 0; m && b < t->n_bancos; b++) banco[b] = *arcade_juego.interruptor(m, b);
        for (int k = 0; dips && k < dips->n; k++) {
            const ArcadeDip *d = &dips->dip[k];
            int fabrica = 0;
            DIP_OK(d->banco < t->n_bancos && d->si_banco < t->n_bancos && t->n_bancos <= ARCADE_BANCOS && d->n >= 1 && d->mascara);
            for (int v = 0; v < d->n; v++) {
                DIP_OK(!(d->bits[v] & ~d->mascara) && d->valores[v]);
                fabrica += d->bits[v] == d->fabrica;
            }
            DIP_OK(fabrica == 1);
            if (!m || !arcade_dip_existe(d, banco)) continue;
            filas++;
            DIP_OK((banco[d->banco] & d->mascara) == d->fabrica);
        }
        if (filas > ARCADE_OPCIONES) { mal++; printf("FALLO: los %d interruptores de %s no caben en el menú\n", filas, s); }
        vistos += m != NULL;
        if (m) arcade_juego.cerrar(m);
    }
#undef DIP_OK
    printf("interruptores: %d sets, %d fallos\n", vistos, mal);
    return mal;
}

#endif
