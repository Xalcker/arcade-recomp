/*
 * Un juego descrito como tabla, al estilo de MAME: la máquina (su machine_config) y una fila por set (su GAME()).
 *
 *   const ArcadeMaquina mijuego_maquina = {
 *       .chip = { { "maincpu", "Motorola MC68000", MI_RELOJ }, { "audiocpu", "Zilog Z80", MI_Z80_HZ } },
 *       .ancho = MI_ANCHO, .alto = MI_ALTO, .audio_hz = MI_AUD_HZ,
 *       .pantalla = { .pixel_hz = 6000000, .pixeles = 384, .lineas = 264, .vblank = 240, .cuadro = 240 },
 *       .irq = { { 240, 4, ARCADE_HOLD_LINE }, { 32, 2, ARCADE_ASSERT_LINE } },
 *       .perro_ms = 3000,
 *   };
 *
 *   static const ArcadeSet sets[] = {
 *       GAME("1990", mijuego,  NULL,      mijuego_maquina, 2, 3, 0, "Fabricante", "Mi juego (World)", 0),
 *       GAME("1990", mijuegoj, "mijuego", mijuego_maquina, 2, 3, 0, "Fabricante", "Mi juego (Japan)", 0),
 *   };
 *
 * La máquina la escribe la placa, una sola vez y con las constantes con las que corre. Los sets salen de la ficha.md de cada
 * juego: los genera placas/comun/tools/sets_desde_ficha.py. La ventana común (frontal/) y <id>run toman todo de aquí, y en las
 * placas con 68000 el planificador (planificador.h) saca de la pantalla y de las IRQ cuándo pasa cada cosa.
 *
 * Aquí solo hay lo que algún programa usa, y nada de ninguna placa: sirve para todos los juegos, también los que no llevan 68000.
 */
#ifndef ARCADE_MAQUINA_H
#define ARCADE_MAQUINA_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

typedef struct {
    const char *etiqueta;       /* la de MAME: "maincpu" */
    const char *nombre;         /* el de MAME: "Motorola MC68000" */
    uint32_t hz;                /* su reloj en MAME */
} ArcadeChip;

/* La pantalla, como el set_raw de MAME: el reloj de los píxeles, los que tiene una línea y las líneas que tiene un cuadro, las dos
 * cuentas con el borrado. La máquina que MAME describe por sus cuadros por segundo (set_refresh_hz) pone aquí las líneas por
 * segundo y 1 píxel por línea */
typedef struct {
    uint32_t pixel_hz, pixeles, lineas;
    uint32_t vblank;                /* la línea en que empieza el vblank */
    uint32_t cuadro;                /* la línea en que empieza el cuadro que corre la placa, que es cuando se leen los mandos: la del
                                     * vblank, como en MAME; donde MAME dibuja al terminarlo (VIDEO_UPDATE_AFTER_VBLANK), la primera que
                                     * se ve; o la 0 en la placa que se midió así */
} ArcadePantalla;

/* Una IRQ que la placa pide en una línea de cada cuadro, y quién la suelta. Los nombres son los de MAME */
enum {
    ARCADE_HOLD_LINE,               /* la CPU, al atenderla */
    ARCADE_ASSERT_LINE,             /* el juego, al reconocerla en la placa: hasta entonces sigue pedida */
    ARCADE_DE_UN_CHIP               /* no sale en una línea fija: la pide un chip de la placa, que hace las dos cosas (plan_irq_pedir) */
};
typedef struct {
    uint16_t linea;
    uint8_t nivel;                  /* el del 68000, de 1 a 7. En un Z80, 1; en la CPU Konami y el 6809, 1 es su IRQ; 2, su FIRQ,
                                     * y 3, su NMI, que siempre es de un chip */
    uint8_t modo;
} ArcadeIrq;

#define ARCADE_CHIPS 6
#define ARCADE_IRQS  4

typedef struct {
    ArcadeChip chip[ARCADE_CHIPS];  /* las CPU y los chips de sonido; la CPU principal es el 0 y tras el último va uno vacío */
    int ancho, alto;                /* píxeles de la imagen, como la dibuja el circuito; se muestra en 4:3 */
    int rotacion;                   /* los grados que hay que girarla a la derecha para verla, como en MAME: 0, 90, 180 o 270 */
    int audio_hz;                   /* muestras estéreo por segundo */
    ArcadePantalla pantalla;
    ArcadeIrq irq[ARCADE_IRQS];     /* en cualquier orden; tras la última, una con el nivel 0 */
    /* El perro guardián reinicia la placa si el juego no lo toca en este tiempo, contado desde su primer toque... */
    uint32_t perro_ms;
    uint32_t perro_cuadros;         /* ...o en estos vblanks, contados desde el reset. Los tres en 0: no tiene */
    uint32_t perro_ciclos;          /* el plazo en ciclos de la CPU principal, cuando no es un número entero de ms */
} ArcadeMaquina;

double arcade_cuadros_por_segundo(const ArcadeMaquina *m);

/* Los niveles de IRQ que usa: el bit n es el nivel n */
unsigned arcade_niveles_irq(const ArcadeMaquina *m);

struct RomTrozo;                    /* placas/comun/src/roms.h */

typedef struct {
    const char *anio;               /* como lo dice MAME: puede llevar «?» */
    const char *set;
    const char *padre;              /* NULL en el padre */
    const ArcadeMaquina *maquina;
    int jugadores, botones;         /* cuántos caben y los botones de juego de cada uno: puede no haber ninguno */
    unsigned opciones;              /* lo que el set tiene distinto en la placa: los bits son de cada placa */
    const char *fabricante, *titulo;
    int sin_volcado;                /* ROM del programa o de los chips que MAME no tiene volcadas: el set está incompleto */
    const struct RomTrozo *trozos;  /* sus ROM */
    int n;
} ArcadeSet;

/* Una fila de la tabla. Las ROM del set son la tabla t_<set>, que va antes, como el ROM_START de MAME */
#define GAME(anio, set, padre, maquina, jugadores, botones, opciones, fabricante, titulo, sin_volcado) \
    { anio, #set, padre, &maquina, jugadores, botones, opciones, fabricante, titulo, sin_volcado, t_##set, \
      (int)(sizeof t_##set / sizeof t_##set[0]) }
/* La de un set sin ROM propias, para las pruebas */
#define GAME_SIN_ROMS(anio, set, padre, maquina, jugadores, botones, opciones, fabricante, titulo) \
    { anio, #set, padre, &maquina, jugadores, botones, opciones, fabricante, titulo, 0, NULL, 0 }

/* Un interruptor DIP que se puede cambiar: unos bits de un banco, y qué dice cada combinación. Los bits son los que lee el juego */
#define ARCADE_BANCOS 4
typedef struct {
    const char *clave, *nombre;         /* con la que se pide, y el rótulo en el menú */
    uint8_t banco, mascara;
    uint8_t fabrica;                    /* sus bits de fábrica */
    uint8_t si_banco, si_mascara, si_bits;      /* solo existe si en ese banco están así esos bits; con si_mascara en 0, siempre */
    uint8_t n;                          /* cuántos valores */
    const char *const *valores;
    const uint8_t *bits;                /* los de cada valor */
} ArcadeDip;

/* Los de los sets que se nombran, separados por espacios */
typedef struct {
    const char *sets;
    const ArcadeDip *dip;
    int n;
} ArcadeDips;

typedef struct {
    const char *id;                     /* el del juego (juegos/<id>), que es también el de su set padre */
    const ArcadeSet *sets;              /* el padre es el 0 */
    int n;
    const struct RomTrozo *comunes;     /* las ROM que llevan todos los sets, o NULL */
    int n_comunes;
    const char *const *bancos;          /* cómo se llama cada banco de interruptores en MAME ("DSWA"), en el orden de la placa */
    int n_bancos;
    const ArcadeDips *dips;
    int n_dips;
} ArcadeSets;

/* El set de ese nombre, o NULL con un mensaje en err (que puede ser NULL si errn es 0) */
const ArcadeSet *arcade_set(const ArcadeSets *t, const char *set, char *err, size_t errn);

/* Los interruptores de un set, o NULL si no tiene. `banco` son los bytes de sus bancos */
const ArcadeDips *arcade_dips(const ArcadeSets *t, const char *set);
int arcade_dip_existe(const ArcadeDip *d, const uint8_t banco[ARCADE_BANCOS]);          /* 1 si se cumple su condición */
int arcade_dip_puesto(const ArcadeDip *d, const uint8_t banco[ARCADE_BANCOS]);          /* la posición de su valor; -1 si no es ninguno */
void arcade_dip_poner(const ArcadeDip *d, uint8_t banco[ARCADE_BANCOS], int valor);

/* Un cambio escrito «DSWB:C0:40» (el banco, la máscara y los bits, en hexadecimal): 0 si vale y queda puesto en `banco`; si no, 1. Sirve
 * para cualquier bit del banco, también los que no salen en el menú. `fin`, si no es NULL, queda donde acaba lo leído */
int arcade_dip_leer(const ArcadeSets *t, const char *texto, uint8_t banco[ARCADE_BANCOS], const char **fin);

/* Escribe la máquina del padre y una línea por set. Es lo que dice --describir en la ventana y en los programas sin ella */
void arcade_describir(const ArcadeSets *t, FILE *f);

#endif
