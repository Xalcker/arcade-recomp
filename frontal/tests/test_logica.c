/* Pruebas de la parte de `frontal` que no depende de SDL (../src/logica.c). Sale con 1 si algo falla */
#include <stdio.h>
#include <string.h>

#include "logica.h"

static int fallos, total;
#define CHECK(cond, que) do { total++; if (!(cond)) { fallos++; printf("FALLA (línea %d): %s\n", __LINE__, que); } } while (0)

int main(int argc, char **argv)
{
    CHECK(arcade_accion_de_nombre("j1_izq") == AC_DE(0, AC_IZQ), "j1_izq");
    CHECK(arcade_accion_de_nombre("j4_moneda") == AC_DE(3, AC_MONEDA), "j4_moneda");
    CHECK(arcade_accion_de_nombre("salir") == AC_SALIR && arcade_accion_de_nombre("pantalla") == AC_PANTALLA, "órdenes");
    CHECK(arcade_accion_de_nombre("j5_izq") == -1 && arcade_accion_de_nombre("j1_") == -1 &&
          arcade_accion_de_nombre("izq") == -1 && arcade_accion_de_nombre("") == -1, "nombres que no existen");

    uint8_t pulsada[AC_TOTAL] = { 0 }, antes[AC_TOTAL] = { 0 };
    ArcadeEntradas e;
    pulsada[AC_DE(0, AC_IZQ)] = pulsada[AC_DE(0, AC_B1)] = pulsada[AC_DE(0, AC_START)] = 1;
    pulsada[AC_DE(2, AC_ABA)] = pulsada[AC_DE(3, AC_MONEDA)] = pulsada[AC_DE(1, AC_MONEDA)] = 1;
    arcade_entradas_de(pulsada, &e);
    CHECK(e.jugador[0] == (ARCADE_IZQ | ARCADE_B1 | ARCADE_START), "los bits del jugador 1");
    CHECK(e.jugador[1] == 0 && e.jugador[2] == ARCADE_ABA && e.jugador[3] == 0, "cada jugador aparte");
    CHECK(e.monedas == (1u << 1 | 1u << 3), "las monedas van aparte de los controles");

    /* los seis botones: B5 y B6 van en los bits que siguen a Start */
    {
        uint8_t seis[AC_TOTAL] = { 0 };
        ArcadeEntradas f;
        for (int k = 0; k < ARCADE_BOTONES; k++) seis[AC_DE(1, AC_BOTON(k))] = 1;
        arcade_entradas_de(seis, &f);
        CHECK(f.jugador[1] == (ARCADE_B1 | ARCADE_B2 | ARCADE_B3 | ARCADE_B4 | ARCADE_B5 | ARCADE_B6), "los seis botones");
        CHECK(arcade_accion_de_nombre("j2_b5") == AC_DE(1, AC_B5) && arcade_accion_de_nombre("j2_b6") == AC_DE(1, AC_B6),
              "j2_b5 y j2_b6");
    }
    CHECK(arcade_mando_botones(0, ~0u) == 0, "sin botones, el mando no pulsa ninguno");
    CHECK(arcade_botones(0) == 0 && arcade_botones(1) == 1 && arcade_botones(6) == 6 && arcade_botones(9) == 6, "cuántos");
    CHECK(arcade_mando_botones(2, MANDO_OESTE) == 1 && arcade_mando_botones(2, MANDO_ESTE) == 1 &&
          arcade_mando_botones(2, MANDO_SUR) == 2 && arcade_mando_botones(2, MANDO_NORTE) == 2, "dos: repetidos");
    CHECK(arcade_mando_botones(2, MANDO_DERECHO | MANDO_GATILLO) == 0, "dos: los superiores no hacen nada");
    CHECK(arcade_mando_botones(1, MANDO_SUR) == 0, "uno: no hay botón 2");
    {
        static const unsigned orden[6] = {
            MANDO_OESTE, MANDO_NORTE, MANDO_DERECHO, MANDO_SUR, MANDO_ESTE, MANDO_GATILLO
        };
        int bien = 1;
        for (int k = 0; k < 6; k++) bien &= arcade_mando_botones(6, orden[k]) == 1u << k;
        CHECK(bien, "seis: cada uno el suyo");
    }

    CHECK(arcade_ordenes(antes, pulsada) == 0, "los controles no son órdenes");
    pulsada[AC_GUARDAR] = 1;
    CHECK(arcade_ordenes(antes, pulsada) == AC_ORDEN(AC_GUARDAR), "guardar");
    CHECK(arcade_ordenes(antes, pulsada) == 0, "sostenida no repite");
    pulsada[AC_GUARDAR] = 0;
    CHECK(arcade_ordenes(antes, pulsada) == 0, "soltar no es orden");
    pulsada[AC_GUARDAR] = pulsada[AC_SALIR] = 1;
    CHECK(arcade_ordenes(antes, pulsada) == (AC_ORDEN(AC_GUARDAR) | AC_ORDEN(AC_SALIR)), "dos a la vez");

    CHECK(arcade_accion_de_nombre("menu") == AC_MENU && arcade_accion_de_nombre("rebobinar") == AC_REBOBINAR &&
          arcade_accion_de_nombre("ranura_ant") == AC_RANURA_ANT && arcade_accion_de_nombre("m_atras") == AC_M_ATRAS,
          "órdenes del menú");

    /* las teclas del menú: al pulsar y, las direcciones, repitiendo */
    uint8_t m[AC_TOTAL] = { 0 };
    ArcadeRepeticion rep;
    arcade_menu_reiniciar(&rep, m, 0.0);
    m[AC_M_ABA] = m[AC_M_ACEPTAR] = 1;
    CHECK(arcade_menu_teclas(&rep, m, 1.0) == (MI_ABA | MI_ACEPTAR), "al pulsar");
    CHECK(arcade_menu_teclas(&rep, m, 1.2) == 0, "todavía no repite");
    CHECK(arcade_menu_teclas(&rep, m, 1.41) == MI_ABA, "repite la dirección, no aceptar");
    CHECK(arcade_menu_teclas(&rep, m, 1.44) == 0 && arcade_menu_teclas(&rep, m, 1.49) == MI_ABA, "cada 0,07 s");
    memset(m, 0, sizeof m);
    CHECK(arcade_menu_teclas(&rep, m, 2.0) == 0, "soltar no hace nada");
    m[AC_M_ATRAS] = 1;
    arcade_menu_reiniciar(&rep, m, 3.0);
    CHECK(arcade_menu_teclas(&rep, m, 3.1) == 0, "lo que ya estaba pulsado al abrir no cuenta");

    /* asignar teclas: se intercambian y las del programa no se dan */
    int codigo[AC_TOTAL] = { 0 };
    static const int reservadas[] = { 99, 100 };
    codigo[AC_DE(0, AC_B1)] = 10;
    codigo[AC_DE(1, AC_B2)] = 20;
    CHECK(arcade_asignar(codigo, AC_DE(0, AC_B1), 20, reservadas, 2) == 0, "asigna");
    CHECK(codigo[AC_DE(0, AC_B1)] == 20 && codigo[AC_DE(1, AC_B2)] == 10, "quien la tenía se queda con la otra");
    CHECK(arcade_asignar(codigo, AC_DE(0, AC_B1), 100, reservadas, 2) == -1 && codigo[AC_DE(0, AC_B1)] == 20, "reservada");
    CHECK(arcade_asignar(codigo, AC_DE(0, AC_B1), 20, reservadas, 2) == 0 && codigo[AC_DE(1, AC_B2)] == 10, "la que ya tenía");

    /* el guion: argv[1] es una carpeta donde escribir */
    static ArcadeGuion g;
    char ruta[600], err[200];
    snprintf(ruta, sizeof ruta, "%s/guion.txt", argc > 1 ? argv[1] : ".");
    FILE *f = fopen(ruta, "w");
    CHECK(f != NULL, "se puede escribir el guion");
    if (!f) return 1;
    fputs("# comentario\n\n5 8 j1_b1\n7 9 guardar\n", f);
    fclose(f);
    CHECK(arcade_guion_leer(&g, ruta, err, sizeof err) == 0 && g.n == 2, "lee dos líneas");
    for (long c = 4; c <= 9; c++) {
        uint8_t p[AC_TOTAL] = { 0 };
        arcade_guion_aplicar(&g, c, p);
        CHECK(p[AC_DE(0, AC_B1)] == (c >= 5 && c < 8), "j1_b1 en los cuadros [5, 8)");
        CHECK(p[AC_GUARDAR] == (c >= 7 && c < 9), "guardar en los cuadros [7, 9)");
    }
    f = fopen(ruta, "w");
    if (!f) return 1;
    fputs("1 2 t:Keypad 8  \n3 4 t:Z\n", f);
    fclose(f);
    CHECK(arcade_guion_leer(&g, ruta, err, sizeof err) == 0 && g.n == 2 && g.linea[0].accion == -1 &&
          !strcmp(g.linea[0].tecla, "Keypad 8") && !strcmp(g.linea[1].tecla, "Z"), "líneas de teclas, con espacios");
    uint8_t q[AC_TOTAL] = { 0 }, nada[AC_TOTAL] = { 0 };
    arcade_guion_aplicar(&g, 1, q);
    CHECK(!memcmp(q, nada, sizeof q), "las teclas no son acciones");
    f = fopen(ruta, "w");
    if (!f) return 1;
    fputs("1 2 j1_b1\n3 4 nada\n", f);
    fclose(f);
    CHECK(arcade_guion_leer(&g, ruta, err, sizeof err) == 1 && strstr(err, "línea 2"), "dice qué línea no vale");
    f = fopen(ruta, "w");
    if (!f) return 1;
    fputs("1 2 t:\n", f);
    fclose(f);
    CHECK(arcade_guion_leer(&g, ruta, err, sizeof err) == 1, "una tecla sin nombre");
    CHECK(arcade_guion_leer(&g, "no/existe.txt", err, sizeof err) == 1, "un guion que no está");

    int x, y, w, h;
    arcade_encajar(896, 672, &x, &y, &w, &h);
    CHECK(x == 0 && y == 0 && w == 896 && h == 672, "4:3 llena la ventana");
    arcade_encajar(1920, 1080, &x, &y, &w, &h);
    CHECK(x == 240 && y == 0 && w == 1440 && h == 1080, "bandas a los lados");
    arcade_encajar(600, 800, &x, &y, &w, &h);
    CHECK(x == 0 && y == 175 && w == 600 && h == 450, "bandas arriba y abajo");

    printf("test_logica: %d comprobaciones, %d fallos\n", total, fallos);
    return fallos != 0;
}
