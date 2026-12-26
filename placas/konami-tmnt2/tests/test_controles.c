/*
 * Qué llega a los puertos de la placa konami-tmnt2 desde la ventana común, según lo que cada set tiene cableado (dos o cuatro
 * jugadores, con botón Start o sin él). Sin ROM; la compila cada juego de la placa (placas/comun/tests/compuertas.py).
 */
#include <stdio.h>
#include <string.h>

#include "kt2_driver.c"
#include "driver.c"

static int total, fallos;
#define OK(c) do { total++; if (!(c)) { fallos++; printf("FALLO línea %d (%s): %s\n", __LINE__, set, #c); } } while (0)

static Maquina m;

/* Un control con todo pulsado y otro con cada cosa por separado: el bit que le toca en su puerto */
static const struct { unsigned control; u8 bit; } CONTROLES[] = {
    { ARCADE_IZQ, 0x01 }, { ARCADE_DER, 0x02 }, { ARCADE_ARR, 0x04 }, { ARCADE_ABA, 0x08 }, { ARCADE_B1, 0x10 }, { ARCADE_B2, 0x20 },
};

int main(void)
{
    int con_dos = 0, con_start = 0;
    for (int i = 0; i < kt2_roms.n; i++) {
        const char *set = roms_nombre(&kt2_roms, i);
        ArcadeEntradas e;
        OK(kt2_controles_de_set(set, &m.jugadores, &m.start) == 0);
        OK(m.jugadores == 2 || m.jugadores == 4);
        con_dos += m.jugadores == 2;
        con_start += m.start != 0;
        m.g.monedas = 0x20;                 /* un botón de servicio pulsado por otro lado: no es de los controles */
        for (int j = 0; j < 4; j++)
            for (int c = 0; c < ROM_N(CONTROLES); c++) {
                memset(&e, 0, sizeof e);
                e.jugador[j] = CONTROLES[c].control | ARCADE_B3;                    /* el tercer botón no existe */
                e.monedas = 1u << j;
                controles(&m, &e);
                const int esta = j < m.jugadores;                                   /* lo de los que no están no llega */
                for (int k = 0; k < 4; k++) OK(m.g.pulsado[k] == (k == j && esta ? CONTROLES[c].bit : 0));
                OK(m.g.monedas == (0x20 | (esta ? 1u << j : 0)));
            }
        memset(&e, 0, sizeof e);
        e.jugador[1] = ARCADE_START;
        controles(&m, &e);
        OK(m.g.pulsado[1] == (m.start ? 0x80 : 0));
        memset(&e, 0, sizeof e);
        controles(&m, &e);
        OK(m.g.pulsado[1] == 0 && m.g.monedas == 0x20);
    }
    const char *set = "todos";
    OK(con_dos > 0 && con_dos < kt2_roms.n && con_start > 0 && con_start < kt2_roms.n);     /* hay de las dos clases */
    OK(kt2_controles_de_set("no-existe", &m.jugadores, &m.start) == 1);
    printf("%d comprobaciones, %d fallos\n", total, fallos);
    return fallos ? 1 : 0;
}
