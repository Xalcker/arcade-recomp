/*
 * La parte de `frontal` que no depende de SDL: qué se puede pedir con los controles, el guion de pruebas, las teclas asignables y
 * cómo encaja la imagen en la ventana. Así se prueba en cualquier equipo.
 */
#ifndef ARCADE_LOGICA_H
#define ARCADE_LOGICA_H

#include "arcade_juego.h"

/* Lo de cada jugador va seguido y en este orden: los once primeros son los bits de ARCADE_IZQ a ARCADE_B6 */
enum { AC_IZQ, AC_DER, AC_ARR, AC_ABA, AC_B1, AC_B2, AC_B3, AC_B4, AC_START, AC_B5, AC_B6, AC_MONEDA, AC_POR_JUGADOR };
#define AC_DE(jugador, accion) ((jugador) * AC_POR_JUGADOR + (accion))
/* La acción del botón de juego k, contando desde 0 */
#define AC_BOTON(k) ((k) < 4 ? AC_B1 + (k) : AC_B5 + (k) - 4)

/* Los botones de un mando que sirven de botones de juego, por su posición */
enum { MANDO_OESTE = 1, MANDO_SUR = 2, MANDO_ESTE = 4, MANDO_NORTE = 8, MANDO_DERECHO = 16, MANDO_GATILLO = 32 };

/* Cuántos botones de juego se usan si el juego declara `declarados`: de 1 a ARCADE_BOTONES, y 2 si no dice */
int arcade_botones(int declarados);
/* Qué botones del juego (bit k: el botón k + 1) pulsan los del mando (bits MANDO_*). Con uno o dos, cada uno se repite (oeste o
 * este; sur o norte); con más, van en dos filas: oeste, norte y el superior derecho; sur, este y el gatillo derecho */
unsigned arcade_mando_botones(int botones, unsigned mando);

/* Las órdenes del programa y las teclas del menú. AC_REBOBINAR y AC_AVANCE valen mientras están pulsadas; las demás, al pulsar.
 * Las AC_M_* mueven el menú y van en el mismo orden que los bits MI_* */
enum {
    AC_SALIR = ARCADE_JUGADORES * AC_POR_JUGADOR, AC_GUARDAR, AC_CARGAR, AC_REINICIAR, AC_PAUSA, AC_SILENCIO, AC_PANTALLA,
    AC_MENU, AC_RANURA_SIG, AC_RANURA_ANT, AC_REBOBINAR, AC_AVANCE, AC_SERVICIO,
    AC_M_ARR, AC_M_ABA, AC_M_IZQ, AC_M_DER, AC_M_ACEPTAR, AC_M_ATRAS,
    AC_TOTAL
};
#define AC_ORDEN(accion) (1u << ((accion) - AC_SALIR))

/* Lo que recibe el menú (un bit por pulsación, ya con repetición) */
enum { MI_ARR = 1, MI_ABA = 2, MI_IZQ = 4, MI_DER = 8, MI_ACEPTAR = 16, MI_ATRAS = 32 };

/* "j1_izq" ... "j4_moneda"; "salir", "guardar", "cargar", "reiniciar", "pausa", "silencio", "pantalla", "menu", "ranura_sig",
 * "ranura_ant", "rebobinar", "avance", "servicio", "m_arr", "m_aba", "m_izq", "m_der", "m_aceptar", "m_atras". -1 si no existe */
int arcade_accion_de_nombre(const char *nombre);

/* Las entradas de la placa según las acciones pulsadas */
void arcade_entradas_de(const uint8_t pulsada[AC_TOTAL], ArcadeEntradas *e);

/* Las órdenes (bits AC_ORDEN) cuya acción se acaba de pulsar. `antes` guarda cómo estaban y empieza en cero */
unsigned arcade_ordenes(uint8_t antes[AC_TOTAL], const uint8_t pulsada[AC_TOTAL]);

/* Teclas del menú con repetición: al pulsar y, si es una dirección que se mantiene, cada 0,07 s pasados 0,4 s */
typedef struct {
    uint8_t antes[6];
    double cuando[6];
} ArcadeRepeticion;

/* Al abrir el menú: lo que ya está pulsado no cuenta hasta soltarlo */
void arcade_menu_reiniciar(ArcadeRepeticion *r, const uint8_t pulsada[AC_TOTAL], double ahora);
unsigned arcade_menu_teclas(ArcadeRepeticion *r, const uint8_t pulsada[AC_TOTAL], double ahora);

/* codigo[a] es la tecla de la acción a (0 = ninguna). Da la tecla `nueva` al control `accion` de un jugador; si otro control ya la
 * usaba, ese se queda con la que tenía `accion`. -1 sin tocar nada si la tecla es de las reservadas para el programa */
int arcade_asignar(int codigo[AC_TOTAL], int accion, int nueva, const int *reservadas, int n);

/* Guion: sustituye al teclado y a los mandos para probar sin tocarlos. Líneas «desde hasta acción»: la acción está pulsada en
 * los cuadros desde <= n < hasta. «desde hasta t:NOMBRE» pulsa una tecla física, que pasa por las teclas configuradas (NOMBRE
 * como en el archivo de configuración: Z, Up, Keypad 8…). Se saltan las líneas vacías y las que empiezan con # */
#define ARCADE_GUION_MAX 256
typedef struct {
    int n;
    struct { long desde, hasta; int accion; char tecla[24]; } linea[ARCADE_GUION_MAX];   /* accion -1: es una tecla */
} ArcadeGuion;

int arcade_guion_leer(ArcadeGuion *g, const char *ruta, char *err, size_t errn);   /* 0 si va bien */
/* Marca las acciones del guion en ese cuadro (las teclas las aplica quien conozca el teclado) */
void arcade_guion_aplicar(const ArcadeGuion *g, long cuadro, uint8_t pulsada[AC_TOTAL]);

/* El rectángulo 4:3 más grande que cabe centrado en una ventana de w x h */
void arcade_encajar(int w, int h, int *x, int *y, int *ancho, int *alto);
/* Lo mismo con la proporción num:den */
void arcade_encajar_en(int w, int h, int num, int den, int *x, int *y, int *ancho, int *alto);

#endif
