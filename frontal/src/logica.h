/*
 * La parte de `frontal` que no depende de SDL: qué se puede pedir con los controles, el guion de pruebas y cómo encaja la imagen
 * en la ventana. Así se prueba en cualquier equipo.
 */
#ifndef ARCADE_LOGICA_H
#define ARCADE_LOGICA_H

#include "arcade_juego.h"

/* Lo de cada jugador va seguido y en este orden: los nueve primeros son los bits de ARCADE_IZQ a ARCADE_START */
enum { AC_IZQ, AC_DER, AC_ARR, AC_ABA, AC_B1, AC_B2, AC_B3, AC_B4, AC_START, AC_MONEDA, AC_POR_JUGADOR };
#define AC_DE(jugador, accion) ((jugador) * AC_POR_JUGADOR + (accion))

/* Las órdenes del programa */
enum {
    AC_SALIR = ARCADE_JUGADORES * AC_POR_JUGADOR, AC_GUARDAR, AC_CARGAR, AC_REINICIAR, AC_PAUSA, AC_SILENCIO, AC_PANTALLA,
    AC_TOTAL
};
#define AC_ORDEN(accion) (1u << ((accion) - AC_SALIR))

/* "j1_izq" ... "j4_moneda", "salir", "guardar", "cargar", "reiniciar", "pausa", "silencio", "pantalla". -1 si no existe */
int arcade_accion_de_nombre(const char *nombre);

/* Las entradas de la placa según las acciones pulsadas */
void arcade_entradas_de(const uint8_t pulsada[AC_TOTAL], ArcadeEntradas *e);

/* Las órdenes (bits AC_ORDEN) cuya acción se acaba de pulsar. `antes` guarda cómo estaban y empieza en cero */
unsigned arcade_ordenes(uint8_t antes[AC_TOTAL], const uint8_t pulsada[AC_TOTAL]);

/* Guion: sustituye al teclado y a los mandos para probar sin tocarlos. Líneas «desde hasta acción»: la acción está pulsada en
 * los cuadros desde <= n < hasta. Se saltan las líneas vacías y las que empiezan con # */
#define ARCADE_GUION_MAX 256
typedef struct {
    int n;
    struct { long desde, hasta; int accion; } linea[ARCADE_GUION_MAX];
} ArcadeGuion;

int arcade_guion_leer(ArcadeGuion *g, const char *ruta, char *err, size_t errn);   /* 0 si va bien */
void arcade_guion_aplicar(const ArcadeGuion *g, long cuadro, uint8_t pulsada[AC_TOTAL]);

/* El rectángulo 4:3 más grande que cabe centrado en una ventana de w x h */
void arcade_encajar(int w, int h, int *x, int *y, int *ancho, int *alto);

#endif
