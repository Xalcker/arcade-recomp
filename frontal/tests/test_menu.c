/* El menú (../src/menu.c) sin SDL: qué pide cada pulsación y que el dibujo no se salga de la capa. Sale con 1 si algo falla */
#include <stdio.h>
#include <string.h>

#include "menu.h"

static int fallos, total;
#define CHECK(cond, que) do { total++; if (!(cond)) { fallos++; printf("FALLA (línea %d): %s\n", __LINE__, que); } } while (0)

static Menu m;

/* Baja `n` filas en la página que esté abierta */
static void bajar(int n)
{
    for (int i = 0; i < n; i++) menu_entrada(&m, MI_ABA);
}

int main(void)
{
    menu_abrir(&m, 2, 80, 0, 1u << 2);
    CHECK(menu_entrada(&m, 0) == MENU_NADA, "sin pulsar no pide nada");
    CHECK(menu_entrada(&m, MI_ACEPTAR) == MENU_CERRAR, "la primera fila continúa");
    CHECK(menu_entrada(&m, MI_ATRAS) == MENU_CERRAR, "atrás cierra");
    CHECK(menu_entrada(&m, MI_ARR) == MENU_NADA && m.fila == 7, "arriba desde la primera va a la última");
    CHECK(menu_entrada(&m, MI_ACEPTAR) == MENU_SALIR, "la última sale del juego");

    menu_abrir(&m, 2, 80, 0, 1u << 2);
    bajar(1);
    CHECK(menu_entrada(&m, MI_DER) == MENU_RANURA && m.ranura == 3, "derecha cambia la ranura");
    CHECK(menu_entrada(&m, MI_ACEPTAR) == MENU_GUARDAR, "guardar");
    bajar(1);
    CHECK(menu_entrada(&m, MI_IZQ) == MENU_RANURA && m.ranura == 2, "la ranura es la misma para cargar");
    CHECK(menu_entrada(&m, MI_ACEPTAR) == MENU_CARGAR, "cargar");
    for (int i = 0; i < 3; i++) menu_entrada(&m, MI_IZQ);
    CHECK(m.ranura == 9, "las ranuras dan la vuelta");
    bajar(1);
    CHECK(menu_entrada(&m, MI_ACEPTAR) == MENU_REINICIAR, "reiniciar");
    bajar(1);
    CHECK(menu_entrada(&m, MI_DER) == MENU_VOLUMEN && m.volumen == 85, "sube el volumen de 5 en 5");
    for (int i = 0; i < 10; i++) menu_entrada(&m, MI_DER);
    CHECK(m.volumen == 100 && menu_entrada(&m, MI_DER) == MENU_NADA, "no pasa de 100");
    for (int i = 0; i < 30; i++) menu_entrada(&m, MI_IZQ);
    CHECK(m.volumen == 0, "no baja de 0");
    bajar(1);
    CHECK(menu_entrada(&m, MI_ACEPTAR) == MENU_PANTALLA && menu_entrada(&m, MI_DER) == MENU_PANTALLA, "pantalla completa");

    /* controles */
    bajar(1);
    CHECK(menu_entrada(&m, MI_ACEPTAR) == MENU_NADA && m.pagina == 1 && m.fila_ctl == 0, "abre los controles");
    CHECK(menu_entrada(&m, MI_DER) == MENU_NADA && m.jugador == 1, "cambia de jugador");
    menu_entrada(&m, MI_IZQ);
    menu_entrada(&m, MI_IZQ);
    CHECK(m.jugador == 3, "los jugadores dan la vuelta");
    bajar(5);
    CHECK(menu_entrada(&m, MI_ACEPTAR) == MENU_ASIGNAR && m.esperando, "pide una tecla");
    CHECK(menu_control_elegido(&m) == AC_DE(3, AC_B1), "la del botón 1 del jugador 4");
    CHECK(menu_entrada(&m, MI_ATRAS | MI_ABA) == MENU_NADA && m.pagina == 1 && m.fila_ctl == 5, "esperando no se mueve");
    m.esperando = 0;
    bajar(4);
    CHECK(menu_entrada(&m, MI_ACEPTAR) == MENU_FABRICA, "teclas de fábrica");
    bajar(1);
    CHECK(menu_entrada(&m, MI_ACEPTAR) == MENU_NADA && m.pagina == 0, "volver");
    menu_entrada(&m, MI_ACEPTAR);
    CHECK(m.pagina == 1 && menu_entrada(&m, MI_ATRAS) == MENU_NADA && m.pagina == 0, "atrás vuelve sin cerrar");

    /* con seis botones la página de controles lista doce, y «Start» y «Moneda» bajan cuatro filas */
    menu_abrir(&m, 0, 80, 0, 0);
    CHECK(menu_controles(&m) == 8, "sin decir nada son dos botones");
    menu_botones(&m, 6);
    CHECK(menu_controles(&m) == 12, "seis botones");
    bajar(6);
    menu_entrada(&m, MI_ACEPTAR);
    bajar(10);
    CHECK(menu_entrada(&m, MI_ACEPTAR) == MENU_ASIGNAR && menu_control_elegido(&m) == AC_DE(0, AC_B6), "el botón 6");
    m.esperando = 0;
    bajar(1);
    CHECK(menu_control_elegido(&m) == AC_DE(0, AC_START), "start va tras los botones");
    bajar(2);
    CHECK(menu_entrada(&m, MI_ACEPTAR) == MENU_FABRICA, "teclas de fábrica, con seis");
    {
        static uint32_t grande[MENU_ANCHO * MENU_ALTO + 2];
        grande[0] = grande[MENU_ANCHO * MENU_ALTO + 1] = 0x12345678u;
        menu_dibujar(&m, grande + 1);
        CHECK(grande[0] == 0x12345678u && grande[MENU_ANCHO * MENU_ALTO + 1] == 0x12345678u, "con seis, nada fuera de la capa");
        CHECK(grande[1 + 3 * MENU_ANCHO + 24] == 0x99000000u && grande[1 + 4 * MENU_ANCHO + 24] == 0xFF6F8CFFu,
              "el panel crece: su borde está en la fila 4");
    }
    menu_botones(&m, 0);
    CHECK(menu_controles(&m) == 6 && menu_control(&m, 4) == AC_DE(0, AC_START), "sin botones, start va tras las direcciones");
    menu_botones(&m, 9);
    CHECK(menu_controles(&m) == 12, "nunca más de seis");

    /* las opciones del juego: una suelta, una página al momento, otra que reinicia y una no disponible */
    static const char *const no_si[] = { "No", "Sí" }, *const tres[] = { "uno", "dos", "tres" };
    static const ArcadeOpcion suelta[] = { { "a", "Suelta", no_si, 2, NULL } };
    static const ArcadeOpcion momento[] = { { "b", "Al momento", no_si, 2, "aviso de la opción" } };
    static const ArcadeOpcion luego[] = { { "c", "Primera", tres, 3, NULL }, { "d", "Segunda", no_si, 2, NULL } };
    static const ArcadePagina paginas[] = {
        { NULL, NULL, NULL, 0, 1, suelta },
        { "Mods", "aviso de la página", NULL, 0, 1, momento },
        { "Ajustes", NULL, NULL, 1, 2, luego },
    };
    menu_abrir(&m, 0, 80, 0, 0);
    menu_opciones(&m, paginas, 3);
    bajar(6);
    CHECK(menu_entrada(&m, MI_DER) == MENU_OPCION && m.pag == 0 && m.op == 0 && m.valor[0][0] == 1, "la suelta cambia");
    CHECK(menu_entrada(&m, MI_ACEPTAR) == MENU_OPCION && m.valor[0][0] == 0, "Enter da la vuelta");
    bajar(1);
    CHECK(menu_entrada(&m, MI_ACEPTAR) == MENU_NADA && m.pagina == 2 && m.pag == 1, "abre su página");
    CHECK(!strcmp(m.mensaje, "aviso de la página"), "con el aviso de la página");
    CHECK(menu_entrada(&m, MI_DER) == MENU_OPCION && m.valor[1][0] == 1, "se aplica al momento");
    CHECK(!strcmp(m.mensaje, "aviso de la opción"), "con el aviso de la opción");
    CHECK(menu_entrada(&m, MI_IZQ) == MENU_OPCION && !m.mensaje[0], "sin aviso en el primer valor");
    bajar(1);
    CHECK(menu_entrada(&m, MI_ACEPTAR) == MENU_NADA && m.pagina == 0 && m.fila == 7, "volver deja en la misma fila");
    bajar(1);
    menu_entrada(&m, MI_ACEPTAR);
    CHECK(m.pagina == 2 && m.pag == 2 && m.fila_op == 0, "la que reinicia");
    CHECK(menu_entrada(&m, MI_IZQ) == MENU_NADA && m.valor[2][0] == 2, "no aplica al cambiar");
    CHECK(menu_entrada(&m, MI_ATRAS) == MENU_NADA && m.pagina == 0 && m.valor[2][0] == 0, "atrás descarta");
    menu_entrada(&m, MI_ACEPTAR);
    bajar(2);
    CHECK(menu_entrada(&m, MI_ACEPTAR) == MENU_NADA && !strcmp(m.mensaje, "No hay cambios que guardar"), "sin cambios");
    bajar(2);                                    /* de «Guardar y reiniciar» pasa por «Volver» a la primera */
    menu_entrada(&m, MI_DER);
    bajar(2);
    CHECK(menu_entrada(&m, MI_ACEPTAR) == MENU_APLICAR && m.pag == 2 && m.valor[2][0] == 1, "guardar y reiniciar");
    menu_abrir(&m, 0, 80, 0, 0);
    menu_opciones(&m, paginas, 3);
    bajar(9);
    CHECK(menu_entrada(&m, MI_ACEPTAR) == MENU_NADA && m.pagina == 1, "los controles van tras las filas del juego");
    static const ArcadePagina cerrada[] = { { "Mods", NULL, "aquí no hay mods", 0, 1, momento } };
    menu_abrir(&m, 0, 80, 0, 0);
    menu_opciones(&m, cerrada, 1);
    bajar(6);
    CHECK(menu_entrada(&m, MI_ACEPTAR) == MENU_NADA && m.pagina == 0 && !strcmp(m.mensaje, "aquí no hay mods"), "cerrada");
    menu_abrir(&m, 0, 80, 0, 0);
    menu_opciones(&m, paginas, 3);

    /* el dibujo, en una capa con márgenes para ver que no se sale */
    static uint32_t capa[MENU_ANCHO * MENU_ALTO + 2];
    capa[0] = capa[MENU_ANCHO * MENU_ALTO + 1] = 0x12345678u;
    m.pag = 2;                                   /* la página de opciones abierta */
    for (int pagina = 0; pagina < 3; pagina++) {
        m.pagina = pagina;
        menu_mensaje(&m, "un mensaje larguísimo que no cabe de ninguna manera en el panel ¿verdad? ¡Sí!");
        menu_dibujar(&m, capa + 1);
        CHECK((capa[1] >> 24) != 0 && (capa[1] >> 24) != 0xFF, "alrededor del panel el juego se ve atenuado");
    }
    menu_dibujar_aviso("Guardado en la ranura 0", capa + 1);
    CHECK(capa[1] == 0, "el aviso no tapa el juego");
    CHECK(capa[0] == 0x12345678u && capa[MENU_ANCHO * MENU_ALTO + 1] == 0x12345678u, "nada fuera de la capa");

    printf("test_menu: %d comprobaciones, %d fallos\n", total, fallos);
    return fallos != 0;
}
