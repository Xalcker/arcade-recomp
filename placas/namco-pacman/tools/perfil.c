/*
 * Lo que dice el perfil de cada set de un juego de la placa de Pac-Man, para que completar.py lo cuente en la ficha sin leer su C.
 *
 *   perfil CARPETA FOTOGRAMAS
 *
 * Una línea por set, con pares «dato valor» en hexadecimal: los del perfil, y cómo quedó el Z80 tras tantos fotogramas de la entrada de prueba
 * (el modo de interrupción, I y el vector). `perfil` es el número de su fila en <id>_juego.c.
 */
#include <stdio.h>
#include <stdlib.h>

#include "pac_juego.h"
#include "pac_placa.h"

static Pac g;

int main(int argc, char **argv)
{
    if (argc != 3) return 2;
    const int fotogramas = atoi(argv[2]);
    static int16_t audio[4096 * 2];
    for (int i = 0; i < pac_roms.n; i++) {
        const char *set = pac_roms.sets[i].set;
        char err[600];
        if (pac_cargar_set(&g, argv[1], set, err, sizeof err)) {
            fprintf(stderr, "%s\n", err);
            return 1;
        }
        pac_encender(&g);
        for (int k = 0; k < fotogramas; k++) {
            pac_entradas(&g, 0, 0, k % 500 >= 300 && k % 500 < 303, k % 500 >= 330 && k % 500 < 333);
            plan_cuadro(&g);
            while (pac_audio(&g, audio, 4096)) { }
        }
        const PacPerfil *p = pac_perfil(&g);
        const PacMandos *m = pac_mandos_de(&g);
        const PacMapa *d = pac_mapa_de(&g);
        printf("set %s perfil %x dsw1 %x dsw2 %x rom_alta %x tramos %x vector0 %x vector1 %x a_la_vez %x reposo %x boton1 %x boton2 %x "
               "moneda1 %x moneda2 %x credito %x start1 %x start2 %x prueba %x mesa %x tableros %x sonido %x sprites %x nadie %x irq %x altavoz %x volteo %x corridos %x girados %x im %x i %x "
               "vector %x\n",
               set, g.perfil, p->dsw[0], p->dsw[1], p->rom_alta, (unsigned)p->n_tramos, p->vector[0][0] << 8 | p->vector[0][1],
               p->vector[1][0] << 8 | p->vector[1][1], (unsigned)pac_juego.a_la_vez, m->reposo, m->boton[0], m->boton[1], m->moneda[0],
               m->moneda[1], m->credito, m->start[0], m->start[1], m->prueba, m->mesa, m->tableros, d->sonido, d->sprites, d->nadie, d->irq, d->altavoz, d->volteo, d->corridos, d->girados, g.cpu.im,
               g.cpu.i, g.vector);
    }
    return 0;
}
