/*
 * Un juego descrito como tabla, al estilo de MAME: la máquina (su machine_config) y una fila por set (su GAME()).
 *
 *   const ArcadeMaquina mijuego_maquina = {
 *       .chip = { { "maincpu", "Motorola MC68000", MI_RELOJ }, { "audiocpu", "Zilog Z80", MI_Z80_HZ } },
 *       .ancho = MI_ANCHO, .alto = MI_ALTO, .cuadros_por_segundo = 60.0, .audio_hz = MI_AUD_HZ, .irqs = 1u << 4,
 *   };
 *
 *   static const ArcadeSet sets[] = {
 *       GAME("1990", mijuego,  NULL,      mijuego_maquina, 2, 3, 0, "Fabricante", "Mi juego (World)", 0),
 *       GAME("1990", mijuegoj, "mijuego", mijuego_maquina, 2, 3, 0, "Fabricante", "Mi juego (Japan)", 0),
 *   };
 *
 * La máquina la escribe la placa, una sola vez y con las constantes con las que corre. Los sets salen de la ficha.md de cada
 * juego: los genera placas/comun/tools/sets_desde_ficha.py. La ventana común (frontal/) y <id>run toman todo de aquí.
 *
 * Aquí solo hay lo que algún programa usa. No sabe nada de ninguna CPU ni de ninguna placa: sirve para todos los juegos.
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

#define ARCADE_CHIPS 6

typedef struct {
    ArcadeChip chip[ARCADE_CHIPS];  /* las CPU y los chips de sonido; la CPU principal es el 0 y tras el último va uno vacío */
    int ancho, alto;                /* píxeles de la imagen; se muestra en 4:3 */
    double cuadros_por_segundo;
    int audio_hz;                   /* muestras estéreo por segundo */
    unsigned irqs;                  /* los niveles de IRQ de la CPU principal que usa el juego: el bit n es el nivel n. 0 si la CPU
                                     * no tiene niveles, como la de Simpsons */
} ArcadeMaquina;

struct RomTrozo;                    /* placas/comun/src/roms.h */

typedef struct {
    const char *anio;               /* como lo dice MAME: puede llevar «?» */
    const char *set;
    const char *padre;              /* NULL en el padre */
    const ArcadeMaquina *maquina;
    int jugadores, botones;         /* cuántos caben y los botones de juego de cada uno */
    unsigned opciones;              /* lo que el set tiene distinto en la placa: los bits son de cada placa */
    const char *fabricante, *titulo;
    int sin_volcado;                /* ROM del programa o de los chips que MAME no tiene volcadas: el set está incompleto */
    const struct RomTrozo *trozos;  /* sus ROM, o NULL si el juego tiene su propio cargador */
    int n;
} ArcadeSet;

/* Una fila de la tabla. Las ROM del set son la tabla t_<set>, que va antes, como el ROM_START de MAME */
#define GAME(anio, set, padre, maquina, jugadores, botones, opciones, fabricante, titulo, sin_volcado) \
    { anio, #set, padre, &maquina, jugadores, botones, opciones, fabricante, titulo, sin_volcado, t_##set, \
      (int)(sizeof t_##set / sizeof t_##set[0]) }
/* La de un juego que no carga sus ROM con placas/comun/src/roms.h */
#define GAME_SIN_ROMS(anio, set, padre, maquina, jugadores, botones, opciones, fabricante, titulo) \
    { anio, #set, padre, &maquina, jugadores, botones, opciones, fabricante, titulo, 0, NULL, 0 }

typedef struct {
    const char *id;                     /* el del juego (juegos/<id>), que es también el de su set padre */
    const ArcadeSet *sets;              /* el padre es el 0 */
    int n;
    const struct RomTrozo *comunes;     /* las ROM que llevan todos los sets, o NULL */
    int n_comunes;
} ArcadeSets;

/* El set de ese nombre, o NULL con un mensaje en err (que puede ser NULL si errn es 0) */
const ArcadeSet *arcade_set(const ArcadeSets *t, const char *set, char *err, size_t errn);

/* Escribe la máquina del padre y una línea por set. Es lo que dice --describir en la ventana y en los programas sin ella */
void arcade_describir(const ArcadeSets *t, FILE *f);

#endif
