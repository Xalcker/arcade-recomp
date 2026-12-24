/*
 * El driver de Sunset Riders sin ROM: qué llega a los puertos de la placa según lo que el set tiene cableado, y los datos
 * del contrato.
 */
#include <stdio.h>
#include <string.h>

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

    /* ssriders: cuatro jugadores sin Start; el tercer botón no existe */
    CHECK(kt2_controles_de_set("ssriders", &m.jugadores, &m.start) == 0);
    controles(&m, &e);
    CHECK(m.g.pulsado[0] == 0x11);
    CHECK(m.g.pulsado[1] == 0x26);
    CHECK(m.g.pulsado[2] == 0x08);
    CHECK(m.g.pulsado[3] == 0x10);
    CHECK(m.g.monedas == 0x0F);

    /* ssridersuda: con Start */
    CHECK(kt2_controles_de_set("ssridersuda", &m.jugadores, &m.start) == 0);
    controles(&m, &e);
    CHECK(m.g.pulsado[0] == 0x91);
    CHECK(m.g.pulsado[2] == 0x88);

    /* ssridersebd: dos jugadores; lo de los otros dos y sus monedas no llega */
    CHECK(kt2_controles_de_set("ssridersebd", &m.jugadores, &m.start) == 0);
    controles(&m, &e);
    CHECK(m.g.pulsado[0] == 0x91);
    CHECK(m.g.pulsado[2] == 0 && m.g.pulsado[3] == 0);
    CHECK(m.g.monedas == 0x03);

    /* soltar */
    memset(&e, 0, sizeof e);
    controles(&m, &e);
    CHECK(m.g.pulsado[0] == 0 && m.g.pulsado[1] == 0 && m.g.monedas == 0);

    /* todos los sets del cargador tienen sus controles */
    int n = 0;
    for (const char *set; (set = kt2_nombre_de_set(n)) != NULL; n++)
        CHECK(kt2_controles_de_set(set, &m.jugadores, &m.start) == 0);
    CHECK(n == 13);
    CHECK(kt2_controles_de_set("tmnt2", &m.jugadores, &m.start) == 1);

    CHECK(strcmp(arcade_juego.id, "ssriders") == 0);
    CHECK(arcade_juego.ancho == 288 && arcade_juego.alto == 224);
    CHECK(arcade_juego.cuadros_por_segundo > 59.18 && arcade_juego.cuadros_por_segundo < 59.19);
    CHECK(arcade_juego.estado_tam(&m) == kt2_estado_tam());

    if (fallos) { fprintf(stderr, "test_driver: %d fallos\n", fallos); return 1; }
    puts("test_driver: PASS");
    return 0;
}
