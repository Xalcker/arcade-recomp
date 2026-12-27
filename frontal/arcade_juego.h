/*
 * El contrato entre `frontal` (lo común a todos los juegos: ventana, audio, controles, estados) y cada juego (docs/ESTANDAR.md).
 * Cada juego define `arcade_juego` en juegos/<id>/driver.c y `frontal` pone el main.
 *
 * El driver y la placa no abren ventanas, no llaman a SDL ni al sistema, no definen teclas ni guardan archivos: eso es de
 * `frontal`. Todo se llama desde un solo hilo.
 */
#ifndef ARCADE_JUEGO_H
#define ARCADE_JUEGO_H

#include <stddef.h>
#include <stdint.h>

#include "arcade_maquina.h"     /* placas/comun/src: la máquina y los sets del juego */

#define ARCADE_JUGADORES 4
#define ARCADE_BOTONES   6          /* los botones de juego de cada jugador, a lo más */

/* Los controles de un jugador, un bit cada uno. El driver ignora los que su placa o su set no tengan. Los botones van en el orden
 * de MAME; B5 y B6 van después de Start para no mover los bits que ya había */
enum {
    ARCADE_IZQ = 1, ARCADE_DER = 2, ARCADE_ARR = 4, ARCADE_ABA = 8,
    ARCADE_B1 = 16, ARCADE_B2 = 32, ARCADE_B3 = 64, ARCADE_B4 = 128,
    ARCADE_START = 256,
    ARCADE_B5 = 512, ARCADE_B6 = 1024
};

typedef struct {
    uint16_t jugador[ARCADE_JUGADORES];
    uint8_t monedas;            /* bit j: la moneda del jugador j está entrando */
} ArcadeEntradas;

/*
 * Las opciones propias de un juego (ajustes de la placa, mods, pantalla ancha): cada una es una lista de valores y lo elegido es
 * su posición. `frontal` las pone en el menú; el juego solo dice cuáles son, cuál está puesta y la cambia.
 */
typedef struct {
    const char *clave;                  /* con la que se guarda y la que se pide con --opcion */
    const char *nombre;                 /* el rótulo en el menú */
    const char *const *valores;
    int n;                              /* cuántos valores */
    const char *aviso;                  /* se muestra al ponerle un valor que no sea el primero; puede ser NULL */
} ArcadeOpcion;

#define ARCADE_OPCIONES      18         /* las que caben en una página */
#define ARCADE_PAGINAS       8
#define ARCADE_FILAS_PROPIAS 3          /* filas que las páginas pueden añadir al menú principal, entre todas */

/* Un grupo de opciones. Con título es una página aparte del menú; sin título, sus opciones son filas del menú principal */
typedef struct {
    const char *titulo;
    const char *aviso;                  /* se muestra al entrar en la página; puede ser NULL */
    const char *no_disponible;          /* si no es NULL, la página no se abre y se muestra esto */
    /* 1: las opciones viven en la memoria no volátil y la placa las lee al arrancar: los cambios se aplican juntos con «Guardar
     * y reiniciar» (la página necesita título). 0: se aplican al momento y `frontal` las guarda en opciones.ini, junto a la
     * memoria no volátil. La página de los interruptores DIP es de `frontal`: también reinicia, y va en <set>.dip */
    int reinicia;
    int n;
    const ArcadeOpcion *opcion;
} ArcadePagina;

typedef struct ArcadeJuego {
    /* La tabla del juego: su id, y de cada set la máquina (tamaño de la imagen, cuadros por segundo y muestras de audio) y los
     * botones, que son los que muestra el menú y con los que se reparte un mando */
    const ArcadeSets *sets;
    const char *set;            /* el set que se abre si no se pide otro: el preparado al compilar */

    /* Carga las ROM del set. `interprete` != 0 pide no usar el código recompilado. NULL y un mensaje en err si falla */
    void *(*abrir)(const char *roms, const char *set, int interprete, char *err, size_t errn);
    void (*cerrar)(void *m);
    int (*recompilado)(const void *m);              /* 1 si corre código recompilado */
    /* Enciende la placa con la memoria no volátil guardada (n bytes). Si nv es NULL o n no es su tamaño, con la de fábrica */
    void (*encender)(void *m, const uint8_t *nv, size_t n);
    void (*reiniciar)(void *m);
    void (*cuadro)(void *m, const ArcadeEntradas *e);
    const uint32_t *(*imagen)(void *m);             /* XRGB8888, ancho x alto, filas de arriba abajo */
    /* Saca hasta `max` muestras estéreo (izquierda, derecha) pendientes y devuelve cuántas. Se llama hasta que dé 0 */
    size_t (*audio)(void *m, int16_t *dst, size_t max);
    /* El estado completo, entre dos cuadros. estado_tam: lo máximo que puede ocupar. estado_guardar: los bytes escritos, o 0 si
     * falla. estado_cargar: 0 si va bien; si no, 1, un mensaje en err y la placa queda como estaba */
    size_t (*estado_tam)(const void *m);
    size_t (*estado_guardar)(const void *m, uint8_t *dst, size_t n);
    int (*estado_cargar)(void *m, const uint8_t *src, size_t n, char *err, size_t errn);
    size_t (*nv)(const void *m, uint8_t *dst, size_t max);   /* la memoria no volátil actual; devuelve los bytes */
    void (*resumen)(const void *m, char *dst, size_t n);     /* una línea que se escribe al salir; puede ser NULL */

    /* Lo que sigue es opcional (NULL si el juego no lo tiene). Los drivers inicializan en orden, así que lo nuevo va al final */

    /* El ancho de imagen() ahora, si el juego sabe dibujar más a lo ancho que su máquina: la ventana mantiene la altura y
     * ensancha la proporción en la misma medida */
    int (*ancho_actual)(const void *m);
    /* Las páginas de opciones (a lo más ARCADE_PAGINAS): devuelve cuántas y deja en *p la primera. Se pide tras encender */
    int (*paginas)(void *m, const ArcadePagina **p);
    int (*opcion)(const void *m, int pagina, int i);          /* la posición del valor puesto */
    void (*poner)(void *m, int pagina, int i, int valor);
    int (*servicio)(void *m);                                 /* conmuta el interruptor de prueba de la placa y dice cómo queda */
    /* Un fallo del que la placa no puede seguir (o NULL): `frontal` lo muestra y sale */
    const char *(*error)(const void *m);
    /* La instantánea del rebobinado, si conviene que no sea el estado completo: puede omitir lo que los cuadros siguientes
     * vuelven a generar (la imagen), porque `frontal` siempre corre al menos un cuadro después de cargarla. n: estado_tam().
     * Las dos o ninguna */
    size_t (*instantanea_guardar)(void *m, uint8_t *dst, size_t n);
    int (*instantanea_cargar)(void *m, const uint8_t *src, size_t n);    /* 0 si va bien */
    /* El byte de ese banco de interruptores DIP (sets->bancos), como lo lee el juego. Ni encender ni cargar un estado lo mueven. La página
     * del menú, el archivo donde se guardan y el reinicio los pone `frontal` con la tabla sets->dips */
    uint8_t *(*interruptor)(void *m, int banco);
} ArcadeJuego;

extern const ArcadeJuego arcade_juego;

#endif
