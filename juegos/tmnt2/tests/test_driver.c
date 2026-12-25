/*
 * El driver de TMNT2 sin ROM: qué llega a los puertos de la placa según lo que el set tiene cableado, y los datos del
 * contrato.
 */
#include <stdio.h>
#include <string.h>

#include "estado.h"
#include "kt2_driver.c"
#include "../driver.c"

static int fallos = 0;

#define CHECK(c) do { \
        if (!(c)) { fprintf(stderr, "FALLA %s:%d: %s\n", __FILE__, __LINE__, #c); fallos++; } \
    } while (0)

static Maquina m;

int main(void)
{
    ArcadeEntradas e;
    memset(&e, 0, sizeof e);
    e.jugador[0] = ARCADE_IZQ | ARCADE_B1 | ARCADE_B3 | ARCADE_START;
    e.jugador[1] = ARCADE_DER | ARCADE_ARR | ARCADE_B2;
    e.jugador[2] = ARCADE_ABA | ARCADE_START;
    e.jugador[3] = ARCADE_B1;
    e.monedas = 0x0F;
    m.g.monedas = 0x20;          /* un botón de servicio pulsado por otro lado: no es de los controles */

    /* tmnt2: cuatro jugadores sin Start; el tercer botón no existe */
    CHECK(kt2_controles_de_set("tmnt2", &m.jugadores, &m.start) == 0);
    controles(&m, &e);
    CHECK(m.g.pulsado[0] == 0x11);
    CHECK(m.g.pulsado[1] == 0x26);
    CHECK(m.g.pulsado[2] == 0x08);
    CHECK(m.g.pulsado[3] == 0x10);
    CHECK(m.g.monedas == 0x2F);

    /* tmnt2a: con Start */
    CHECK(kt2_controles_de_set("tmnt2a", &m.jugadores, &m.start) == 0);
    controles(&m, &e);
    CHECK(m.g.pulsado[0] == 0x91);
    CHECK(m.g.pulsado[2] == 0x88);

    /* tmnt22pu: dos jugadores; lo de los otros dos y sus monedas no llega */
    CHECK(kt2_controles_de_set("tmnt22pu", &m.jugadores, &m.start) == 0);
    controles(&m, &e);
    CHECK(m.g.pulsado[0] == 0x91);
    CHECK(m.g.pulsado[2] == 0 && m.g.pulsado[3] == 0);
    CHECK(m.g.monedas == 0x23);

    /* soltar */
    memset(&e, 0, sizeof e);
    controles(&m, &e);
    CHECK(m.g.pulsado[0] == 0 && m.g.pulsado[1] == 0 && m.g.monedas == 0x20);

    CHECK(arcade_juego.sets == &kt2_roms && strcmp(kt2_roms.id, "tmnt2") == 0);
    CHECK(arcade_set(arcade_juego.sets, arcade_juego.set, NULL, 0) != NULL);
    CHECK(arcade_juego.estado_tam(&m) == estado_cota(sizeof(Kt2)));

    if (fallos) { fprintf(stderr, "test_driver: %d fallos\n", fallos); return 1; }
    puts("test_driver: PASS");
    return 0;
}
